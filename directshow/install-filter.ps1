param([string]$Source=$PSScriptRoot)
$ErrorActionPreference='Stop'
if(-not [Environment]::Is64BitProcess){throw '64-bit PowerShell is required.'}
$destination=Join-Path $env:ProgramFiles 'AMV3 Bridge'
New-Item -ItemType Directory -Force $destination | Out-Null
$target=Join-Path $destination 'Amv3Decoder.ax'
Copy-Item -LiteralPath (Join-Path $Source 'Amv3Decoder.ax') -Destination $target -Force
$process=Start-Process (Join-Path $env:SystemRoot 'System32\regsvr32.exe') -ArgumentList @('/s', ('"'+$target+'"')) -Wait -PassThru -WindowStyle Hidden
if($process.ExitCode -ne 0){throw "DirectShow registration failed: $($process.ExitCode)"}
