# Perfil RX 570 (ronda C)

Ajustes propios para aplicar sobre **Adrenalin 26.12.1** limpia. No modifica los archivos del driver.
**Todavía no se ha probado en Windows** (solo se revisó la sintaxis) ni se ha medido su efecto en el rendimiento. Úsalo bajo tu responsabilidad y crea antes un punto de restauración.

## Descargas

- **[PerfilRX570.zip](PerfilRX570.zip)**: script, menú y guía (botón de descarga de GitHub).
- Sueltos: [PerfilRX570.ps1](PerfilRX570.ps1), [Ejecutar_Perfil.bat](Ejecutar_Perfil.bat), [Guia_Perfil_RX570.txt](Guia_Perfil_RX570.txt).

## Qué cambia

- Script: ULPS y reposo profundo del reloj desactivados, caché de shaders siempre activa, plan de energía «Máximo rendimiento» y Windows Update sin drivers (de todos los dispositivos). Se deshace con la opción 4.
- A mano, en MSI Afterburner: curva de ventiladores 40 °C 40 %, 50 °C 70 %, 60 °C 75 %, 70 °C 85 %, 75 °C 92 %, 80 °C 100 %. Sin overclock.

## Driver actual (con el que se hicieron las pruebas)

**R.ID 25.3.1 para Polaris-Vega-Navi**, modificado por la comunidad; no es oficial de AMD.

- Web del proyecto: <https://rdn-id.com/>
- [Descarga de la 25.3.1 R2.5 (SourceForge)](https://sourceforge.net/projects/radeon-id-distribution/files/Release%20Polaris-Vega-Navi/WHQL-R-ID-Software-Hybrid-25.3.1-R2.5-Win10-Win11-PolarisVegaNavi-Sophronia.7z/download)

Versión confirmada: `WHQL-R-ID-Software-Hybrid-25.3.1-R2.5-Win10-Win11-PolarisVegaNavi-Sophronia`.

## Driver para la ronda B

- [Adrenalin 26.12.1 oficial, página de la RX 570](https://www.amd.com/en/support/downloads/drivers.html/graphics/radeon-600-500-400/radeon-rx-500-series/radeon-rx-570.html)

## Orden de las pruebas

A: R.ID 25.3.1 ([resultados](../pruebas/README.md)). B: 26.12.1 limpia. C: 26.12.1 con este perfil.
