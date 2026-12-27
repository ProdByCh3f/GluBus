; GluBus Windows installer — Inno Setup 6
; Local build:  iscc installer\GluBus.iss
; CI build:     iscc /DMyAppVersion=1.2.0 /DSourceDir=... /DOutputDir=... installer\GluBus.iss

#ifndef MyAppVersion
  #define MyAppVersion "1.2.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\build-win\GluBus_artefacts\Release"
#endif
#ifndef OutputDir
  #define OutputDir "..\dist"
#endif

#define MyAppName "GluBus"
#define MyAppPublisher "Mucha"
#define MyAppURL "https://github.com/ProdByCh3f/GluBus"

[Setup]
AppId={{9B4E6A0E-2E3D-4B84-9E9B-7E5D2C1F8A31}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}/issues
AppUpdatesURL={#MyAppURL}/releases
DefaultDirName={code:GetAppDir}
DefaultGroupName={#MyAppName}
DisableDirPage=yes
DisableProgramGroupPage=yes
OutputDir={#OutputDir}
OutputBaseFilename=GluBus-{#MyAppVersion}-Setup
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
LicenseFile=..\LICENSE
ShowLanguageDialog=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[CustomMessages]
WelcomeLabel1=GluBus {#MyAppVersion} - VST3 glue compressor
WelcomeLabel2=This installs the VST3 plugin for your DAW (FL Studio, Ableton Live, Cubase, REAPER, Bitwig Studio, ...) and optionally the standalone app.{n}{n}When Windows asks, choose "Install just for me" if you are the only person using this computer - no administrator password is needed.
VST3Component=GluBus VST3 plugin (needed for your DAW)
StandaloneComponent=GluBus standalone app (can be used without a DAW)
FinishedHeadingLabel=GluBus is installed - one last step!
DoneNote=Open your DAW and rescan plugins, then load GluBus under Dynamics / Compressors.{n}{n}FL Studio: Options > Manage plugins > Find missing plugins (or Refresh plugin list).{n}Ableton Live: Options > Preferences > Plug-ins > VST3 > Rescan.{n}Other DAWs: use "Rescan plugins" in the plugin manager.{n}{n}Quick guide: {#MyAppURL}/releases

[Components]
Name: "vst3"; Description: "{cm:VST3Component}"; Types: full compact custom; Flags: fixed
Name: "standalone"; Description: "{cm:StandaloneComponent}"; Types: full custom

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Components: standalone; Flags: unchecked

[Files]
Source: "{#SourceDir}\VST3\GluBus.vst3\*"; DestDir: "{code:GetVST3Dir}\GluBus.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs; Components: vst3
Source: "{#SourceDir}\Standalone\GluBus.exe"; DestDir: "{app}"; Flags: ignoreversion; Components: standalone
Source: "..\README.md"; DestDir: "{app}"; DestName: "README.md"; Flags: ignoreversion; Components: standalone

[Icons]
Name: "{group}\GluBus"; Filename: "{app}\GluBus.exe"; Components: standalone
Name: "{autodesktop}\GluBus"; Filename: "{app}\GluBus.exe"; Tasks: desktopicon; Components: standalone
Name: "{group}\Uninstall GluBus"; Filename: "{uninstallexe}"

[Registry]
Root: HKLM; Subkey: "Software\Mucha\GluBus"; ValueType: string; ValueName: "VST3Dir"; ValueData: "{code:GetVST3Dir}"; Flags: uninsdeletekeyifempty; Check: IsAdminInstallMode
Root: HKCU; Subkey: "Software\Mucha\GluBus"; ValueType: string; ValueName: "VST3Dir"; ValueData: "{code:GetVST3Dir}"; Flags: uninsdeletekeyifempty; Check: not IsAdminInstallMode

[UninstallDelete]
Type: filesandordirs; Name: "{code:GetUninstallVST3Dir}\GluBus.vst3"

[Code]
function GetAppDir(Param: string): string;
begin
  if IsAdminInstallMode then
    Result := ExpandConstant('{commonpf64}\Mucha\GluBus')
  else
    Result := ExpandConstant('{localappdata}\Programs\Mucha\GluBus');
end;

function GetVST3Dir(Param: string): string;
var
  EnvOverride: string;
begin
  { Allows isolated testing of the installer without touching system folders. }
  EnvOverride := GetEnv('GLUBUS_VST3_DIR');
  if EnvOverride <> '' then
  begin
    Result := EnvOverride;
    Exit;
  end;
  if IsAdminInstallMode then
    Result := ExpandConstant('{commoncf}\VST3')
  else
    Result := ExpandConstant('{localappdata}\Programs\Common\VST3');
end;

function GetUninstallVST3Dir(Param: string): string;
var
  Found: string;
begin
  Result := GetVST3Dir('');
  if IsAdminInstallMode then
  begin
    if RegQueryStringValue(HKLM, 'Software\Mucha\GluBus', 'VST3Dir', Found) then
      Result := Found;
  end
  else if RegQueryStringValue(HKCU, 'Software\Mucha\GluBus', 'VST3Dir', Found) then
    Result := Found;
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  { CustomMessage returns the text for the currently selected language. }
  if (CurStep = ssDone) and (not WizardSilent) then
    MsgBox(CustomMessage('FinishedHeadingLabel') + #13#10#13#10 +
      CustomMessage('DoneNote'), mbInformation, MB_OK);
end;
