[Setup]
AppId=Pulse.ProcessManager.david_k_
AppName=Pulse
AppPublisher=david_k_
AppPublisherURL=https://github.com/David35872/Pulse
AppVersion=11.0.1
VersionInfoVersion=11.0.1.0
VersionInfoDescription=Pulse Setup
VersionInfoProductName=Pulse
DefaultDirName={localappdata}\Programs\Pulse
DefaultGroupName=Pulse
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
DisableWelcomePage=no
DisableDirPage=no
DisableProgramGroupPage=yes
DisableReadyPage=no
AllowUNCPath=no
WizardStyle=modern dark
SetupIconFile=..\assets\pulse.ico
WizardImageFile=..\build\side.bmp
WizardSmallImageFile=..\build\mark.bmp
WizardImageStretch=yes
UninstallDisplayIcon={app}\Pulse.exe
OutputDir=..\dist
OutputBaseFilename=PulseSetup-Wizard
Compression=lzma2
SolidCompression=yes
CloseApplications=no
RestartApplications=no
UsePreviousTasks=no

[Messages]
WelcomeLabel1=Welcome to Pulse Setup
WelcomeLabel2=Install Pulse 11.0.1 for your Windows account.%n%nMonitor system activity and manage performance profiles for your games. Your saved rules are kept when you update.%n%nBefore continuing, choose Exit from the Pulse system tray menu.
FinishedHeadingLabel=Pulse is ready
FinishedLabel=Pulse is installed. You can open it from the Start menu or launch it now.%n%nUse Options > Game Optimization to enable automatic game profiles.

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Shortcuts"
Name: "startup"; Description: "Start Pulse in the system &tray when I sign in"; GroupDescription: "Startup"; Check: DefaultStartup
Name: "startupoff"; Description: "Start Pulse in the system &tray when I sign in"; GroupDescription: "Startup"; Flags: unchecked; Check: KeepOff

[Files]
Source: "..\Pulse.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{userprograms}\Pulse"; Filename: "{app}\Pulse.exe"; WorkingDir: "{app}"
Name: "{userdesktop}\Pulse"; Filename: "{app}\Pulse.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\Pulse.exe"; Description: "&Launch Pulse"; Flags: nowait postinstall skipifsilent

[Code]
const
  PrefKey = 'Software\Pulse Process Manager';
  PrefName = 'StartupCommandV7';
  RunKey = 'Software\Microsoft\Windows\CurrentVersion\Run';
  RunName = 'Pulse Process Manager';

function KeepOff: Boolean;
var
  Value: String;
begin
  Result := RegQueryStringValue(HKCU, PrefKey, PrefName, Value) and
    ((Value = 'Off') or not RegValueExists(HKCU, RunKey, RunName));
end;

function DefaultStartup: Boolean;
begin
  Result := not KeepOff;
end;

function Command: String;
begin
  Result := '"' + ExpandConstant('{app}\Pulse.exe') + '" --tray';
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if FindWindowByClassName('Pulse.ProcessManager.Main.1') <> 0 then
    Result := 'Choose Exit from the Pulse tray menu and try again.';
  if Length(Command) >= 260 then Result := 'Please choose a shorter install folder.';
end;

procedure CurStepChanged(CurStep: TSetupStep);
var
  Existing, Previous, NewValue: String;
  OK: Boolean;
begin
  if CurStep <> ssPostInstall then exit;
  Existing := '';
  Previous := '';
  RegQueryStringValue(HKCU, PrefKey, PrefName, Previous);
  if RegValueExists(HKCU, RunKey, RunName) then begin
    if not RegQueryStringValue(HKCU, RunKey, RunName, Existing) or
       ((CompareText(Existing, Command) <> 0) and (CompareText(Existing, Previous) <> 0)) then begin
      SuppressibleMsgBox('The startup entry is managed separately. Review Main > Start at sign-in in Pulse.', mbInformation, MB_OK, IDOK);
      exit;
    end;
  end;
  if WizardIsTaskSelected('startup') or WizardIsTaskSelected('startupoff') then begin
    NewValue := Command;
    OK := RegWriteStringValue(HKCU, RunKey, RunName, NewValue);
  end else begin
    NewValue := 'Off';
    OK := (Existing = '') or RegDeleteValue(HKCU, RunKey, RunName);
  end;
  if OK then OK := RegWriteStringValue(HKCU, PrefKey, PrefName, NewValue);
  if not OK then SuppressibleMsgBox('Could not save your startup preference. Check Main > Start at sign-in.', mbError, MB_OK, IDOK);
end;

function InitializeUninstall: Boolean;
begin
  Result := FindWindowByClassName('Pulse.ProcessManager.Main.1') = 0;
  if not Result then SuppressibleMsgBox('Exit Pulse from the system tray before uninstalling.', mbError, MB_OK, IDOK);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
var
  Value: String;
begin
  if CurUninstallStep <> usPostUninstall then exit;
  if RegQueryStringValue(HKCU, RunKey, RunName, Value) and (CompareText(Value, Command) = 0) then
    RegDeleteValue(HKCU, RunKey, RunName);
end;

