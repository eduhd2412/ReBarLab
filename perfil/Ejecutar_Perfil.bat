@echo off
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
cd /d "%~dp0"
:menu
echo.
echo  1. Ver estado
echo  2. Aplicar perfil
echo  3. Fijar perfil (se reaplica al iniciar)
echo  4. Deshacer todo
echo  5. Salir
set "op="
set /p op=Opcion: 
set "a="
if "%op%"=="1" set "a=Estado"
if "%op%"=="2" set "a=Aplicar"
if "%op%"=="3" set "a=Fijar"
if "%op%"=="4" set "a=Deshacer"
if "%op%"=="5" exit /b
if defined a powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0PerfilRX570.ps1" -Accion %a%
goto menu
