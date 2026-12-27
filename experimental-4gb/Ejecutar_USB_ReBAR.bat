@echo off
setlocal
cd /d "%~dp0"
set "PS=powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Preparar_USB_ReBAR.ps1""
:menu
cls
echo ==================================================
echo   ReBarLab - Resizable BAR sin flashear la BIOS
echo ==================================================
echo.
echo   1. Estado del PC y de los USB (solo lectura)
echo   2. Preparar USB - PRUEBA (solo lectura, no cambia nada)
echo   3. Preparar USB - APLICAR 1 GB (recomendado)
echo   4. APLICAR 2 GB reubicando BAR0 (maximo para 4 GB de VRAM; haz antes la 8)
echo   5. Ver y guardar el log que dejo el USB
echo   6. Dejar el USB como estaba (quitar ReBarLab)
echo   7. APLICAR 1 GB reubicando BAR0 (solo si la prueba lo indica)
echo   8. Preparar USB - PRUEBA de 2 GB (solo lectura, no cambia nada)
echo   9. EXPERIMENTAL - PRUEBA de 4 GB (solo lectura)
echo  10. EXPERIMENTAL - APLICAR 4 GB reubicando BAR0 (haz antes la 9)
echo   0. Salir
echo.
set "op="
set /p op=Elige una opcion:
if "%op%"=="1" %PS% -Accion Estado
if "%op%"=="2" %PS% -Accion Preparar -Modo Probe -Tamano 1GB
if "%op%"=="3" %PS% -Accion Preparar -Modo Aplicar -Tamano 1GB
if "%op%"=="4" %PS% -Accion Preparar -Modo Aplicar -Tamano 2GB -Reubicar
if "%op%"=="5" %PS% -Accion Log
if "%op%"=="6" %PS% -Accion Quitar
if "%op%"=="7" %PS% -Accion Preparar -Modo Aplicar -Tamano 1GB -Reubicar
if "%op%"=="8" %PS% -Accion Preparar -Modo Probe -Tamano 2GB
if "%op%"=="9" %PS% -Accion Preparar -Modo Probe -Tamano 4GB
if "%op%"=="10" %PS% -Accion Preparar -Modo Aplicar -Tamano 4GB -Reubicar
if "%op%"=="0" exit /b
echo.
pause
goto menu
