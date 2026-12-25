@echo off
setlocal
cd /d "%~dp0"
echo ==================================================
echo   ReBar - Rangos de memoria y ACPI (solo lectura)
echo ==================================================
echo.
echo Esto NO cambia nada y NO necesita el USB. Guarda un archivo de texto
echo en el Escritorio. Puede tardar unos segundos.
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Diagnostico_Rangos_ACPI.ps1"
echo.
pause
