@echo off
net session >nul 2>&1 || (powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs" & exit /b)
cd /d "%~dp0"
echo 1. Ver estado   2. Activar   3. Deshacer
choice /c 123 /n /m "Opcion: "
if errorlevel 3 (set A=Deshacer) else if errorlevel 2 (set A=Activar) else (set A=Ver)
powershell -NoProfile -ExecutionPolicy Bypass -File ".\SAM_Adrenalin.ps1" -Accion %A%
pause
