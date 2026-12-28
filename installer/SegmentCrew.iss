#define AppVersion "1.3.0"

[Setup]
AppId={{D7438E60-B49A-479F-91D4-CCF261F80442}
AppName=SegmentCrew Desktop
AppVersion={#AppVersion}
AppPublisher=SegmentCrew Desktop contributors
DefaultDirName={autopf}\SegmentCrew
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
DisableProgramGroupPage=yes
DisableWelcomePage=no
WizardStyle=modern
UninstallDisplayIcon={app}\SegmentCrew.exe
SetupIconFile=..\assets\segmentcrew.ico
LicenseFile=..\LICENSE
OutputDir=..\dist
OutputBaseFilename=SegmentCrew-Setup-{#AppVersion}
Compression=lzma2
SolidCompression=yes
CloseApplications=yes
RestartApplications=no
SetupLogging=yes

[Tasks]
Name: desktopicon; Description: "Create a desktop shortcut"; Flags: unchecked
Name: startup; Description: "Start SegmentCrew when I sign in to Windows"; Flags: unchecked

[Files]
Source: "..\dist\SegmentCrew.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion
Source: "..\vendor\LICENSE"; DestDir: "{app}"; DestName: "SegmentCrew-LICENSE.txt"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\VALIDATION.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\THIRD_PARTY.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\themes\*.ini"; DestDir: "{app}\Themes"; Flags: ignoreversion
Source: "..\docs\THEMES.md"; DestDir: "{app}\docs"; Flags: ignoreversion

[InstallDelete]
Type: files; Name: "{userstartup}\SegmentCrew.lnk"
Type: files; Name: "{autodesktop}\SegmentCrew.lnk"

[Icons]
Name: "{autoprograms}\SegmentCrew"; Filename: "{app}\SegmentCrew.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\SegmentCrew"; Filename: "{app}\SegmentCrew.exe"; WorkingDir: "{app}"; Tasks: desktopicon
Name: "{userstartup}\SegmentCrew"; Filename: "{app}\SegmentCrew.exe"; WorkingDir: "{app}"; Tasks: startup

[Run]
Filename: "{app}\SegmentCrew.exe"; Description: "Launch SegmentCrew Desktop"; Flags: nowait postinstall skipifsilent

[Code]
function CloseClock: Boolean;
var
  Window: HWND;
  Attempt: Integer;
begin
  Window := FindWindowByWindowName('SegmentCrew controller');
  if Window <> 0 then
    PostMessage(Window, $0010, 0, 0);
  for Attempt := 1 to 60 do begin
    if not CheckForMutexes('Local\SegmentCrew.Native.Widget.Singleton') then begin
      Result := True;
      Exit;
    end;
    Sleep(50);
  end;
  Result := False;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not CloseClock then
    Result := 'Please exit SegmentCrew using its notification-area icon, then retry.';
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if (CurUninstallStep = usUninstall) and (not CloseClock) then
    RaiseException('Please exit SegmentCrew using its notification-area icon, then retry.');
end;
