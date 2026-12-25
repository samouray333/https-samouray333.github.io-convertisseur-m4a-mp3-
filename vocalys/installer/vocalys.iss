[Setup]
AppId={{6C1F6E0B-6C0E-4C0E-9C39-3E2C7A5B9D41}
AppName=Vocalys
AppVersion=1.1.0
AppPublisher=QMtech
DefaultDirName={autopf}\QMtech\Vocalys
DisableDirPage=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\out
OutputBaseFilename=Vocalys-Setup-1.1.0
SolidCompression=yes
[Languages]
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"
[Files]
Source: "..\out\Vocalys.vst3\*"; DestDir: "{commoncf64}\VST3\Vocalys.vst3"; Flags: recursesubdirs ignoreversion
Source: "..\out\Vocalys.exe"; DestDir: "{app}"; Flags: ignoreversion
[Icons]
Name: "{autoprograms}\Vocalys"; Filename: "{app}\Vocalys.exe"
