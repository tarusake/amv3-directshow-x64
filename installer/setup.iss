#define AppName "AMV3 DirectShow x64 Decoder"
#define AppVersion "0.1.0"
#define AppPublisher "AMV3 x64 Bridge project"

[Setup]
AppId={{33FB9BE1-BA92-4A3E-9C46-53B08DD33E3F}
AppName={#AppName}
AppVersion={#AppVersion}
AppPublisher={#AppPublisher}
AppPublisherURL=https://github.com/tarusake/amv3-x64-bridge
AppSupportURL=https://github.com/tarusake/amv3-x64-bridge/issues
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
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
VersionInfoVersion=0.1.0.0
VersionInfoDescription={#AppName} Setup
UninstallDisplayName={#AppName}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "japanese"; MessagesFile: "compiler:Languages\Japanese.isl"

[Files]
Source: "..\directshow\Amv3Decoder.ax"; DestDir: "{app}"; Flags: ignoreversion regserver 64bit
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion

[CustomMessages]
english.MissingCodec=Install the official AMV3 x64 video decoder (version 3.00i) before installing this DirectShow filter.%n%nDownload: http://www.amarectv.com/download/amv3dec64ver300i.zip
japanese.MissingCodec=AMV3 ビデオデコーダー公式64bit版（3.00i）を先にインストールしてください。%n%nダウンロード: http://www.amarectv.com/download/amv3dec64ver300i.zip

[Code]
function OfficialCodecAvailable: Boolean;
var
  Driver: String;
  FileInfo: TFindRec;
begin
  Result := False;
  if not RegQueryStringValue(HKLM64,
    'SOFTWARE\Microsoft\Windows NT\CurrentVersion\Drivers32',
    'vidc.amv3', Driver) then
    Exit;
  if not FindFirst(Driver, FileInfo) then
    Exit;
  try
    Result := CompareText(FileInfo.Name, 'Amv3Dec64.dll') = 0;
  finally
    FindClose(FileInfo);
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not OfficialCodecAvailable then
    Result := CustomMessage('MissingCodec');
end;
