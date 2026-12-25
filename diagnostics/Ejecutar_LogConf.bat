@echo off
setlocal
cd /d "%~dp0"
echo ==================================================
echo   ReBar - Volcado de configuracion de recursos (solo lectura)
echo ==================================================
echo.
echo Esto NO cambia nada y NO necesita el USB. Pedira permisos de
echo administrador (acepta el aviso). El archivo de texto queda en el Escritorio.
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Diagnostico_LogConf.ps1"
echo.
pause
