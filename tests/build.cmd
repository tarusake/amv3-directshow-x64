@echo off
setlocal
cd /d "%~dp0"
call "%~dp0..\vs-env.cmd" amd64 >nul
if errorlevel 1 exit /b 1
cl /nologo /EHsc /MT graph-test.cpp /Fe:GraphTest.exe /link strmiids.lib ole32.lib
