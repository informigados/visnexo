[Setup]
AppId=INformigados.INsectGuardAI.Preview
AppName=Visnexo
AppVersion=1.3.0
AppPublisher=INformigados
AppPublisherURL=https://informigados.com.br/
DefaultDirName={localappdata}\Programs\Visnexo
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\out
OutputBaseFilename=Visnexo-1.3.0-windows-x64-setup
Compression=lzma2/fast
SolidCompression=yes
UninstallDisplayIcon={app}\Visnexo.exe
SetupIconFile=..\images\app\Visnexo.ico
WizardStyle=modern
ShowLanguageDialog=yes
LanguageDetectionMethod=none
UsePreviousLanguage=no

[Languages]
Name: "brazilianportuguese"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "portuguese"; MessagesFile: "compiler:Languages\Portuguese.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Registry]
Root: HKCU; Subkey: "Software\INformigados\Visnexo"; ValueType: string; ValueName: "language"; ValueData: "pt-BR"; Languages: brazilianportuguese
Root: HKCU; Subkey: "Software\INformigados\Visnexo"; ValueType: string; ValueName: "language"; ValueData: "pt-PT"; Languages: portuguese
Root: HKCU; Subkey: "Software\INformigados\Visnexo"; ValueType: string; ValueName: "language"; ValueData: "es"; Languages: spanish
Root: HKCU; Subkey: "Software\INformigados\Visnexo"; ValueType: string; ValueName: "language"; ValueData: "en"; Languages: english

[Files]
Source: "..\out\Visnexo-1.3.0\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{autoprograms}\Visnexo"; Filename: "{app}\Visnexo.exe"; WorkingDir: "{app}"; AppUserModelID: "INformigados.Visnexo"
Name: "{userdesktop}\Visnexo"; Filename: "{app}\Visnexo.exe"; WorkingDir: "{app}"; AppUserModelID: "INformigados.Visnexo"

[InstallDelete]
Type: files; Name: "{autoprograms}\INsectGuard AI.lnk"

[Run]
Filename: "{app}\Visnexo.exe"; Description: "{cm:LaunchProgram,Visnexo}"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent
