#define MyAppName "PrecisionArm Qt Controller"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "PrecisionArm"
#define MyAppExeName "precisionarm_app.exe"
#define MySourceDir "dist\\PrecisionArmQtController-win64"

[Setup]
AppId={{A7B0D8F3-0D87-4B87-B95A-3DCD10D1AF59}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\PrecisionArm Qt Controller
DefaultGroupName=PrecisionArm Qt Controller
OutputDir=dist
OutputBaseFilename=PrecisionArmQtController-Setup
Compression=lzma
SolidCompression=yes
WizardStyle=modern
ArchitecturesInstallIn64BitMode=x64compatible
DisableDirPage=no

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop icon"; GroupDescription: "Additional icons:"; Flags: unchecked

[Files]
Source: "{#MySourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\PrecisionArm Qt Controller"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\Uninstall PrecisionArm Qt Controller"; Filename: "{uninstallexe}"
Name: "{autodesktop}\PrecisionArm Qt Controller"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Launch PrecisionArm Qt Controller"; Flags: nowait postinstall skipifsilent
