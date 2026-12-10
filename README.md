# NEXUS Engine

NEXUS Engine is an original software instrument written in C++20 with JUCE. Version 0.1.0 is the Phase 1 foundation. It provides 16-voice virtual analog synthesis in a VST3 instrument and a standalone application.

Choose Sine, Triangle, Saw or Square, then shape the sound with transpose, fine tuning, amplitude ADSR, a resonant low-pass filter and master volume. Play a MIDI controller or click the on-screen keyboard. The editor displays the oscillator shape, recent output samples, the amplitude envelope and stereo output peaks. Instrument settings are saved with the host project.

## Build on Windows x64

Install Visual Studio 2022 with **Desktop development with C++**, the MSVC v143 x64 toolset, a Windows 10 or 11 SDK, and CMake 3.22 or newer. The first configure downloads the checksum-pinned JUCE 8.0.12 source archive. JUCE bundles the VST3 SDK.

From the repository root in PowerShell:

```powershell
cmake -S . -B build/windows-x64 -G "Visual Studio 17 2022" -A x64
cmake --build build/windows-x64 --config Release --parallel
ctest --test-dir build/windows-x64 -C Release --output-on-failure
```

The VST3 bundle is at `build/windows-x64/NexusEngine_artefacts/Release/VST3/NEXUS Engine.vst3`. The standalone executable is at `build/windows-x64/NexusEngine_artefacts/Release/Standalone/NEXUS Engine.exe`. Follow the [FL Studio setup and acceptance checks](Documentation/FL-Studio.md).

## Build on Linux x64

A C++20 compiler, CMake 3.22+, Ninja or Make, and pkg-config are required. On Debian 13:

```sh
sudo apt-get install build-essential cmake ninja-build pkg-config libasound2-dev \
  libfreetype-dev libfontconfig-dev libgl-dev libx11-dev libxext-dev \
  libxrandr-dev libxinerama-dev libxcursor-dev libxrender-dev libxcomposite-dev
cmake -S . -B build/linux-release -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux-release --parallel 2
ctest --test-dir build/linux-release --output-on-failure
```

Build outputs live under `build/linux-release/NexusEngine_artefacts/Release/`. For a user-local VST3 install, copy the entire `NEXUS Engine.vst3` directory into `~/.vst3/`. Launch the standalone executable from the `Standalone` directory and select an audio output device if the application requests one.

To build the DSP suite without JUCE or native desktop dependencies, configure with `-DNEXUS_BUILD_PLUGIN=OFF`. An existing JUCE 8.0.12 source tree can be passed as `-DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE` for an offline configure.

## Licensing

JUCE 8 is available under AGPLv3 or the JUCE commercial licence. Select the appropriate terms for your use and distribution. The VST3 SDK bundled with JUCE 8.0.12 is MIT-licensed. See the pinned JUCE source, its third-party notices, and the VST3 SDK licence before redistributing a build. The instrument includes no external samples, fonts, presets, or graphics. [JUCE 8.0.12 licence and dependency notices](https://github.com/juce-framework/JUCE/blob/8.0.12/LICENSE.md) · [JUCE 8 licence terms](https://juce.com/legal/juce-8-licence/)

## Development

- [Architecture](ARCHITECTURE.md)
- [Roadmap](ROADMAP.md)
- [Changelog](CHANGELOG.md)
- [Known issues and validation status](KNOWN_ISSUES.md)
