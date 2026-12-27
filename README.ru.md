# GluBus

Glue-компрессор (bus compressor), VST3 и Standalone, C++ / JUCE. [English](README.md)

![Тёмная тема, Gain Reduction](docs/dark-gr.png)
![Retro-тема, VU](docs/retro-vu.png)
![Режим Punch](docs/punch.png)

- Режимы звука: Modern (чистый), Vintage (мягкий, с сатурацией), Punch (агрессивный, пропускает атаку)
- Threshold, Ratio, Attack, Release / Auto release, Makeup / Auto makeup
- Input / Output gain, Dry/Wet
- Стрелочный индикатор: VU (0 VU = -18 dBFS) или Gain Reduction
- Oversampling Off / 2x / 4x / 8x
- Заводские и свои пресеты
- Темы Dark и Retro независимо от режима звука, масштаб 100–200 %

## Сборка под Windows
Visual Studio 2022 (C++), CMake, Git. Запустите `build_windows.bat` и скопируйте
`build-win\GluBus_artefacts\Release\VST3\GluBus.vst3` в `C:\Program Files\Common Files\VST3`.

## Лицензия
GNU Affero General Public License v3.0 — см. [LICENSE](LICENSE).
