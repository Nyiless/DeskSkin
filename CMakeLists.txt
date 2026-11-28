cmake_minimum_required(VERSION 3.24)
project(DeskSkin VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Static CRT for every target (exe, library, tests) so they all agree.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# --- Portable core: INI parser + its tests (builds and runs on any OS) -------------------------
add_library(deskskin_ini STATIC src/config/IniParser.cpp src/config/Settings.cpp src/measures/Parse.cpp
  src/library/Catalog.cpp src/library/CatalogUtil.cpp)
target_include_directories(deskskin_ini PUBLIC src)
if(MSVC)
  target_compile_options(deskskin_ini PRIVATE /utf-8)  # Catalog.cpp embeds symbols such as the weather glyphs
endif()

enable_testing()
add_executable(ini_tests tests/ini_tests.cpp)
target_link_libraries(ini_tests PRIVATE deskskin_ini)
add_test(NAME ini_tests COMMAND ini_tests)
add_executable(settings_tests tests/settings_tests.cpp)
target_link_libraries(settings_tests PRIVATE deskskin_ini)
add_test(NAME settings_tests COMMAND settings_tests)
add_executable(parse_tests tests/parse_tests.cpp)
target_link_libraries(parse_tests PRIVATE deskskin_ini)
add_test(NAME parse_tests COMMAND parse_tests)
add_executable(catalog_tests tests/catalog_tests.cpp)
target_link_libraries(catalog_tests PRIVATE deskskin_ini)
add_test(NAME catalog_tests COMMAND catalog_tests)

# --- Windows engine ---------------------------------------------------------------------------
if(WIN32)
  enable_language(RC)
  add_executable(deskskin WIN32
    resources/DeskSkin.rc
    src/platform/Autostart.cpp
    src/input/MouseRouter.cpp
    src/ui/Dashboard.cpp
    src/ui/DashboardLibrary.cpp
    src/ui/PromptDialog.cpp
    src/platform/TaskbarEffect.cpp
    src/measures/Hub.cpp
    src/measures/Http.cpp
    src/measures/Audio.cpp
    src/main.cpp
    src/platform/DesktopHost.cpp
    src/render/GraphicsDevice.cpp
    src/render/SkinWindow.cpp
    src/skin/BasicSkin.cpp)
  target_include_directories(deskskin PRIVATE src)
  target_compile_definitions(deskskin PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN WINVER=0x0A00 _WIN32_WINNT=0x0A00)
  target_link_libraries(deskskin PRIVATE deskskin_ini
    d3d11 dxgi d2d1 dwrite dcomp user32 gdi32 shell32 shcore ole32 advapi32 dwmapi winhttp iphlpapi comdlg32)
  set_target_properties(deskskin PROPERTIES OUTPUT_NAME "DeskSkin")

  if(MSVC)
    # Static CRT: no vcruntime DLLs to load or page in. Size-optimised, dead-code-stripped.
    target_compile_options(deskskin PRIVATE /W4 /utf-8 /permissive- /Zc:__cplusplus /Gy /Gw
      $<$<CONFIG:Release>:/O1 /GL>)
    # The manifest (DPI awareness, Win10/11 compatibility) is embedded by DeskSkin.rc.
    target_link_options(deskskin PRIVATE /MANIFEST:NO
      $<$<CONFIG:Release>:/LTCG /OPT:REF /OPT:ICF>)
  endif()

  # Ship the demo skin next to the executable.
  add_custom_command(TARGET deskskin POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/skins $<TARGET_FILE_DIR:deskskin>/Skins)
endif()
