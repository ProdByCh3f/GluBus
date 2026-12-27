# GluBus — install in 3 steps (Windows)

**GluBus** is a VST3 glue / bus compressor for FL Studio, Ableton Live, Cubase, REAPER, Bitwig and other DAWs. Nothing to compile or build.

## How to install

1. Download **`GluBus-{{VERSION}}-Setup.exe`** from **Assets** below and run it. When Windows asks, choose **"Install just for me"** — no administrator password is needed.
   - If Windows SmartScreen shows an "Unknown publisher" warning, click **More info → Run anyway**. The installer is built from this open-source repo in GitHub Actions and is not code-signed with a paid certificate.
2. **Rescan plugins in your DAW**, then load **GluBus** under *Dynamics / Compressors*:
   - **FL Studio:** `Options → Manage plugins → Find missing plugins` (or `Refresh plugin list`), then add GluBus in the mixer.
   - **Ableton Live:** `Options → Preferences → Plug-ins → VST3 → Rescan`.
   - **Cubase / REAPER / Bitwig / Studio One:** use "Rescan Plugins" in the plugin manager.
3. Done! The installer places `GluBus.vst3` in `%LOCALAPPDATA%\Programs\Common\VST3\GluBus.vst3` ("just for me") or `C:\Program Files\Common Files\VST3\GluBus.vst3` ("for all users"). It also optionally installs **GluBus.exe**, a standalone app so you can audition the compressor without a DAW.

### If the plugin doesn't show up in your DAW
- Restart your DAW after rescanning.
- Make sure VST3 scanning is enabled in your DAW's plugin settings (not only VST2).
- Check that the whole `GluBus.vst3` folder sits in one of the VST3 folders above; when installing manually from the ZIP, keep the `VST3\GluBus.vst3\...` structure intact.
- Uninstall via Windows Settings → Apps → GluBus (or the *Uninstall GluBus* Start Menu shortcut).

Prefer no installer? Download **`GluBus-{{VERSION}}-Windows.zip`** and copy the whole `GluBus.vst3` folder into `%LOCALAPPDATA%\Programs\Common\VST3` or `C:\Program Files\Common Files\VST3`.

Full README: https://github.com/ProdByCh3f/GluBus/blob/main/README.md
