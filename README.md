# Radio Cypress CPP

**Radio Cypress CPP** is a Windows desktop internet radio player built with native **C++17**, **Win32**, **Direct2D** and **DirectWrite**. It is the C++ implementation of [Radio Cypress](https://github.com/Shawellaby/Radio-Cypress) and provides a compact keyboard-driven radio interface with station presets and real-time audio visualizations.

![Platform](https://img.shields.io/badge/platform-Windows-blue)
![Language](https://img.shields.io/badge/language-C%2B%2B17-00599C)
![UI](https://img.shields.io/badge/UI-Win32%20%2B%20Direct2D-5C2D91)
![License](https://img.shields.io/badge/license-GPLv3-green)

<p align="center">
  <img src="RepoAssets/MainUserInterface1.png" alt="Radio Cypress main user interface showing the oscilloscope visualization" width="650">   
</p>

---

## Features

- Streams MP3 and AAC internet radio stations.
- **7 built-in station presets**, numbered **1 through 7**.
- Keyboard-driven controls.
- **13 real-time audio visualizations**.
- Segmented displays for the stream format and bitrate, station name and visualization name.
- Adjustable visualization gain.
- Optional frequency-band colors on selected visualizations.
- Full screen (default) and windowed modes.
- Automatic reconnection when a stream drops.
- Built-in help screen.

---

## Screen Layout

| Area | Purpose |
|---|---|
| Left display | Stream format and bitrate, or connection status |
| Center display | Current station name |
| Right display | Current visualization name |
| Main area | The active visualization, or the help screen |
| Bottom right | Current gain |
<p align="center"> 
   <img src="RepoAssets/MainUserInterface3.png" alt="Radio Cypress main user interface showing the oscilloscope visualization" width="900">
</p>
---

## Station Presets

| Key | Station |
|---|---|
| `1` | 80's Music |
| `2` | Cypress Radio |
| `3` | 70's Music |
| `4` | The Music - Dance, House and Techno. Live DJs |
| `5` | Ethereal Radio |
| `6` | Move Da House |
| `7` | Pure Country |

The app starts on station `1`. Presets are compiled into the application. To change them, edit the station list in `AudioStream::Connect` and the names in `AudioStream::StationName` (both in `src/audio/audio.cpp`), and the help text in `src/visualizations/help.cpp`.

---

## Keyboard Shortcuts

| Key | Action |
|---|---|
| `H` | Show / hide help |
| `1` - `7` | Switch to station preset |
| `Numpad 1` - `Numpad 7` | Switch to station preset |
| `C` | Toggle frequency-band colors (`O`, `L`, `S`, `K` views) |
| `Up` / `Down` | Increase / decrease gain |
| `Space` | Pause / resume visuals (audio keeps playing) |
| `F11` | Toggle full screen / windowed |
| `Esc` | Quit application |

---

## Visualization Shortcuts

| Key | Visualization |
|---|---|
| `O` | Oscilloscope (default) |
| `E` | Equalizer (31 bands) |
| `L` | Lissajous Scope |
| `M` | Matrix Rain |
| `T` | Ethereal Spectrum |
| `V` | VU Meter |
| `P` | Psychedelic Spectrum |
| `S` | Synthwave Terrain |
| `W` | Spectrogram Waterfall |
| `F` | Particle Fireworks |
| `A` | Analog VU Meters |
| `K` | Chladni Sand |
| `N` | Silk Waves |

<p align="center">
  <img src="RepoAssets/MainUserInterface2.png" alt="Radio Cypress main user interface showing the Synthwave Terrain visualization" width="650">
</p>
---

## Technologies Used

- **C++17**
- **Win32 API** for the window and keyboard input
- **Direct3D 11**, **Direct2D 1.1** and **DirectWrite** for rendering
- **WinHTTP** for streaming
- **[minimp3](https://github.com/lieff/minimp3)** for MP3 decoding
- **Media Foundation** for AAC decoding
- **waveOut** for audio playback
- **CMake** for building

---

## Requirements

### Runtime

- Windows
- An internet connection

### Development

- CMake 3.16 or later
- A C++17 compiler: Visual Studio (MSVC) or MinGW-w64
- Windows SDK (included with the Visual Studio C++ desktop workload)
- Optionally, CLion or another CMake-capable IDE

---

## Build

From the project root:
```powershell
cmake -S . -B build
cmake --build build
```

For release builds with Visual Studio:
```powershell
cmake --build build --config Release
```

For release builds with a single-configuration generator, such as MinGW or Ninja:
```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

---

## Run

The executable is named `OscilloscopeAudio.exe`. With Visual Studio:
```powershell
.\build\Release\OscilloscopeAudio.exe
```

With MinGW or Ninja:
```powershell
.\build\OscilloscopeAudio.exe
```

---

## Creating a New Visualization

Each visualization is a class that implements `viz::Visualization`, declared in `src/visualizations/visualization.h`.

| Method | Purpose |
|---|---|
| `Name` | Name shown in the right display (required) |
| `Update` | Reads audio data and advances the animation (required) |
| `DrawSignal` | Draws the main signal, with glow (required) |
| `DrawBackground` | Draws behind the signal (optional) |
| `DrawForeground` | Draws on top of the signal, without glow (optional) |
| `OnKey` | Handles view-specific keys (optional) |

To add a new visualization:

1. Create the `.h` and `.cpp` files in `src/visualizations`.
2. Implement `viz::Visualization`.
3. Add the `.cpp` file to `CMakeLists.txt`.
4. Add a view member to `App` in `src/main.cpp`.
5. Assign it an unused key in `WndProc`.
6. Add it to the help screen in `src/visualizations/help.cpp`.
7. Update the shortcut list in this README.

---

## Project Structure

```text
Radio-Cypress-CPP/
├── CMakeLists.txt
├── RepoAssets/
└── src/
    ├── main.cpp            # Window, keyboard input and main loop
    ├── app.rc              # Application icon resource
    ├── audio/              # Streaming, decoding and playback
    ├── renderer/           # Direct2D renderer and segment displays
    └── visualizations/     # Visualizations and help screen
```

---

## License

Radio Cypress CPP is licensed under the **GNU General Public License v3.0 or later**.

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or, at your option, any later version.

This program is distributed in the hope that it will be useful, but **without any warranty**, including the implied warranties of merchantability or fitness for a particular purpose.

See: [LICENSE](LICENSE)
or visit: https://www.gnu.org/licenses/

---

## Copyright

© 2022 Shawellaby Software LLC. All Rights Reserved.

Project repository: [https://github.com/shawellaby/Radio-Cypress-CPP](https://github.com/shawellaby/Radio-Cypress-CPP)

---

## Notes

Radio stream availability depends on third-party stations and streaming endpoints. If a station does not play, check the status shown in the left display and verify that the stream is still active.
