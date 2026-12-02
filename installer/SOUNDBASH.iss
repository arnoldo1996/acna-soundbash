#define MyAppName "ACNA SOUNDBASH"
#define MyAppVersion "0.8.1"
#define MyAppPublisher "ACNA Audio"
#define MyAppURL "https://acna.audio"
#define MyAppExeName "ACNA SOUNDBASH.exe"

[Setup]
WizardImageFile=..\Assets\acna-wizard.bmp
WizardSmallImageFile=..\Assets\acna-wizard-small.bmp
SetupIconFile=..\Assets\acna-audio.ico
AppId={{B4E7C2D9-6F1A-4C58-9D3E-7A1F2C8B5E40}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
AppPublisherURL={#MyAppURL}
AppSupportURL={#MyAppURL}
DefaultDirName={autopf}\ACNA Audio\ACNA SOUNDBASH
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=ACNA_SOUNDBASH_{#MyAppVersion}_Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayIcon={app}\{#MyAppExeName}
UninstallDisplayName={#MyAppName} {#MyAppVersion}
VersionInfoVersion={#MyAppVersion}
VersionInfoCompany={#MyAppPublisher}
VersionInfoDescription={#MyAppName} installer

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; GroupDescription: "Shortcuts:"

[Files]
Source: "..\build\SOUNDBASH_artefacts\Release\VST3\ACNA SOUNDBASH.vst3\*"; DestDir: "{commoncf}\VST3\ACNA SOUNDBASH.vst3"; Flags: recursesubdirs createallsubdirs ignoreversion
Source: "..\build\SOUNDBASH_artefacts\Release\Standalone\ACNA SOUNDBASH.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\docs\*.docx"; DestDir: "{app}\docs"; Flags: ignoreversion skipifsourcedoesntexist
Source: "..\docs\*.md"; DestDir: "{app}\docs"; Flags: ignoreversion skipifsourcedoesntexist

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\Manual"; Filename: "{app}\docs"
Name: "{group}\Uninstall {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Launch {#MyAppName}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf}\VST3\ACNA SOUNDBASH.vst3"
