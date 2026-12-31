cmake_minimum_required(VERSION 3.16)
project(OscilloscopeAudio LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(OscilloscopeAudio WIN32
    src/audio/aac.cpp
    src/audio/audio.cpp
    src/app.rc
    src/main.cpp
    src/visualizations/spectrogram.cpp
    src/visualizations/fireworks.cpp
    src/visualizations/needle_vu.cpp
    src/renderer/renderer.cpp
    src/renderer/segment_display.cpp
    src/visualizations/bands.cpp
    src/visualizations/chladni.cpp
    src/visualizations/equalizer.cpp
    src/visualizations/ethereal_spectrum.cpp
    src/visualizations/help.cpp
    src/visualizations/lissajous.cpp
    src/visualizations/matrix_rain.cpp
    src/visualizations/oscilloscope.cpp
    src/visualizations/psychedelic_spectrum.cpp
    src/visualizations/silk_waves.cpp
    src/visualizations/spectrum.cpp
    src/visualizations/synthwave.cpp
    src/visualizations/vu_meter.cpp)
target_include_directories(OscilloscopeAudio PRIVATE
    src/audio src/renderer src/visualizations)
# Every .cpp needs these: NOMINMAX stops windows.h from defining min/max macros.
target_compile_definitions(OscilloscopeAudio PRIVATE NOMINMAX UNICODE _UNICODE)
target_link_libraries(OscilloscopeAudio PRIVATE user32 d3d11 dxgi d2d1 dwrite dxguid winhttp winmm ole32 mfplat mfuuid wmcodecdspuuid)
if(MINGW)
    target_link_options(OscilloscopeAudio PRIVATE -municode)
endif()
