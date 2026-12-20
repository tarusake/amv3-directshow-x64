@echo off
cd /d "%~dp0"
call "%~dp0..\vs-env.cmd" amd64 >nul
if errorlevel 1 exit /b 1
cl /nologo /EHsc /MT graph.cpp /Fe:GraphTest.exe /link vfw32.lib strmiids.lib ole32.lib
if errorlevel 1 exit /b 1
GraphTest.exe
