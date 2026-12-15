; Cratedig installer. Build it with scripts\make-installer.ps1, which passes the version and build folder.
; "All users" puts the VST3 in C:\Program Files\Common Files\VST3 (needs admin).
; "Just me" puts it in %LOCALAPPDATA%\Programs\Common\VST3, the per-user VST3 folder.
; The art next to this file is drawn by CratedigTests --installer-art installer.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef Artefacts
  #define Artefacts "..\build-ninja\Cratedig_artefacts\Release"
#endif

[Setup]
AppId={{B3A7E5D2-8C41-4F0E-9A6B-2D5C7F1E3A94}
AppName=Cratedig
AppVersion={#AppVersion}
AppVerName=Cratedig {#AppVersion}
AppPublisher=Plugins by Dom
AppPublisherURL=https://github.com/pluginsbydom/cratedig
AppCopyright=Copyright (c) 2026 Plugins by Dom
InfoBeforeFile=LICENSING.txt
VersionInfoVersion={#AppVersion}
VersionInfoDescription=Cratedig installer
DefaultDirName={autopf}\Plugins by Dom\Cratedig
DefaultGroupName=Cratedig
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog commandline
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir=..\dist
OutputBaseFilename=Cratedig-Setup
SetupIconFile=cratedig.ico
UninstallDisplayIcon={app}\cratedig.ico
UninstallDisplayName=Cratedig {#AppVersion}
WizardStyle=modern dynamic
WizardImageFile=wizard-100.png,wizard-125.png,wizard-150.png,wizard-175.png,wizard-200.png
WizardSmallImageFile=badge-100.png,badge-125.png,badge-150.png,badge-175.png,badge-200.png
; In dark mode the dynamic style reads these instead. The art is dark, so it suits both.
WizardImageFileDynamicDark=wizard-100.png,wizard-125.png,wizard-150.png,wizard-175.png,wizard-200.png
WizardSmallImageFileDynamicDark=badge-100.png,badge-125.png,badge-150.png,badge-175.png,badge-200.png
WizardImageAlphaFormat=defined
DisableWelcomePage=no
Compression=lzma2/max
SolidCompression=yes
CloseApplications=yes

[Types]
Name: "full"; Description: "VST3 plugin and standalone app"
Name: "plugin"; Description: "VST3 plugin only"
Name: "custom"; Description: "Custom"; Flags: iscustom

[Components]
Name: "vst3"; Description: "VST3 plugin (for FL Studio and other hosts)"; Types: full plugin custom; Flags: fixed
Name: "standalone"; Description: "Standalone app (browse and drag sounds outside a DAW)"; Types: full

[Tasks]
Name: "desktopicon"; Description: "Desktop shortcut for the standalone app"; Components: standalone; Flags: unchecked

[InstallDelete]
; An older bundle is removed first, so no stale files linger inside it.
Type: filesandordirs; Name: "{autocf}\VST3\Cratedig.vst3"

[Files]
Source: "{#Artefacts}\VST3\Cratedig.vst3\*"; DestDir: "{autocf}\VST3\Cratedig.vst3"; Components: vst3; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#Artefacts}\Standalone\Cratedig.exe"; DestDir: "{app}"; Components: standalone; Flags: ignoreversion
Source: "cratedig.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "LICENSING.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion
Source: "AGPL-3.0.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\assets\fonts\OFL.txt"; DestDir: "{app}"; DestName: "Fonts licence (OFL).txt"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Cratedig"; Filename: "{app}\Cratedig.exe"; Components: standalone
Name: "{autodesktop}\Cratedig"; Filename: "{app}\Cratedig.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\Cratedig.exe"; Description: "Open Cratedig now"; Components: standalone; Flags: nowait postinstall skipifsilent unchecked

[UninstallDelete]
Type: filesandordirs; Name: "{autocf}\VST3\Cratedig.vst3"

[Code]
procedure CurPageChanged(CurPageID: Integer);
var
  Folder: String;
begin
  if CurPageID <> wpFinished then
    Exit;
  Folder := ExpandConstant('{autocf}\VST3');
  if IsAdminInstallMode then
    WizardForm.FinishedLabel.Caption :=
      'Cratedig is installed in ' + Folder + '.' + #13#10#13#10 +
      'In FL Studio, open Options > Manage plugins and click Find installed plugins. ' +
      'Cratedig then appears under Generators.' + #13#10#13#10 +
      'Your folders, favorites and tag edits are kept in %APPDATA%\Cratedig, and uninstalling leaves them there.'
  else
    WizardForm.FinishedLabel.Caption :=
      'Cratedig is installed for you only, in ' + Folder + '.' + #13#10#13#10 +
      'FL Studio does not look in this folder by default. In Options > Manage plugins, ' +
      'add it to the plugin search paths, then click Find installed plugins.' + #13#10#13#10 +
      'Your folders, favorites and tag edits are kept in %APPDATA%\Cratedig, and uninstalling leaves them there.';
  WizardForm.AdjustLabelHeight(WizardForm.FinishedLabel);
end;
