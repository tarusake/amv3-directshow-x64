@echo off
setlocal
cd /d "%~dp0"
set "ISCC="
if exist "%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe" set "ISCC=%LOCALAPPDATA%\Programs\Inno Setup 6\ISCC.exe"
if not defined ISCC if exist "%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe" set "ISCC=%ProgramFiles(x86)%\Inno Setup 6\ISCC.exe"
if not defined ISCC (
    echo Inno Setup 6.7.3 or later is required.
    exit /b 1
)
"%ISCC%" setup.iss
exit /b %ERRORLEVEL%
