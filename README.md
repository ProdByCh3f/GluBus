# GluBus

A glue (bus) compressor plugin, VST3 and Standalone, written in C++ with JUCE. [Русская версия](README.ru.md)

![Dark theme, gain reduction meter](docs/dark-gr.png)
![Retro theme, VU meter](docs/retro-vu.png)
![Punch mode](docs/punch.png)

## Features
- **Three sound modes:** Modern (clean), Vintage (soft knee, RMS detection, even-harmonic saturation), Punch (higher effective ratio, transients pass through)
- Threshold, Ratio, Attack, Release / Auto release, Makeup / Auto makeup (RMS loudness matching)
- Input and Output gain, Dry/Wet for parallel compression
- Large needle meter: VU (0 VU = -18 dBFS) or gain reduction
- Oversampling Off / 2x / 4x / 8x with constant reported latency
- Factory and user presets (`.glubuspreset`)
- Dark and Retro themes, independent of the sound mode; interface size 100–200 %
- Stereo-linked detector with sidechain high-pass

## Build (Windows)
Requirements: Visual Studio 2022 with C++, CMake 3.22+, Git. Run `build_windows.bat`; JUCE 8.0.6 is downloaded automatically.
Copy `build-win\GluBus_artefacts\Release\VST3\GluBus.vst3` to `C:\Program Files\Common Files\VST3` and rescan plugins in your DAW.

Every push also builds the plugin in GitHub Actions (artifact `GluBus-Windows`).

## Tests
```
cmake -B build -DGLUBUS_TESTS=ON
cmake --build build --config Release --target GluBusTests
```
Run the resulting `GluBusTests`. It checks compression, release, latency alignment, auto makeup, aliasing, VU ballistics, presets and stability. Pass a folder name to regenerate the screenshots.

## Status
Version 1.2.0. Tests and pluginval (strictness 10) pass on Linux. Screenshots come from the Linux build.

## License
JUCE is dual-licensed (AGPLv3 / commercial). An open-source release without a commercial JUCE licence must be AGPLv3-compatible.
