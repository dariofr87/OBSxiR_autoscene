; Inno Setup script for OBSxiR_autoscene.
; Built in CI: iscc /DAppVersion=x.y.z /DSourceDir=<release\Config\OBSxiR_autoscene> /O<outdir> /F<name> installer.iss
; Installs to C:\ProgramData\obs-studio\plugins\OBSxiR_autoscene, which OBS loads automatically.
; OBS 33+ wants the .dll in that folder; OBS 32 and older want it in bin\64bit.

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #error SourceDir must point to the packaged plugin folder
#endif

[Setup]
AppId={{7CF75CB2-5C04-4B9D-8335-EEBCB11A1009}
AppName=OBSxiR AutoScene
AppVersion={#AppVersion}
DefaultDirName={commonappdata}\obs-studio\plugins\OBSxiR_autoscene
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
UninstallDisplayName=OBSxiR AutoScene (OBS plugin)
OutputBaseFilename=OBSxiR_autoscene-setup

[Messages]
WelcomeLabel2=This installs the OBSxiR AutoScene plugin for OBS Studio.%n%nClose OBS before continuing.

[InstallDelete]
; Remove the other layout from a previous install so OBS never loads the plugin twice.
Type: files; Name: "{app}\OBSxiR_autoscene.dll"
Type: filesandordirs; Name: "{app}\bin"

[Files]
Source: "{#SourceDir}\bin\64bit\OBSxiR_autoscene.dll"; DestDir: "{app}"; Check: UseFlatLayout; Flags: ignoreversion
Source: "{#SourceDir}\bin\64bit\OBSxiR_autoscene.dll"; DestDir: "{app}\bin\64bit"; Check: not UseFlatLayout; Flags: ignoreversion
Source: "{#SourceDir}\data\*"; DestDir: "{app}\data"; Flags: ignoreversion recursesubdirs createallsubdirs

[Code]
// True unless an installed OBS older than 33 is found.
function UseFlatLayout: Boolean;
var
  Dir, Version: String;
  Major: Integer;
begin
  Result := True;
  if not RegQueryStringValue(HKLM64, 'SOFTWARE\OBS Studio', '', Dir) then
    Dir := ExpandConstant('{commonpf64}\obs-studio');
  if GetVersionNumbersString(Dir + '\bin\64bit\obs64.exe', Version) then
  begin
    Major := StrToIntDef(Copy(Version, 1, Pos('.', Version) - 1), 33);
    Result := Major >= 33;
  end;
end;
