# Driver Adrenalin 26.12.1 con Resizable BAR (experimental)

Instala el driver Polaris **31.0.21927.6001** agregando los valores de registro que tenía el equipo de prueba con su R.ID 25.3.1. **No incluye ningún archivo de AMD:** descarga el driver y el script modifica tu copia del INF.

## Riesgos
- El paquete queda **sin firma válida**: hay que desactivar la firma obligatoria para instalarlo. Algunos anti-trampas pueden rechazarlo.
- Fuerza los niveles altos de energía y desactiva ULPS, sueño profundo y ASPM. Puede subir consumo y temperatura. La protección térmica no se toca.
- Probado en **un solo PC** (RX 570 4 GB). Puede fallar con Código 52 o pantalla básica.
- No agranda el BAR por sí solo: para eso sigue haciendo falta el pendrive de ReBarLab.

## Uso
1. Descarga el [driver oficial de la RX 570](https://www.amd.com/en/support/downloads/drivers.html/graphics/radeon-600-500-400/radeon-rx-500-series/radeon-rx-570.html) y localiza su carpeta `WT6A_INF`. Trabaja con una copia.
2. Abre `Instalar_Driver.bat`.
3. `1` punto de restauración, `2` respaldo del driver actual, `3` reinicio (elige la tecla 7), `4` instalar, `5` verificar.
4. `6` vuelve al driver respaldado. `8` quita el modo de prueba si activaste la `7`.

## Resultados en el equipo de prueba
Unigine Tropics 1.3, D3D11, 1366x768, 8xAA, anisotrópico 8x, tres pasadas por driver (27/12/2026).

| | R.ID 25.3.1 | 26.12.1 con los valores |
|---|---|---|
| FPS por pasada | 204,7 · 202,3 · 207,6 | 207,5 · 205,9 · 206,7 |
| FPS media | 204,9 | 206,7 |

**Empate:** la diferencia (0,9 %) es menor que la variación entre pasadas (2,6 %). No demuestra que haya más rendimiento, ni compara ReBAR con y sin.

![GPU-Z y Adrenalin](capturas/gpuz_adrenalin.png)
![Verificación de los valores](capturas/verificacion.png)
![Tropics con R.ID 25.3.1](capturas/tropics_25.3.1.png)
![Tropics con 26.12.1](capturas/tropics_26.12.1.png)

La verificación confirma que los valores están en el registro; no distingue si los escribió el INF o quedaban del driver anterior. El script genera el mismo INF, byte a byte, que el preparado para esta prueba; la modificación hecha por el propio script no se ha instalado aún en Windows.
