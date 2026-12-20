#define AppName "AMV3 DirectShow x64 Decoder"
#define AppVersion "0.2.2"
#define AppPublisher "AMV3 DirectShow x64 Decoder project"
#define FilterSha256 GetSHA256OfFile(SourcePath + "..\directshow\Amv3Decoder.ax")

[Setup]
AppId={{33FB9BE1-BA92-4A3E-9C46-53B08DD33E3F}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL=https://github.com/tarusake/amv3-directshow-x64
AppSupportURL=https://github.com/tarusake/amv3-directshow-x64/issues
DefaultDirName={autopf}\AMV3 DirectShow Decoder
DisableDirPage=yes
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64os
ArchitecturesInstallIn64BitMode=x64os
CloseApplications=yes
RestartApplications=no
OutputDir=..\dist
OutputBaseFilename=AMV3-DirectShow-x64-{#AppVersion}-Setup
ArchiveExtraction=full
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
VersionInfoVersion=0.2.2.0
VersionInfoDescription={#AppName} Setup
UninstallDisplayName={#AppName}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "japanese"; MessagesFile: "compiler:Languages\Japanese.isl"

[Files]
Source: "..\directshow\Amv3Decoder.ax"; DestDir: "{app}"; Flags: onlyifdoesntexist regserver 64bit; Check: FilterAlreadyCurrent
Source: "..\directshow\Amv3Decoder.ax"; DestDir: "{app}"; Flags: ignoreversion regserver 64bit; Check: not FilterAlreadyCurrent
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion
Source: "..\THIRD_PARTY_NOTICES.txt"; DestDir: "{app}"; Flags: ignoreversion

[CustomMessages]
english.DownloadTitle=Installing the official AMV3 x64 decoder
english.DownloadDescription=Downloading the original AMV3 decoder from the author's site.
english.CodecFailed=The official AMV3 x64 decoder could not be installed. Retry after checking the error below.
japanese.DownloadTitle=公式 AMV3 64bit デコーダーのインストール
japanese.DownloadDescription=作者の配布サイトから公式 AMV3 デコーダーを取得しています。
japanese.CodecFailed=公式 AMV3 64bit デコーダーをインストールできませんでした。次のエラーを確認して再試行してください。

[Code]
const
  DriversKey = 'SOFTWARE\Microsoft\Windows NT\CurrentVersion\Drivers32';
  DriverValue = 'vidc.amv3';
  CodecArchiveName = 'amv3dec64ver300i.zip';
  CodecUrl = 'http://www.amarectv.com/download/amv3dec64ver300i.zip';
  CodecArchiveSha256 = '7e19bd859777241482ad3057c9be893285fc0f8f0c17ef7eb30fbbb260242531';

var
  DownloadPage: TDownloadWizardPage;

procedure InitializeWizard;
begin
  DownloadPage := CreateDownloadPage(CustomMessage('DownloadTitle'),
    CustomMessage('DownloadDescription'), nil);
end;

{ Do not replace an identical filter that Explorer or another player may have loaded. }
function FilterAlreadyCurrent: Boolean;
var
  FilterFile: String;
begin
  FilterFile := ExpandConstant('{app}\Amv3Decoder.ax');
  Result := False;
  if not FileExists(FilterFile) then
    Exit;
  try
    Result := CompareText(GetSHA256OfFile(FilterFile), '{#FilterSha256}') = 0;
  except
    Log(GetExceptionMessage);
  end;
end;
function OfficialCodecAvailable: Boolean;
var
  Driver: String;
  FileInfo: TFindRec;
begin
  Result := False;
  if not RegQueryStringValue(HKLM64, DriversKey, DriverValue, Driver) then
    Exit;
  if not FileExists(Driver) or not FindFirst(Driver, FileInfo) then
    Exit;
  try
    Result := CompareText(FileInfo.Name, 'Amv3Dec64.dll') = 0;
  finally
    FindClose(FileInfo);
  end;
end;

procedure DownloadOfficialCodec;
begin
  if WizardSilent then
    DownloadTemporaryFile(CodecUrl, CodecArchiveName, CodecArchiveSha256, nil)
  else begin
    DownloadPage.Clear;
    DownloadPage.Add(CodecUrl, CodecArchiveName, CodecArchiveSha256);
    DownloadPage.Show;
    try
      DownloadPage.Download;
    finally
      DownloadPage.Hide;
    end;
  end;
  Log('Official AMV3 ZIP SHA-256 verified.');
end;

procedure InstallOfficialCodec;
var
  ExtractDir, SourceDir, DestDir, SourceDll, DestDll, DestReadme, PreviousDriver: String;
  HadPrevious, CopiedDll, CopiedReadme, RegistrationAttempted: Boolean;
begin
  ExtractDir := ExpandConstant('{tmp}\official-amv3');
  if not ForceDirectories(ExtractDir) then
    RaiseException('Cannot create the temporary AMV3 extraction directory.');
  ExtractArchive(ExpandConstant('{tmp}\' + CodecArchiveName), ExtractDir, '', True, nil);
  SourceDir := ExtractDir + '\amv3dec64ver300i';
  SourceDll := SourceDir + '\Amv3Dec64.dll';
  if not FileExists(SourceDll) or not FileExists(SourceDir + '\readme_jp.txt') then
    RaiseException('The verified archive does not contain the expected AMV3 files.');

  { The official archive also contains AMV2MT. Register only the AMV3 DLL. }
  DestDir := ExpandConstant('{autopf}\AMV Video Decoder x64');
  DestDll := DestDir + '\Amv3Dec64.dll';
  DestReadme := DestDir + '\readme_jp.txt';
  if not ForceDirectories(DestDir) then
    RaiseException('Cannot create the official AMV3 decoder directory.');
  HadPrevious := RegQueryStringValue(HKLM64, DriversKey, DriverValue, PreviousDriver);
  CopiedDll := False;
  CopiedReadme := False;
  RegistrationAttempted := False;
  try
    if FileExists(DestDll) then begin
      if CompareText(GetSHA256OfFile(DestDll), GetSHA256OfFile(SourceDll)) <> 0 then
        RaiseException('A different DLL already exists at ' + DestDll + '.');
    end else begin
      if not CopyFile(SourceDll, DestDll, True) then
        RaiseException('Cannot copy the official AMV3 DLL.');
      CopiedDll := True;
    end;
    if not FileExists(DestReadme) then begin
      if not CopyFile(SourceDir + '\readme_jp.txt', DestReadme, True) then
        RaiseException('Cannot copy the official AMV3 readme.');
      CopiedReadme := True;
    end;

    RegistrationAttempted := True;
    RegisterServer(True, DestDll, False);
    if not OfficialCodecAvailable then
      RaiseException('The official AMV3 x64 registration could not be verified.');
    Log('Official native AMV3 x64 decoder installed successfully.');
  except
    if RegistrationAttempted then begin
      if HadPrevious then
        RegWriteStringValue(HKLM64, DriversKey, DriverValue, PreviousDriver)
      else
        RegDeleteValue(HKLM64, DriversKey, DriverValue);
    end;
    if CopiedDll then
      DeleteFile(DestDll);
    if CopiedReadme then
      DeleteFile(DestReadme);
    RaiseException(GetExceptionMessage);
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if OfficialCodecAvailable then begin
    Log('Official AMV3 x64 decoder already registered; skipping download.');
    Exit;
  end;
  try
    DownloadOfficialCodec;
    if not OfficialCodecAvailable then
      InstallOfficialCodec;
  except
    Result := CustomMessage('CodecFailed') + #13#10 + GetExceptionMessage;
  end;
end;
