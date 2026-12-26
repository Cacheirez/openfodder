@echo off
"%ProgramFiles%\PowerShell\7\pwsh.exe" -NoProfile -File "%~dp0tools\modernization\windows\Probar-Camara-Original.ps1" -Escena -Ventana %*
if errorlevel 1 pause
