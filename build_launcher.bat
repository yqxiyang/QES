@echo off
call "F:\VisualStudio\VC\Auxiliary\Build\vcvars64.bat"
cd /d "D:\Qt\QBS\src\Apps\Launcher"
cl /nologo /utf-8 /Fe:"D:\Qt\QBS\bin\win\debug\Launcher.exe" /Fo:"D:\Qt\QBS\bin\win\debug\Launcher.obj" /MDd main.c /link kernel32.lib user32.lib
