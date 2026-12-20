@echo off
cd /d "%~dp0"
setlocal
call "%~dp0..\vs-env.cmd" amd64 >nul
if errorlevel 1 exit /b 1
if not defined BASE set "BASE=..\ds-samples\Samples\Win7Samples\multimedia\directshow\baseclasses"
cl /nologo /c /EHsc /O2 /MT /DUNICODE /D_UNICODE /D_WIN32_WINNT=0x0601 /I"%BASE%" "%BASE%\*.cpp"
if errorlevel 1 exit /b 1
lib /nologo /OUT:baseclasses.lib amextra.obj amfilter.obj amvideo.obj arithutil.obj combase.obj cprop.obj ctlutil.obj ddmm.obj dllentry.obj dllsetup.obj mtype.obj outputq.obj perflog.obj pstream.obj pullpin.obj refclock.obj renbase.obj schedule.obj seekpt.obj source.obj strmctl.obj sysclock.obj transfrm.obj transip.obj videoctl.obj vtrans.obj winctrl.obj winutil.obj wxdebug.obj wxlist.obj wxutil.obj
if errorlevel 1 exit /b 1
cl /nologo /EHsc /O2 /MT /DUNICODE /D_UNICODE /I"%BASE%" /LD decoder.cpp /link /DEF:decoder.def /OUT:Amv3Decoder.ax baseclasses.lib strmiids.lib vfw32.lib winmm.lib ole32.lib oleaut32.lib uuid.lib gdi32.lib user32.lib advapi32.lib
