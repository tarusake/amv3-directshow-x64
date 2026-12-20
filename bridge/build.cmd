@echo off
cd /d "%~dp0"
setlocal
call "%~dp0..\vs-env.cmd" amd64_x86 >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /MT /DWORKER bridge.cpp /Fe:Amv3Worker.exe /link vfw32.lib
if errorlevel 1 exit /b 1
call "%~dp0..\vs-env.cmd" amd64 >nul
if errorlevel 1 exit /b 1
cl /nologo /std:c++17 /EHsc /O2 /MT /LD bridge.cpp /link /OUT:Amv3Bridge.dll
