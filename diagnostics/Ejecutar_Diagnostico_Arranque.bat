@echo off
setlocal
cd /d "%~dp0"
set "PS=powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Diagnostico_Arranque_ReBAR.ps1""
:menu
cls
echo ==================================================
echo   ReBar - Diagnostico del arranque (pantalla congelada)
echo ==================================================
echo.
echo   1. PREPARAR (deja tareas de un solo uso para el proximo arranque)
echo   2. LEER resultados (despues de arrancar con el USB y reiniciar)
echo   3. QUITAR el diagnostico
echo   0. Salir
echo.
set "op="
set /p op=Elige una opcion: 
if "%op%"=="1" %PS% -Accion Instalar
if "%op%"=="2" %PS% -Accion Leer
if "%op%"=="3" %PS% -Accion Quitar
if "%op%"=="0" exit /b
echo.
pause
goto menu
