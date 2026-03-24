cmake_minimum_required(VERSION 3.16)
project(audio_visualizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(raylib REQUIRED)

add_executable(audio_visualizer
  src/main.cpp
  src/audio_capture.cpp
  src/chord_chroma.cpp
  src/device_picker.cpp
  src/device_prefs.cpp
  src/fireworks_mode.cpp
  src/sparkles_mode.cpp
  src/spectrum_view.cpp
  src/visualizer_state.cpp
)

target_include_directories(audio_visualizer PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
  "${CMAKE_CURRENT_SOURCE_DIR}/third_party"
)

target_link_libraries(audio_visualizer PRIVATE raylib)

if(WIN32)
  target_link_libraries(audio_visualizer PRIVATE ole32 uuid winmm)
endif()
