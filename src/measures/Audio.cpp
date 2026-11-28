#include "measures/Audio.h"

#include <windows.h>

#include <audioclient.h>
#include <mmdeviceapi.h>
#include <objbase.h>
#include <propidl.h>
#include <propsys.h>
#include <wrl/client.h>

#include <algorithm>
#include <chrono>
#include <cstring>

#include "measures/Parse.h"

namespace deskskin::measures {

using Microsoft::WRL::ComPtr;

namespace {

constexpr std::size_t kFft = 1024;
constexpr long long kIdleStopMs = 5000;

// PKEY_Device_FriendlyName, spelled out so no extra property-key library is needed.
const PROPERTYKEY kFriendlyName = {{0xa45c254e, 0xdf1c, 0x4efd, {0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0}}, 14};

std::wstring FriendlyName(IMMDevice* dev) {
  ComPtr<IPropertyStore> ps;
  if (!dev || FAILED(dev->OpenPropertyStore(STGM_READ, &ps))) return {};
  PROPVARIANT v;
  PropVariantInit(&v);
  std::wstring name;
  if (SUCCEEDED(ps->GetValue(kFriendlyName, &v)) && v.vt == VT_LPWSTR && v.pwszVal) name = v.pwszVal;
  PropVariantClear(&v);
  return name;
}

std::wstring DeviceId(IMMDevice* dev) {
  LPWSTR id = nullptr;
  std::wstring s;
  if (dev && SUCCEEDED(dev->GetId(&id)) && id) s = id;
  if (id) CoTaskMemFree(id);
  return s;
}

}  // namespace

long long AudioCapture::NowMs() {
  return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

AudioCapture::~AudioCapture() {
  m_quit = true;
  if (m_thread.joinable()) m_thread.join();
}

std::vector<std::wstring> AudioCapture::ListDevices() {
  std::vector<std::wstring> out;
  ComPtr<IMMDeviceEnumerator> en;
  if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), &en))) return out;
  ComPtr<IMMDeviceCollection> col;
  if (FAILED(en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &col))) return out;
  UINT n = 0;
  col->GetCount(&n);
  for (UINT i = 0; i < n; ++i) {
    ComPtr<IMMDevice> d;
    if (SUCCEEDED(col->Item(i, &d))) {
      const std::wstring name = FriendlyName(d.Get());
      if (!name.empty()) out.push_back(name);
    }
  }
  return out;
}

void AudioCapture::SetDevice(const std::wstring& name) {
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_wanted == name) return;
    m_wanted = name;
  }
  ++m_deviceGen;  // a running capture notices and re-opens on the new device
}

void AudioCapture::Request() {
  m_lastRequest = NowMs();
  if (m_running.load()) return;
  if (m_thread.joinable()) m_thread.join();  // previous run has finished
  m_quit = false;
  m_running = true;
  m_thread = std::thread([this] { Run(); });
}

void AudioCapture::Snapshot(float* out) const {
  std::lock_guard<std::mutex> lock(m_mutex);
  std::memcpy(out, m_bands, sizeof(m_bands));
}

std::wstring AudioCapture::Status() const {
  std::lock_guard<std::mutex> lock(m_mutex);
  return m_status;
}

std::wstring AudioCapture::DeviceName() const {
  std::lock_guard<std::mutex> lock(m_mutex);
  return m_deviceName;
}

void AudioCapture::Run() {
  const HRESULT coinit = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  while (!m_quit.load() && NowMs() - m_lastRequest.load() < kIdleStopMs) {
    std::wstring wanted;
    {
      std::lock_guard<std::mutex> lock(m_mutex);
      wanted = m_wanted;
    }
    const bool ok = Session(wanted, m_deviceGen.load());
    if (!ok) {  // no device yet / device just vanished: wait a moment instead of spinning, then try again
      for (int i = 0; i < 15 && !m_quit.load() && NowMs() - m_lastRequest.load() < kIdleStopMs; ++i) Sleep(100);
    }
  }
  if (SUCCEEDED(coinit)) CoUninitialize();
  m_running = false;
}

// One capture session on one device. Returns when the device changes, goes away, or nobody wants data any more.
bool AudioCapture::Session(const std::wstring& wanted, unsigned generation) {
  auto setStatus = [&](const std::wstring& s) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_status = s;
  };
  ComPtr<IMMDeviceEnumerator> en;
  ComPtr<IMMDevice> dev;
  ComPtr<IAudioClient> client;
  ComPtr<IAudioCaptureClient> cap;
  WAVEFORMATEX* fmt = nullptr;
  std::wstring note;

  HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), &en);
  if (SUCCEEDED(hr) && !wanted.empty()) {
    ComPtr<IMMDeviceCollection> col;
    if (SUCCEEDED(en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &col))) {
      UINT n = 0;
      col->GetCount(&n);
      for (UINT i = 0; i < n && !dev; ++i) {
        ComPtr<IMMDevice> d;
        if (SUCCEEDED(col->Item(i, &d)) && FriendlyName(d.Get()) == wanted) dev = d;
      }
    }
    if (!dev) note = L"Chosen audio device not found - using the default";
  }
  if (SUCCEEDED(hr) && !dev) hr = en->GetDefaultAudioEndpoint(eRender, eConsole, &dev);
  if (SUCCEEDED(hr)) hr = dev->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, &client);
  if (SUCCEEDED(hr)) hr = client->GetMixFormat(&fmt);
  if (SUCCEEDED(hr)) hr = client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_LOOPBACK, 2000000, 0, fmt, nullptr);
  if (SUCCEEDED(hr)) hr = client->GetService(__uuidof(IAudioCaptureClient), &cap);
  if (SUCCEEDED(hr)) hr = client->Start();
  if (FAILED(hr) || !fmt) {
    setStatus(L"No audio output device available");
    if (fmt) CoTaskMemFree(fmt);
    return false;
  }

  const std::wstring openedId = DeviceId(dev.Get());
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_status = note;
    m_deviceName = FriendlyName(dev.Get());
  }

  const int channels = std::max<int>(1, fmt->nChannels);
  const bool isFloat = fmt->wBitsPerSample == 32;  // shared-mode mix format is IEEE float32 in practice
  const bool is16 = fmt->wBitsPerSample == 16;
  const float rate = static_cast<float>(fmt->nSamplesPerSec);
  std::vector<float> ring(kFft * 2, 0.0f), window(kFft), bands(kBands), smoothed(kBands, 0.0f);
  std::size_t write = 0, fresh = 0;
  long long lastDecay = NowMs(), lastDefaultCheck = NowMs();
  bool deviceLost = false;

  while (!m_quit.load() && NowMs() - m_lastRequest.load() < kIdleStopMs && m_deviceGen.load() == generation) {
    Sleep(12);
    const long long now0 = NowMs();
    if (wanted.empty() && now0 - lastDefaultCheck > 1000) {  // following the default: did the user switch outputs?
      lastDefaultCheck = now0;
      ComPtr<IMMDevice> cur;
      if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &cur)) && DeviceId(cur.Get()) != openedId) break;
    }

    UINT32 packet = 0;
    bool gotData = false;
    for (;;) {
      if (FAILED(cap->GetNextPacketSize(&packet))) { deviceLost = true; break; }
      if (packet == 0) break;
      BYTE* data = nullptr;
      UINT32 frames = 0;
      DWORD flags = 0;
      if (FAILED(cap->GetBuffer(&data, &frames, &flags, nullptr, nullptr))) { deviceLost = true; break; }
      const bool silent = (flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0;
      for (UINT32 f = 0; f < frames; ++f) {
        float mono = 0.0f;
        if (!silent && data) {
          for (int c = 0; c < channels; ++c) {
            if (isFloat) mono += reinterpret_cast<const float*>(data)[f * channels + c];
            else if (is16) mono += static_cast<float>(reinterpret_cast<const short*>(data)[f * channels + c]) / 32768.0f;
          }
          mono /= static_cast<float>(channels);
        }
        ring[write] = mono;
        write = (write + 1) % ring.size();
        ++fresh;
      }
      cap->ReleaseBuffer(frames);
      gotData = true;
    }
    if (deviceLost) break;

    const long long now = NowMs();
    if (gotData && fresh >= kFft / 2) {
      fresh = 0;
      for (std::size_t i = 0; i < kFft; ++i) window[i] = ring[(write + ring.size() - kFft + i) % ring.size()];
      parse::BandsFromSamples(window.data(), kFft, rate, kBands, bands.data());
      for (int b = 0; b < kBands; ++b) smoothed[b] = std::max(bands[b], smoothed[b] * 0.82f);  // fast attack, smooth decay
      lastDecay = now;
    } else if (now - lastDecay > 33) {  // loopback delivers nothing while silent: fade out
      bool any = false;
      for (int b = 0; b < kBands; ++b) {
        smoothed[b] *= 0.85f;
        if (smoothed[b] < 0.01f) smoothed[b] = 0.0f;
        any = any || smoothed[b] > 0.0f;
      }
      lastDecay = now;
      if (!any) continue;
    } else {
      continue;
    }
    {
      std::lock_guard<std::mutex> lock(m_mutex);
      std::memcpy(m_bands, smoothed.data(), sizeof(m_bands));
    }
    ++m_version;
  }

  client->Stop();
  CoTaskMemFree(fmt);
  {
    std::lock_guard<std::mutex> lock(m_mutex);  // drop the bars to zero when a session ends
    std::memset(m_bands, 0, sizeof(m_bands));
  }
  ++m_version;
  return !deviceLost;
}

}  // namespace deskskin::measures
