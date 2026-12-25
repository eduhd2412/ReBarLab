@echo off
setlocal
cd /d "%~dp0"
echo ==================================================
echo   ReBar - Diagnostico post-fallo (solo lectura)
echo ==================================================
echo.
echo Esto NO cambia nada. Recoge informacion de Windows y la guarda
echo en un archivo de texto en el Escritorio. Puede tardar un minuto.
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Diagnostico_Falla_ReBAR.ps1"
echo.
pause
