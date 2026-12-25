@echo off
cd /d "%~dp0"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Launch-OS-Studio.ps1"
if errorlevel 1 pause
