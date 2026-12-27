#define AppName "LightBurn Addons"
#define RuntimeDir "..\..\addons\taper-warp-tools\build"

[Setup]
AppId=LightBurnAddons
AppName={#AppName}
AppVersion={#RuntimeVersion}
AppPublisher=LightBurn Addons contributors
AppPublisherURL=https://github.com/satoshi-lua/lightburn-addons
AppSupportURL=https://github.com/satoshi-lua/lightburn-addons
DefaultDirName={localappdata}\Programs\LightBurn Addons
PrivilegesRequired=lowest
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
UninstallDisplayIcon={app}\TaperWarpTools.exe
DisableDirPage=yes
DisableProgramGroupPage=yes
CloseApplications=no
RestartApplications=no
OutputDir=..\..\dist
OutputBaseFilename=LightBurnAddonsSetup
WizardStyle=modern
SetupIconFile=..\assets\lightburn-addons.ico
WizardSmallImageFile=..\assets\lightburn-addons.png
Compression=lzma2
SolidCompression=yes

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[CustomMessages]
en.LightBurnTitle=LightBurn location
en.LightBurnDescription=Choose the LightBurn installation to open with Addons.
en.LightBurnInstructions=Use the detected path or browse for LightBurn.exe. You can leave the path blank to choose it when you first open Addons.
en.IniTitle=Import existing preferences
en.IniDescription=Optional. Bring profiles and preferences from your portable copy.
en.IniInstructions=Select taper-tools.ini from beside your old launcher, or leave this field blank.
en.InvalidLightBurn=Choose an existing file named LightBurn.exe.
en.InvalidIni=Choose an existing file named taper-tools.ini.
en.DesktopShortcut=Create a desktop shortcut
es.LightBurnTitle=Ubicación de LightBurn
es.LightBurnDescription=Elige la instalación de LightBurn que quieres abrir con los addons.
es.LightBurnInstructions=Usa la ruta detectada o busca LightBurn.exe. Puedes dejar la ruta vacía y elegirla al abrir Addons por primera vez.
es.IniTitle=Importar preferencias existentes
es.IniDescription=Opcional. Trae los perfiles y las preferencias de tu copia portátil.
es.IniInstructions=Selecciona taper-tools.ini junto a tu lanzador anterior o deja el campo vacío.
es.InvalidLightBurn=Elige un archivo existente llamado LightBurn.exe.
es.InvalidIni=Elige un archivo existente llamado taper-tools.ini.
es.DesktopShortcut=Crear un acceso directo en el escritorio

[Tasks]
Name: "desktopicon"; Description: "{cm:DesktopShortcut}"; Flags: unchecked

[Files]
Source: "..\..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion
Source: "{#RuntimeDir}\TaperWarpTools.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#RuntimeDir}\{#BridgeFile}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#RuntimeDir}\viewer\vessel-viewer.html"; DestDir: "{app}\viewer"; Flags: ignoreversion
Source: "{#RuntimeDir}\viewer\vessel-viewer.js"; DestDir: "{app}\viewer"; Flags: ignoreversion
Source: "{#RuntimeDir}\viewer\vessel-studio.js"; DestDir: "{app}\viewer"; Flags: ignoreversion
Source: "{#RuntimeDir}\viewer\vessel-studio-radiance.js"; DestDir: "{app}\viewer"; Flags: ignoreversion
Source: "{code:SelectedIni}"; DestDir: "{app}"; DestName: "taper-tools.ini"; \
    Flags: external skipifsourcedoesntexist onlyifdoesntexist uninsneveruninstall; Check: ImportIni

[Icons]
Name: "{userprograms}\LightBurn + Addons"; Filename: "{app}\TaperWarpTools.exe"; \
    WorkingDir: "{app}"; Parameters: "{code:LightBurnArguments}"
Name: "{userdesktop}\LightBurn + Addons"; Filename: "{app}\TaperWarpTools.exe"; \
    WorkingDir: "{app}"; Parameters: "{code:LightBurnArguments}"; Tasks: desktopicon

[Code]
var
  LightBurnPage, IniPage: TInputFileWizardPage;

function ValidFile(Path, ExpectedName: String): Boolean;
begin
  Result := (CompareText(ExtractFileName(Path), ExpectedName) = 0) and FileExists(Path);
end;

function DetectLightBurn: String;
begin
  Result := GetPreviousData('LightBurnExe', '');
  if ValidFile(Result, 'LightBurn.exe') then exit;

  Result := ExpandConstant('{commonpf64}\LightBurn\LightBurn.exe');
  if not FileExists(Result) then Result := '';
end;

procedure InitializeWizard;
begin
  LightBurnPage := CreateInputFilePage(wpSelectDir, CustomMessage('LightBurnTitle'),
    CustomMessage('LightBurnDescription'), CustomMessage('LightBurnInstructions'));
  LightBurnPage.Add('LightBurn.exe', 'LightBurn.exe|LightBurn.exe', '.exe');
  LightBurnPage.Values[0] := ExpandConstant('{param:LIGHTBURN|}');
  if LightBurnPage.Values[0] = '' then LightBurnPage.Values[0] := DetectLightBurn;

  IniPage := CreateInputFilePage(LightBurnPage.ID, CustomMessage('IniTitle'),
    CustomMessage('IniDescription'), CustomMessage('IniInstructions'));
  IniPage.Add('taper-tools.ini', 'taper-tools.ini|taper-tools.ini', '.ini');
  IniPage.Values[0] := ExpandConstant('{param:IMPORTINI|}');
end;

function HasInstalledIni: Boolean;
begin
  Result := FileExists(ExpandConstant('{app}\taper-tools.ini'));
end;

function ShouldSkipPage(PageID: Integer): Boolean;
begin
  Result := (PageID = IniPage.ID) and HasInstalledIni;
end;

function ValidatePage(PageID: Integer): String;
begin
  Result := '';
  if (PageID = LightBurnPage.ID) and (LightBurnPage.Values[0] <> '') and
    not ValidFile(LightBurnPage.Values[0], 'LightBurn.exe') then
    Result := CustomMessage('InvalidLightBurn');
  if (PageID = IniPage.ID) and not HasInstalledIni and (IniPage.Values[0] <> '') and
    not ValidFile(IniPage.Values[0], 'taper-tools.ini') then
    Result := CustomMessage('InvalidIni');
end;

function NextButtonClick(CurPageID: Integer): Boolean;
var
  ErrorText: String;
begin
  ErrorText := ValidatePage(CurPageID);
  Result := ErrorText = '';
  if not Result then SuppressibleMsgBox(ErrorText, mbError, MB_OK, IDOK);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := ValidatePage(LightBurnPage.ID);
  if Result = '' then Result := ValidatePage(IniPage.ID);
end;

function SelectedIni(Param: String): String;
begin
  Result := '';
  if IniPage.Values[0] <> '' then Result := ExpandFileName(IniPage.Values[0]);
end;

function ImportIni: Boolean;
begin
  Result := not HasInstalledIni and ValidFile(SelectedIni(''), 'taper-tools.ini');
end;

function LightBurnArguments(Param: String): String;
begin
  Result := '';
  if LightBurnPage.Values[0] <> '' then
    Result := AddQuotes(ExpandFileName(LightBurnPage.Values[0]));
end;

procedure RegisterPreviousData(PreviousDataKey: Integer);
begin
  SetPreviousData(PreviousDataKey, 'LightBurnExe', LightBurnPage.Values[0]);
end;
