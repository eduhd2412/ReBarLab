@echo off
net session >nul 2>&1
if errorlevel 1 (
  powershell -NoProfile -Command "Start-Process -FilePath '%~f0' -Verb RunAs"
  exit /b
)
cd /d "%~dp0"
:menu
echo.
echo  1. Comprobar (no cambia nada)
echo  2. Aplicar ahora
echo  3. Aplicar y activar en cada inicio
echo  4. Quitar el arranque automatico
echo  5. Salir
set "op="
set /p op=Opcion: 
set "a="
if "%op%"=="1" set "a=Comprobar"
if "%op%"=="2" set "a=Aplicar"
if "%op%"=="3" set "a=Activar"
if "%op%"=="4" set "a=Quitar"
if "%op%"=="5" exit /b
if defined a powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0PerfilEdu.ps1" -Accion %a%
goto menu
