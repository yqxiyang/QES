@echo off
setlocal
set "ROOT=%~dp0"
if "%ROOT:~-1%"=="\" set "ROOT=%ROOT:~0,-1%"

if "%VCVARS64%"=="" (
    if exist "%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" (
        for /f "usebackq tokens=*" %%i in (`"%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do (
            if exist "%%i\VC\Auxiliary\Build\vcvars64.bat" set "VCVARS64=%%i\VC\Auxiliary\Build\vcvars64.bat"
        )
    )
)
if "%VCVARS64%"=="" (
    echo [Launcher] vcvars64.bat not found. Set VCVARS64 to its full path and retry.
    exit /b 1
)
call "%VCVARS64%" || exit /b 1

if not exist "%ROOT%\bin" mkdir "%ROOT%\bin"
cl /nologo /utf-8 /Fe:"%ROOT%\bin\Launcher.exe" /Fo:"%ROOT%\bin\Launcher.obj" /MD "%ROOT%\src\Apps\Launcher\main.c" /link kernel32.lib user32.lib
exit /b %ERRORLEVEL%
