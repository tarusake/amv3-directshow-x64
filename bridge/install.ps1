param([string]$Source=$PSScriptRoot)
$ErrorActionPreference='Stop'
if(-not [Environment]::Is64BitProcess){throw 'Run this script using 64-bit PowerShell.'}
$destination=Join-Path $env:ProgramFiles 'AMV3 Bridge'
$key='HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion\Drivers32'
New-Item -ItemType Directory -Force $destination | Out-Null
$target=Join-Path $destination 'Amv3Bridge.dll'
$old=(Get-ItemProperty $key -Name 'vidc.amv3' -ErrorAction SilentlyContinue).'vidc.amv3'
if($old -and ((Resolve-Path $old -ErrorAction SilentlyContinue).Path -ne $target) -and $old -ne $target) {
    $fs=New-Object -ComObject Scripting.FileSystemObject
    if(!$fs.FileExists($target) -or $old -ne $fs.GetFile($target).ShortPath){throw "A different native AMV3 codec is registered: $old"}
}
Copy-Item -LiteralPath (Join-Path $Source 'Amv3Bridge.dll'),(Join-Path $Source 'Amv3Worker.exe') -Destination $destination -Force
$fs=New-Object -ComObject Scripting.FileSystemObject
$short=$fs.GetFile($target).ShortPath
if($short -match '\s'){throw 'VfW needs a DLL path without spaces. Enable short filenames or install to a path without spaces.'}
New-ItemProperty -Path $key -Name 'vidc.amv3' -Value $short -PropertyType String -Force | Out-Null
