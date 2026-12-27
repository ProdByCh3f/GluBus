# GluBus

Glue-компрессор (компрессор на шину / мастер) — **VST3** и Standalone, C++ / JUCE. [English](README.md)

![Тёмная тема, Gain Reduction](docs/dark-gr.png)
![Retro-тема, VU](docs/retro-vu.png)
![Режим Punch](docs/punch.png)

## Как установить (Windows, 2 минуты)

**[⬇ Скачать установщик в последнем релизе](https://github.com/ProdByCh3f/GluBus/releases/latest)** — файл `GluBus-X.Y.Z-Setup.exe` в разделе **Assets**.

1. Запустите установщик. Когда Windows спросит, выберите **«Установить только для меня»** — пароль администратора не нужен.
2. **Обновите список плагинов в DAW** и загрузите **GluBus** (раздел *Dynamics / Compressors*):
   - **FL Studio:** `Options → Manage plugins → Find missing plugins`
   - **Ableton Live:** `Options → Preferences → Plug-ins → VST3 → Rescan`
   - В других DAW: «Пересканировать плагины» в менеджере плагинов.
3. Если Windows ругается «Неизвестный издатель» (SmartScreen), нажмите **«Дополнительно» → «Выполнить в любом случае»**: установщик собирается из этого открытого репозитория, но не подписан платным сертификатом.

Установщик кладёт `GluBus.vst3` в `%LOCALAPPDATA%\Programs\Common\VST3` («только для меня») или в `C:\Program Files\Common Files\VST3` («для всех»), а также по желанию ставит отдельную программу `GluBus.exe` — её можно открыть без DAW и сразу послушать плагин. Удалить можно в «Параметры → Приложения». Не хотите установщик? Скачайте `GluBus-X.Y.Z-Windows.zip` из того же релиза и скопируйте папку `GluBus.vst3` целиком в свою папку VST3.

## Возможности

- Режимы звука: Modern (чистый), Vintage (мягкий, с сатурацией), Punch (агрессивный, пропускает атаку)
- Threshold, Ratio, Attack, Release / Auto release, Makeup / Auto makeup
- Input / Output gain, Dry/Wet
- Стрелочный индикатор: VU (0 VU = -18 dBFS) или Gain Reduction
- Oversampling Off / 2x / 4x / 8x
- Заводские и свои пресеты
- Темы Dark и Retro независимо от режима звука, масштаб 100–200 %

## Для разработчиков: сборка из исходников

Visual Studio 2022 (C++), CMake, Git. Запустите `build_windows.bat` — JUCE 8.0.6 скачается автоматически.
Для сборки установщика локально понадобится [Inno Setup 6](https://jrsoftware.org/isdl.php): `iscc installer\GluBus.iss`.

Каждый push в `main` собирает плагин и установщик в GitHub Actions (артефакт `GluBus-Windows`); push тега `v*` публикует релиз на GitHub с установщиком и portable-архивом.

## Лицензия

GNU Affero General Public License v3.0 — см. [LICENSE](LICENSE).
