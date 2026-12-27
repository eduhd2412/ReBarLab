# 4 GB de BAR0 (experimental)

**Versión 1.4-experimental. No es la recomendada:** la estable sigue en [`release/`](../release) y el máximo recomendado sigue siendo 2 GB.

## Qué es
Agrega a ReBarLab la opción de agrandar BAR0 a **4 GB**: opción `9` del menú (prueba, solo lectura) y `10` (aplicar). En la RX 570 de 4 GB de prueba, BAR0 quedó en `0x700000000` y Windows cargó la tarjeta sin error en el Administrador de dispositivos ([log](log_4GB_aplicado.txt)).

## Ventaja
- El procesador puede acceder directamente a toda la VRAM de una tarjeta de 4 GB.
- **No se ha medido ninguna mejora de FPS** con 4 GB. No des por hecho que rinde más que con 2 GB.

## Riesgos y problemas conocidos
- **Con 4 GB, GPU-Z dejó sin marcar DirectCompute, DirectML y OpenGL.** Los juegos o programas que dependan de ellos podrían fallar. No se comprobó con un programa real si fallan o si solo GPU-Z los detecta mal.
- La causa no se conoce. Una hipótesis sin comprobar: alguna parte del software guarda el tamaño en 32 bits, y 4 GB no cabe.
- Se observó en un solo arranque, en un solo PC, con Adrenalin 25.3.1 (driver modificado R.ID).
- No se ha probado la estabilidad en juegos.
- Puede quedarse sin imagen o dar Código 12. Para deshacer: apaga, quita el pendrive y enciende.
- Si 4 GB no es viable en tu placa, la aplicación puede aplicar un tamaño menor: revisa el log.

## Comparación en GPU-Z
Misma tarjeta (RX 570 de 4 GB, mostrada como RX 580X).

| BAR0 | DirectCompute | DirectML | OpenGL 4.6 |
|---|---|---|---|
| 256 MB (sin pendrive) | Sí | Sí | Sí |
| 2 GB | Sí | Sí | Sí |
| 4 GB | **No** | **No** | **No** |

### Sin usar ReBarLab (256 MB)
![General, sin ReBarLab](capturas/01_256mb_general.png)

Resizable BAR `Disabled`. DirectCompute, DirectML y OpenGL 4.6 aparecen marcados.

![BAR de 256 MB](capturas/02_256mb_bar.png)

BAR0 de 256 MB, como lo deja la BIOS.

### Con 2 GB
![General, con 2 GB](capturas/03_2gb_general.png)

Resizable BAR `Enabled`. Las tres funciones siguen marcadas.

![BAR de 2 GB](capturas/04_2gb_bar.png)

BAR0 de 2048 MB.

### Con 4 GB
![General, con 4 GB](capturas/05_4gb_general.png)

Resizable BAR `Enabled`, pero DirectCompute, DirectML y OpenGL quedan **sin marcar**.

![BAR de 4 GB](capturas/06_4gb_bar.png)

BAR0 de 4096 MB.

`GPU Hardware Support: No` y `Unsupported GPU` aparecen en los tres casos; CUDA, PhysX y Ray Tracing tampoco se marcan en ninguno.

## Tarjetas de 8 GB
**En teoría es viable, pero no se ha probado en ninguna tarjeta de 8 GB real.**

- La opción de 4 GB se puede usar si la prueba de solo lectura dice que la tarjeta admite ese tamaño y que hay plan. El BAR cubriría la mitad de la VRAM.
- No se sabe si en una tarjeta de 8 GB también se desmarcan las funciones de arriba.
- **8 GB de BAR0 no está en el menú.** En el simulador, con la topología de la placa de prueba, hay plan (`0x600000000`), pero un simulador no dice si Windows y el driver lo aceptan.

Si lo pruebas en una de 8 GB, abre un *issue* con el `rebar.log` y capturas de GPU-Z.

## Uso
Copia esta carpeta completa a tu PC y abre `Ejecutar_USB_ReBAR.bat`. Primero la `9`, arranca desde el pendrive y revisa el log; solo si dice que hay plan para 4 GB, usa la `10`. Requisitos y advertencias: los del [README principal](../README.md). El `LEEME.txt` es el de la 1.3 con una nota sobre esta versión; donde difieran, vale este archivo.

Pruebas: el simulador pasó 117 comprobaciones sin fallos con los casos de 4 GB añadidos.
