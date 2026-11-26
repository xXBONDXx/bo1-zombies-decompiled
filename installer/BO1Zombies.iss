; BO1Zombies-Setup.exe (Inno Setup 6). The GitHub build compiles it from the packaged game folder (tools\package.ps1):
;   ISCC.exe /DAppVersion=1.0.<n> installer\BO1Zombies.iss       -> dist\BO1Zombies-Setup.exe
; It installs the game folder for the current user (no administrator rights), makes the desktop and Start menu
; shortcuts and starts the launcher, which copies the original game's files from the player's Black Ops install on its
; first start (tools\launcher\launcher.cpp). Uninstalling removes the whole game folder, copied files included, so the
; folder must be a new or empty one (checked on the folder page).

#ifndef AppVersion
  #define AppVersion "1.0"
#endif

[Setup]
AppId={{B88A1F48-BBAF-48CF-B92E-A221DE6BC2DC}
AppName=BO1 Zombies
AppVersion={#AppVersion}
AppPublisher=BO1 Zombies
DefaultDirName={userpf}\BO1 Zombies
DisableProgramGroupPage=yes
PrivilegesRequired=lowest
OutputDir=..\dist
OutputBaseFilename=BO1Zombies-Setup
SetupIconFile=..\tools\launcher\launcher.ico
UninstallDisplayIcon={app}\BO1 Zombies.exe
UninstallDisplayName=BO1 Zombies
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
DirExistsWarning=no
; the original game's files the launcher copies on the first start (about 11 GB)
ExtraDiskSpaceRequired=12884901888

[Files]
Source: "..\dist\BO1Zombies\*"; DestDir: "{app}"; Flags: recursesubdirs createallsubdirs ignoreversion

[Icons]
Name: "{autodesktop}\BO1 Zombies"; Filename: "{app}\BO1 Zombies.exe"; WorkingDir: "{app}"
Name: "{autoprograms}\BO1 Zombies"; Filename: "{app}\BO1 Zombies.exe"; WorkingDir: "{app}"
; the free gun pack is compiled once on the player's PC with the Black Ops Mod Tools (mods\freeguns\build_weapons.ps1)
Name: "{autoprograms}\BO1 Zombies - Build free guns"; Filename: "{app}\Build free guns.bat"; WorkingDir: "{app}"

[Run]
Filename: "{app}\BO1 Zombies.exe"; WorkingDir: "{app}"; Description: "Play BO1 Zombies now (the first start copies the game files from your Black Ops install)"; Flags: postinstall nowait skipifsilent

[UninstallDelete]
; the copied game files, the player's settings and logs: everything in the game folder
Type: filesandordirs; Name: "{app}"

[Code]
function DirIsEmpty(Dir: String): Boolean;
var
  Find: TFindRec;
begin
  Result := True;
  if FindFirst(AddBackslash(Dir) + '*', Find) then
  begin
    try
      repeat
        if (Find.Name <> '.') and (Find.Name <> '..') then
        begin
          Result := False;
          Break;
        end;
      until not FindNext(Find);
    finally
      FindClose(Find);
    end;
  end;
end;

// the uninstaller removes the whole folder: only a new folder, an empty one, or an earlier BO1 Zombies install
function NextButtonClick(CurPageID: Integer): Boolean;
var
  Dir: String;
begin
  Result := True;
  if CurPageID = wpSelectDir then
  begin
    Dir := WizardDirValue;
    if DirExists(Dir) and not FileExists(AddBackslash(Dir) + 'BO1Zombies.exe') and not DirIsEmpty(Dir) then
    begin
      MsgBox('That folder already has other files in it. Pick a new or empty folder for BO1 Zombies '
        + '(uninstalling it later removes the whole folder).', mbError, MB_OK);
      Result := False;
    end;
  end;
end;
