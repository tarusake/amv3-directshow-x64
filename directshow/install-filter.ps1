param([string]$Source=$PSScriptRoot)
$ErrorActionPreference='Stop'
if(-not [Environment]::Is64BitProcess){throw '64-bit PowerShell is required.'}
$driver=(Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Drivers32' -Name 'vidc.amv3' -ErrorAction SilentlyContinue).'vidc.amv3'
$file=if($driver){Get-Item -LiteralPath $driver -ErrorAction SilentlyContinue}
if(!$file -or [IO.Path]::GetFileName($file.FullName) -ine 'Amv3Dec64.dll'){
    throw 'Install the official AMV3 x64 decoder before installing this filter.'
}
$destination=Join-Path $env:ProgramFiles 'AMV3 DirectShow Decoder'
New-Item -ItemType Directory -Force $destination | Out-Null
$target=Join-Path $destination 'Amv3Decoder.ax'
Copy-Item -LiteralPath (Join-Path $Source 'Amv3Decoder.ax') -Destination $target -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '..\LICENSE') -Destination (Join-Path $destination 'LICENSE.txt') -Force
Copy-Item -LiteralPath (Join-Path $PSScriptRoot '..\THIRD_PARTY_NOTICES.txt') -Destination $destination -Force
$process=Start-Process (Join-Path $env:SystemRoot 'System32\regsvr32.exe') -ArgumentList @('/s', ('"'+$target+'"')) -Wait -PassThru -WindowStyle Hidden
if($process.ExitCode -ne 0){throw "DirectShow registration failed: $($process.ExitCode)"}
