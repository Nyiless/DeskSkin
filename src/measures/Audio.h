// WASAPI loopback capture of whatever is playing on an output device -> FFT bands.
// Fully demand-driven: a worker thread starts on the first Request() and ends by itself
// a few seconds after the last Request(), releasing the audio device. No consumers = no cost.
// It follows the Windows default output device (re-opening when you switch speakers/headphones)
// unless a specific device was chosen with SetDevice().
#pragma once
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace deskskin::measures {

class AudioCapture {
 public:
  static constexpr int kBands = 64;
  AudioCapture() = default;
  ~AudioCapture();
  AudioCapture(const AudioCapture&) = delete;
  AudioCapture& operator=(const AudioCapture&) = delete;

  // Friendly names of the active output devices. Call from a COM-initialised thread.
  static std::vector<std::wstring> ListDevices();

  void SetDevice(const std::wstring& friendlyName);  // "" = follow the Windows default
  void Request();                                    // call whenever bands are wanted
  void Snapshot(float* out64) const;                 // latest bands (0..1)
  unsigned Version() const { return m_version.load(); }
  std::wstring Status() const;                       // "" when fine, else a short note
  std::wstring DeviceName() const;                   // device currently being captured

 private:
  void Run();
  bool Session(const std::wstring& wanted, unsigned generation);  // false = could not open / device lost
  static long long NowMs();

  std::thread m_thread;
  std::atomic<bool> m_running{false}, m_quit{false};
  std::atomic<long long> m_lastRequest{0};
  std::atomic<unsigned> m_version{0}, m_deviceGen{0};
  mutable std::mutex m_mutex;
  float m_bands[kBands] = {};
  std::wstring m_status, m_wanted, m_deviceName;
};

}  // namespace deskskin::measures
