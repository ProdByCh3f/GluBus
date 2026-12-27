# GluBus

Glue (bus) compressor plugin — **VST3** and Standalone, written in C++ with JUCE. [Русская версия](README.ru.md)

![Dark theme, gain reduction meter](docs/dark-gr.png)
![Retro theme, VU meter](docs/retro-vu.png)
![Punch mode](docs/punch.png)

## Install (Windows, 2 minutes)

**[⬇ Download the installer from the latest release](https://github.com/ProdByCh3f/GluBus/releases/latest)** — look for `GluBus-X.Y.Z-Setup.exe` under **Assets**.

1. Run the setup file. When Windows asks, choose **"Install just for me"** (no admin password needed).
2. **Rescan plugins in your DAW** and load **GluBus** under *Dynamics / Compressors*:
   - **FL Studio:** `Options → Manage plugins → Find missing plugins`
   - **Ableton Live:** `Options → Preferences → Plug-ins → VST3 → Rescan`
   - Other DAWs: use "Rescan plugins" in the plugin manager.
3. If Windows shows a SmartScreen "Unknown publisher" warning, click **More info → Run anyway** (the installer is built from this open-source repo and is not code-signed).

The installer puts `GluBus.vst3` into `%LOCALAPPDATA%\Programs\Common\VST3` (just for me) or `C:\Program Files\Common Files\VST3` (all users), and optionally installs `GluBus.exe` so you can audition the plugin without a DAW. Uninstall anytime from Windows Settings → Apps. No installer? Grab `GluBus-X.Y.Z-Windows.zip` from the same release and copy the whole `GluBus.vst3` folder into your VST3 folder.

## Features

- **Three sound modes:** Modern (clean), Vintage (soft knee, RMS detection, even-harmonic saturation), Punch (higher effective ratio, transients pass through)
- Threshold, Ratio, Attack, Release / Auto release, Makeup / Auto makeup (RMS loudness matching)
- Input and Output gain, Dry/Wet for parallel compression
- Large needle meter: VU (0 VU = -18 dBFS) or gain reduction
- Oversampling Off / 2x / 4x / 8x with constant reported latency
- Factory and user presets (`.glubuspreset`)
- Dark and Retro themes, independent of the sound mode; interface size 100–200 %
- Stereo-linked detector with sidechain high-pass

## For developers: build from source (Windows)

Requirements: Visual Studio 2022 with C++, CMake 3.22+, Git. Run `build_windows.bat`; JUCE 8.0.6 is downloaded automatically.
To build the installer locally you also need [Inno Setup 6](https://jrsoftware.org/isdl.php): `iscc installer\GluBus.iss`.

Every push to `main` builds the plugin and installer in GitHub Actions (`GluBus-Windows` artifact); pushing a `v*` tag publishes a GitHub Release with the setup exe and portable zip.

## Tests

```
cmake -B build -DGLUBUS_TESTS=ON
cmake --build build --config Release --target GluBusTests
```
Run the resulting `GluBusTests`. It checks compression, release, latency alignment, auto makeup, aliasing, VU ballistics, presets and stability. Pass a folder name to regenerate the screenshots.

## Status
Version 1.2.0. Tests and pluginval (strictness 10) pass on Linux. Screenshots come from the Linux build.

## License
Licensed under the GNU Affero General Public License v3.0 — see [LICENSE](LICENSE).
