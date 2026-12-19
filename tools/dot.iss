#define App "DOT ENGINE"
[Setup]
AppId={{2E50F72A-905C-459E-8170-7F2D596AC460}
AppName={#App}
AppVersion=0.1.0
AppPublisher=DS_DEX_DEV Studios
AppCopyright=Dandusnehith / DS_DEX_DEV Studios
DefaultDirName={localappdata}\Programs\DOT ENGINE
DefaultGroupName=DOT ENGINE
DisableProgramGroupPage=yes
DisableDirPage=no
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.22000
ChangesAssociations=yes
SetupIconFile=dot.ico
UninstallDisplayIcon={app}\DOT ENGINE HUB.exe
OutputDir=..\DOT_ENGINE_RELEASE\Installer
OutputBaseFilename=DOT ENGINE Setup
Compression=lzma2/fast
SolidCompression=yes
WizardStyle=modern
CloseApplications=yes
RestartApplications=no

[Tasks]
Name: desktop; Description: "Create desktop shortcuts"; Flags: unchecked
Name: associate; Description: "Register .dotproj projects with DOT ENGINE EDITOR"

[Files]
Source: "..\DOT_ENGINE_RELEASE\Applications\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\DOT ENGINE HUB"; Filename: "{app}\DOT ENGINE HUB.exe"
Name: "{group}\DOT ENGINE EDITOR"; Filename: "{app}\DOT ENGINE EDITOR.exe"
Name: "{userdesktop}\DOT ENGINE HUB"; Filename: "{app}\DOT ENGINE HUB.exe"; Tasks: desktop
Name: "{userdesktop}\DOT ENGINE EDITOR"; Filename: "{app}\DOT ENGINE EDITOR.exe"; Tasks: desktop

[Registry]
Root: HKCU; Subkey: "Software\Classes\.dotproj"; ValueType: string; ValueName: ""; ValueData: "DOTENGINE.Project.1"; Flags: createvalueifdoesntexist uninsdeletevalue uninsdeletekeyifempty; Tasks: associate; Check: CanAssociate
Root: HKCU; Subkey: "Software\Classes\.dotproj\OpenWithProgids"; ValueType: string; ValueName: "DOTENGINE.Project.1"; ValueData: ""; Flags: uninsdeletevalue uninsdeletekeyifempty; Tasks: associate
Root: HKCU; Subkey: "Software\Classes\DOTENGINE.Project.1"; ValueType: string; ValueName: ""; ValueData: "DOT ENGINE project"; Flags: uninsdeletekey; Tasks: associate
Root: HKCU; Subkey: "Software\Classes\DOTENGINE.Project.1\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\DOT ENGINE EDITOR.exe,0"; Tasks: associate
Root: HKCU; Subkey: "Software\Classes\DOTENGINE.Project.1\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\DOT ENGINE EDITOR.exe"" ""%1"""; Tasks: associate

[Run]
Filename: "{app}\DOT ENGINE HUB.exe"; Description: "Launch DOT ENGINE HUB"; Flags: postinstall nowait skipifsilent

[Code]
function CanAssociate: Boolean;
var Existing: String;
begin
  Result := not RegQueryStringValue(HKCU,'Software\Classes\.dotproj','',Existing) or (Existing = 'DOTENGINE.Project.1');
end;
