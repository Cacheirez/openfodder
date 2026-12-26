@echo off
rem SCROLL.NUEVO.1: ejecutable local independiente, sin datos del juego.
if not exist "%~dp0build\scroll-nuevo\Release\scroll_nuevo.exe" (
    echo Compila con PowerShell 7: pwsh -NoProfile -File tools/modernization/windows/Probar-Scroll-Nuevo.ps1 -Comprobar
    pause
    exit /b 1
)
pushd "%~dp0build\scroll-nuevo"
Release\scroll_nuevo.exe %* > ultimo-ensayo.log 2> ultimo-error.log
set "scroll_result=%errorlevel%"
type ultimo-ensayo.log
if not "%scroll_result%"=="0" (
    type ultimo-error.log
    pause
)
popd
exit /b %scroll_result%
