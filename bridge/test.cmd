@echo off
cd /d "%~dp0"
setlocal
call "%~dp0..\vs-env.cmd" amd64_x86 >nul
if errorlevel 1 exit /b 1
cl /nologo /EHsc /MT /DGENERATE test.cpp /Fe:Generate.exe /link vfw32.lib
if errorlevel 1 exit /b 1
Generate.exe
if errorlevel 1 exit /b 1
call "%~dp0..\vs-env.cmd" amd64 >nul
if errorlevel 1 exit /b 1
cl /nologo /EHsc /MT /DDIRECT test.cpp /Fe:TestDirect.exe /link vfw32.lib
if errorlevel 1 exit /b 1
cl /nologo /EHsc /MT test.cpp /Fe:Test64.exe /link vfw32.lib
if errorlevel 1 exit /b 1
TestDirect.exe
