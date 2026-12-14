; Installer of vimix for Windows (Inno Setup 6)
; Built by .github/workflows/windows-build.yml from the portable package in dist\
;   iscc /DAppVersion=1.0.0 /DDistDir=..\dist /DOutputDir=..\installer windows\vimix.iss

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef DistDir
  #define DistDir "..\dist"
#endif
#ifndef OutputDir
  #define OutputDir "..\installer"
#endif

[Setup]
AppId={{6B0E5C2A-4D1F-4B8E-9C6A-7A1E2F3D4C5B}
AppName=vimix
AppVersion={#AppVersion}
AppVerName=vimix {#AppVersion}
AppPublisher=vimix (Bruno Herbelin), NDI build by luismesias777
AppPublisherURL=https://github.com/luismesias777/vimix
AppSupportURL=https://github.com/brunoherbelin/vimix
DefaultDirName={autopf}\vimix
DefaultGroupName=vimix
DisableProgramGroupPage=yes
LicenseFile={#DistDir}\COPYING.txt
OutputDir={#OutputDir}
OutputBaseFilename=vimix-setup-{#AppVersion}
UninstallDisplayIcon={app}\bin\vimix.exe
Compression=lzma2/max
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.18362
PrivilegesRequired=admin
WizardStyle=modern
CloseApplications=yes

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[InstallDelete]
; remove files of a previous version (plugins and DLLs change between builds)
Type: filesandordirs; Name: "{app}\bin"
Type: filesandordirs; Name: "{app}\lib"
Type: filesandordirs; Name: "{app}\libexec"

[Files]
Source: "{#DistDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\vimix"; Filename: "{app}\bin\vimix.exe"; WorkingDir: "{app}\bin"
Name: "{group}\{cm:UninstallProgram,vimix}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\vimix"; Filename: "{app}\bin\vimix.exe"; WorkingDir: "{app}\bin"; Tasks: desktopicon

[Run]
; allow vimix in the firewall (NDI and SRT use the local network)
Filename: "{sys}\netsh.exe"; Parameters: "advfirewall firewall delete rule name=""vimix"""; Flags: runhidden; StatusMsg: "Firewall..."
Filename: "{sys}\netsh.exe"; Parameters: "advfirewall firewall add rule name=""vimix"" dir=in action=allow program=""{app}\bin\vimix.exe"" enable=yes profile=private,domain"; Flags: runhidden; StatusMsg: "Firewall..."
; NDI runtime missing: offer to open the download page of NDI Tools
Filename: "https://ndi.video/tools/"; Description: "Descargar NDI Tools (necesario para NDI)"; Flags: postinstall shellexec skipifsilent unchecked; Check: not NdiRuntimeInstalled
Filename: "{app}\bin\vimix.exe"; Description: "{cm:LaunchProgram,vimix}"; WorkingDir: "{app}\bin"; Flags: postinstall nowait skipifsilent

[UninstallRun]
Filename: "{sys}\netsh.exe"; Parameters: "advfirewall firewall delete rule name=""vimix"""; Flags: runhidden; RunOnceId: "RemoveFirewallRule"

[Code]
function NdiRuntimeInstalled(): Boolean;
var
  dir: String;
begin
  Result := False;
  dir := GetEnv('NDI_RUNTIME_DIR_V6');
  if (dir <> '') and FileExists(AddBackslash(dir) + 'Processing.NDI.Lib.x64.dll') then
    Result := True;
  dir := GetEnv('NDI_RUNTIME_DIR_V5');
  if (dir <> '') and FileExists(AddBackslash(dir) + 'Processing.NDI.Lib.x64.dll') then
    Result := True;
end;

procedure CurPageChanged(CurPageID: Integer);
begin
  if (CurPageID = wpFinished) and (not NdiRuntimeInstalled()) then
    WizardForm.FinishedLabel.Caption := WizardForm.FinishedLabel.Caption + #13#10#13#10 +
      'No se encontró el NDI Runtime. Para recibir y enviar NDI, instale NDI Tools ' +
      '(gratis) desde https://ndi.video/tools/ y reinicie vimix.';
end;
