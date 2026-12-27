# GluBus — установка за 3 шага (Windows)

**GluBus** — VST3 glue-компрессор (шина/мастер-компрессор) для FL Studio, Ableton Live, Cubase, REAPER, Bitwig и других DAW. Ничего собирать и компилировать не нужно.

## Как установить

1. Скачайте **`GluBus-{{VERSION}}-Setup.exe`** ниже (в разделе **Assets**).
2. Запустите его. Если Windows спросит *«Установить для всех пользователей / только для меня»* — выберите **«Только для меня»**, пароль администратора не нужен. Далее нажимайте «Далее» → «Установить».
   - Если Windows покажет предупреждение «Неизвестный издатель» (SmartScreen), нажмите **«Дополнительно» → «Выполнить в любом случае»**: установщик не подписан платным сертификатом, но сборка делается прямо в GitHub Actions из открытого кода.
3. **Откройте DAW и обновите список плагинов**, затем загрузите **GluBus** (раздел *Dynamics / Compressors*):
   - **FL Studio:** `Options → Manage plugins → Find missing plugins` (или `Refresh plugin list`), затем добавьте GluBus в микшер.
   - **Ableton Live:** `Options → Preferences → Plug-ins → VST3 → Rescan`.
   - **Cubase / REAPER / Bitwig / Studio One:** «Rescan Plugins» / «Пересканировать плагины» в менеджере плагинов.

Готово! Плагин ставится в `C:\Users\<ВашеИмя>\AppData\Local\Programs\Common\VST3\GluBus.vst3` (при установке «только для меня») или в `C:\Program Files\Common Files\VST3\GluBus.vst3` (для всех). Вместе с VST3 по желанию ставится и отдельная программа **GluBus.exe** — её можно открыть без DAW, чтобы сразу послушать компрессор.

### Если плагин не появился в DAW
- Перезапустите DAW после обновления списка плагинов.
- Проверьте, что в настройках DAW включён поиск **VST3** (не только VST2).
- Убедитесь, что папка `GluBus.vst3` лежит в одной из двух папок выше; при ручной установке распакуйте **GluBus-{{VERSION}}-Windows.zip** целиком, сохранив структуру `VST3\GluBus.vst3\...`.
- Удалить плагин можно через «Панель управления → Программы и компоненты → GluBus» (или ярлык *Uninstall GluBus* в меню «Пуск»).

---

## Quick start (English)

1. Download **`GluBus-{{VERSION}}-Setup.exe`** from **Assets** below and run it. Choose **"Install just for me"** if you're the only user of this PC (no admin rights needed). If Windows SmartScreen warns about an unknown publisher, click **More info → Run anyway**.
2. Open your DAW, **rescan plugins**, and load **GluBus** under *Dynamics / Compressors*.
   - **FL Studio:** `Options → Manage plugins → Find missing plugins`
   - **Ableton Live:** `Options → Preferences → Plug-ins → VST3 → Rescan`
3. Prefer no installer? Download **`GluBus-{{VERSION}}-Windows.zip`** and copy the whole `GluBus.vst3` folder into `%LOCALAPPDATA%\Programs\Common\VST3` or `C:\Program Files\Common Files\VST3`.

Full guide: [README.md](https://github.com/ProdByCh3f/GluBus/blob/main/README.md) · [README.ru.md](https://github.com/ProdByCh3f/GluBus/blob/main/README.ru.md)
