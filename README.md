# ReBarLab

**Resizable BAR en una tarjeta de video antigua, sin flashear la BIOS.**
Una aplicación UEFI escrita desde cero que corre desde un pendrive, antes de Windows, y agranda la ventana de memoria (BAR0) de la tarjeta.

> English summary at the [bottom](#english-summary).

| Dato | Detalle |
|---|---|
| **Probado en** | Placa Intel H61 OEM (BIOS AMI Aptio IV 4.6.5), Core i7-3770, Radeon RX 570 de 4 GB (Windows y GPU-Z la nombran «RX 580X»; ID `1002:67DF`), Windows 11 |
| **Resultado** | BAR0 de 256 MB a **1 GB** y a **2 GB**. Windows y el driver de AMD cargan. GPU-Z muestra «Resizable BAR: Enabled». |
| **Rendimiento** | Hay [mediciones en 4 juegos](#pruebas-en-juegos-25122026), pero **no comparan con y sin ReBAR**: todavía no hay una mejora demostrada. |
| **Permanencia** | Solo con el pendrive puesto. Sin él, el PC arranca como siempre. No toca la BIOS, la NVRAM ni los discos. |
| **Versión** | 1.3 · diciembre de 2026 |

## Experimental: 4 GB (versión 1.4)

En [`experimental-4gb/`](experimental-4gb) hay una versión que llega a **4 GB** de BAR0. En el equipo de prueba Windows cargó la tarjeta, pero GPU-Z **dejó sin marcar DirectCompute, DirectML y OpenGL**, cosa que no pasó sin ReBarLab ni con 2 GB. No se ha medido mejora de FPS. Las capturas, los riesgos y el caso de las tarjetas de 8 GB están en [su documentación](experimental-4gb/README.md). Para uso normal, sigue con `release/`.

## Perfil de overclock (RX 570)

En [`perfil-oc/`](perfil-oc) está el perfil de Adrenalin de 1400 / 2000 MHz: pasó 6 pasadas de Unigine Tropics con cerca de +6 % de FPS. En el equipo de prueba se reporta estable y sin fallas. Lee ahí los riesgos antes de usarlo.

## Soporte oficial

**ReBarLab tiene soporte oficial de su autor.** Si tienes dudas o algo falla, abre un *issue* en [este repositorio](https://github.com/eduhd2412/ReBarLab/issues) con tu `rebar.log` (sin datos personales), la placa, la tarjeta y la versión del driver.

Es el soporte del proyecto ReBarLab, no de AMD ni del fabricante de tu placa o tarjeta.

## Lee esto primero

- Se probó en **un solo PC**. En otra placa puede no funcionar o necesitar cambios.
- Lo hizo un aficionado con ayuda de Claude, una IA de Anthropic. No es un producto comercial ni un proyecto de AMD. Se publica **sin garantía**: úsalo bajo tu responsabilidad.
- Cambia la configuración PCI de la tarjeta antes de que arranque Windows. Verifica cada escritura y se deshace solo si algo no cuadra. Aun así, puede dejarte sin imagen hasta que reinicies sin el pendrive.
- La mejora de rendimiento medida es pequeña. Si buscas FPS, probablemente no compense el paso extra de arrancar desde el pendrive.
- No ejecutes un `.efi` de nadie sin leer su código. Aquí está completo en [`src/rebarlab.c`](src/rebarlab.c).
- **No sirve para saltarse requisitos de anti-trampas** (TPM, Secure Boot). Al contrario: la aplicación no está firmada, así que necesita Secure Boot desactivado.

## ¿Lo reconoce AMD Software (Adrenalin)?

En el equipo de prueba, **sí**: con BAR0 de 2 GB, *Rendimiento → Ajuste* muestra «Resizable BAR: Activado» (27/12/2026). El driver de ese equipo (R.ID modificado) **ya tiene en el registro** los tres valores que activan el ReBAR en Polaris (`KMD_RebarControlMode`, `KMD_RebarControlSupport`, `KMD_EnableReBarForLegacyASIC`), así que con el driver oficial sin ellos puede no aparecer.

![Adrenalin y GPU-Z con BAR de 2 GB](adrenalin/adrenalin_rebar_activado_2gb.png)

El mismo equipo, con la versión del driver: **25.3.1** (31.0.23013.14001, R.ID modificado). Con 2 GB, DirectCompute, DirectML y OpenGL 4.6 siguen marcados.

![Driver 25.3.1 y Adrenalin con BAR de 2 GB](adrenalin/adrenalin_y_driver_2gb.png)

AMD no ofrece esta función de forma oficial en Polaris (RX 400/500), así que con otro driver o en otro equipo puede no aparecer. Para ese caso hay un script **experimental** en [`adrenalin/`](adrenalin), con opción de deshacer, todavía sin probar en este proyecto.

Que aparezca activado no demuestra que haya más FPS.

## Driver más reciente (experimental)

En [`driver/`](driver) hay un instalador para usar Adrenalin 26.12.1 con los ajustes de Resizable BAR y energía, con riesgos y resultados.

## Requisitos

- Windows en modo **UEFI** con disco **GPT**, **CSM desactivado** y **Above 4G Decoding activado** en la BIOS (así estaba la placa de prueba, con la tarjeta ya mapeada por encima de 4 GB).
- Una tarjeta con la capacidad Resizable BAR en el hardware. La prueba de solo lectura te dice si la tiene.
- **Secure Boot desactivado** (la aplicación no está firmada).
- Un pendrive en **FAT32**. El script no formatea nada.
- PowerShell de Windows 10 u 11 y saber abrir el menú de arranque de tu placa.

## Inicio rápido

Todo lo necesario está en la carpeta [`release/`](release): `BOOTx64.efi`, el script `Preparar_USB_ReBAR.ps1`, el menú `Ejecutar_USB_ReBAR.bat` y un `LEEME.txt` con más detalle. Copia esa carpeta a tu PC (por ejemplo al Escritorio) y abre PowerShell dentro de ella.

**1. Prueba de solo lectura** (no cambia nada en la tarjeta), con el pendrive FAT32 conectado:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Preparar_USB_ReBAR.ps1 -Accion Preparar -Modo Probe -Tamano 1GB
```

Cambia `1GB` por `2GB` para probar el tamaño mayor.

**2. Arranca desde el pendrive.** Reinicia con el pendrive puesto, abre el menú de arranque de tu placa y elige la entrada **UEFI** del pendrive. Verás texto de ReBarLab unos segundos y luego arranca Windows.

**3. Lee el log**, ya en Windows:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Preparar_USB_ReBAR.ps1 -Accion Log
```

Busca líneas como estas (los números cambian según la placa; los logs completos están en [`docs/`](docs)):

```
Capacidad Resizable BAR encontrada en 0x200
ReBAR entrada 0: BAR0 tamanio actual 256 MB (codigo 8) | soportados: 256 MB 512 MB 1 GB 2 GB 4 GB
Ventana estimada: 0x41F000000 - 0x81EF05FFF (del fin de la RAM al ultimo rango asignado; ...)
Hueco libre encontrado: 0x7BFE00000 - 0x7FFFFFFFF
RESULTADO: en su sitio NO es viable, pero SI hay plan reubicando BAR0 a 0x7C0000000 (1 GB). ...
```

Si el resultado dice «NO CONCLUYENTE», «NO EXPONE LA CAPACIDAD Resizable BAR» o «SIN CAMBIOS», la aplicación no tocó nada: no sigas al paso 4.

**4. Aplica**, solo si el log dijo «SI hay plan reubicando»:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Preparar_USB_ReBAR.ps1 -Accion Preparar -Modo Aplicar -Tamano 1GB -Reubicar
```

Reinicia con el pendrive y arranca por su entrada UEFI. Después de aplicar usa **Reiniciar**; no suspendas ni hibernes.

**5. Comprueba.** En GPU-Z, pestaña *Advanced* → *PCIe Resizable BAR*, debe decir *Enabled* y el tamaño del BAR0. En el Administrador de dispositivos la tarjeta no debe tener icono de aviso. El log debe terminar en `RESULTADO: OK`.

**6. Deshaz.** Quita el pendrive y reinicia. Para dejar el pendrive limpio: `-Accion Quitar`.

El tamaño sensato es 1 GB; 2 GB es el máximo razonable para una tarjeta de 4 GB. La aplicación trae un tope (`maxsize`) para no pasar de ahí.

### Sin el script

Lo único que necesita la aplicación es `\EFI\BOOT\BOOTx64.efi` en el pendrive y, opcionalmente, un `rebar.cfg` en su raíz. Sin ese archivo solo hace la prueba.

```ini
mode=apply
size=10
maxsize=11
allowmove=1
chain=1
pause=6
vendor=0x1002
```

| Clave | Significado |
|---|---|
| `mode` | `probe` (por defecto, solo lectura) o `apply` |
| `size` | tamaño pedido como exponente: `9` = 512 MB, `10` = 1 GB, `11` = 2 GB |
| `maxsize` | tope de seguridad (por defecto `11` = 2 GB) |
| `allowmove` | `1` permite reubicar BAR0 y su vecino a un hueco libre (por defecto `0`) |
| `chain` | `1` arranca Windows al terminar (por defecto) |
| `pause` | segundos de espera antes de arrancar (por defecto `6`) |
| `vendor` | fabricante de la tarjeta, `0x1002` = AMD (por defecto) |

Una clave por línea, sin comentarios en la misma línea.

El resultado queda en `rebar.log` en el mismo pendrive.

## Capturas del pendrive en funcionamiento

Fotogramas de videos grabados con el teléfono en el equipo de prueba (H61, RX 570) el 23 y 24/12/2026.

### Elegir el pendrive

![Elegir el pendrive](capturas-pendrive/01_menu_arranque.jpg)

Menú de arranque de la placa. Se elige la entrada `UEFI: KingstonDataTraveler`.

### Fallo (1): la aplicación dice OK

![Fallo (1): la aplicación dice OK](capturas-pendrive/02_fallo_texto.jpg)

BAR0 reubicado a 1 GB en `0x840000000`. ReBarLab informa `RESULTADO: OK`.

### Fallo (2): el arranque se queda en el logo

![Fallo (2): el arranque se queda en el logo](capturas-pendrive/03_fallo_logo.jpg)

Después de ese `OK`, el video sigue en el logo de la placa sin llegar a Windows. Esa dirección quedaba fuera de la ventana (ver la tabla de direcciones).

### Modo informe, 1 GB

![Modo informe, 1 GB](capturas-pendrive/04_informe_1gb.jpg)

No cambia nada: avisa que en su sitio no es viable, pero sí reubicando BAR0 a `0x7C0000000` (`allowmove=1`).

### Éxito con 1 GB

![Éxito con 1 GB](capturas-pendrive/05_aplicado_1gb.jpg)

Modo aplicar: BAR0 reubicado a `0x7C0000000`, `RESULTADO: OK`.

### Comprobación en GPU-Z, 1 GB

![Comprobación en GPU-Z, 1 GB](capturas-pendrive/06_gpuz_1gb.jpg)

En Windows: Resizable BAR `Enabled`, BAR0 de 1024 MB.

### Modo informe, 2 GB

![Modo informe, 2 GB](capturas-pendrive/07_informe_2gb.jpg)

No cambia nada: propone reubicar BAR0 a `0x780000000` para llegar a 2 GB.

### Sin aplicar no hay cambios

![Sin aplicar no hay cambios](capturas-pendrive/08_gpuz_sin_aplicar.jpg)

GPU-Z tras el modo informe: Resizable BAR `Disabled`, BAR0 de 256 MB.

### Éxito con 2 GB

![Éxito con 2 GB](capturas-pendrive/09_aplicado_2gb.jpg)

Modo aplicar: BAR0 reubicado a `0x780000000`, `RESULTADO: OK`.

### Comprobación en GPU-Z, 2 GB

![Comprobación en GPU-Z, 2 GB](capturas-pendrive/10_gpuz_2gb.jpg)

En Windows: Resizable BAR `Enabled`, BAR0 de 2048 MB.

## Cómo funciona

Una BIOS vieja no sabe pedirle a la tarjeta que agrande su BAR0. ReBarLab lo hace por ella, en este orden:

1. apaga la decodificación de la tarjeta;
2. amplía las ventanas de los puentes superiores;
3. escribe el tamaño nuevo en la capacidad Resizable BAR;
4. mueve BAR0, el BAR vecino y la ventana del puente PCIe que los contiene;
5. verifica los registros (y deshace todo si algo no coincide);
6. reactiva la tarjeta, corrige la dirección del framebuffer de la pantalla de arranque y entrega el control a Windows.

Nada queda guardado. Los detalles y lo que costó entender están en [`docs/NOTAS_TECNICAS.md`](docs/NOTAS_TECNICAS.md). Lo más importante, en esta placa:

- `PciIo` no entrega la configuración extendida (offset ≥ 0x100, donde está la capacidad Resizable BAR). Se lee por **MMCONFIG**, con la base tomada de la tabla ACPI MCFG y validada.
- La BIOS informa como «ventana MMIO de 64 bits» solo lo que ya asignó, no el límite real.
- **Windows solo acepta BAR dentro de la ventana que declara el ACPI** (`_CRS` del bus raíz). Aquí es `0x41F000000`–`0x81EFFFFFF`, del fin de la RAM al último BAR asignado por la BIOS. La v1.2 puso BAR0 en `0x840000000`, fuera de ella: Windows dejó la tarjeta con «Código 12», sin driver y con el monitor en el logo de arranque. La v1.3 estima esa ventana y reubica dentro.

| Dirección | Qué es |
|---|---|
| `0x41EFFFFFF` | Fin de la RAM |
| `0x41F000000` – `0x81EFFFFFF` | Ventana de 64 bits que declara el ACPI |
| `0x800000000` | BAR0 original (256 MB) y vecinos asignados por la BIOS |
| `0x840000000` | BAR0 de la v1.2 (**fuera**; Código 12) |
| `0x7C0000000` / `0x780000000` | BAR0 de la v1.3, de 1 GB / 2 GB (**dentro**) |

## Pruebas en juegos (25/12/2026)

Driver: **R.ID 25.3.1 R2.5** (modificado, no oficial), RX 570 de 4 GB, i7-3770, 1366x768. Datos del registro de MSI Afterburner.
Es la línea base para comparar después con otros drivers; **todavía no hay comparación entre drivers**. El estado de ReBAR en estas pruebas no quedó registrado.

| Prueba | Horario | FPS mediana | FPS percentil 5 | Uso GPU | Uso CPU | Temp. GPU mediana / máx. (°C) | Temp. CPU máx. (°C) | Core (MHz) | Consumo GPU (W) | VRAM (MB) |
|---|---|---|---|---|---|---|---|---|---|---|
| Metro Exodus (DX12) | 10:58–11:03 | 65 | 57 | 100 % | 51 % | 74 / 85 | 73 | 1283 | 136 | 3716 |
| Minecraft con shaders (OpenGL) | 11:07–11:07 | 87 | 64 | 99 % | 46 % | 71 / 74 | 72 | 1320 | 119 | 1938 |
| Call of Duty MW4, con generación de fotogramas | 11:15–11:16 | 111 | 67 | 100 % | 91 % | 65 / 69 | 81 | 1320 | 105 | 3907 |
| God of War (DX11) | 11:40–11:42 | 67 | 56 | 98 % | 69 % | 72 / 75 | 81 | 1320 | 119 | 3228 |
| Tramo sin capturas | 11:19–11:38 | 109 | 78 | 90 % | 79 % | 64 / 78 | 80 | 1320 | 94 | 2649 |

Los tramos incluyen menús, cargas y cinemáticas. En Call of Duty los FPS incluyen fotogramas generados (AMD FSR).

### Metro Exodus

![Metro Exodus](pruebas/capturas/MetroExodus_110050.jpg)

### Call of Duty: Modern Warfare 4

![Call of Duty: Modern Warfare 4](pruebas/capturas/CoD_111537.jpg)

### God of War

![God of War](pruebas/capturas/GoW_114123.jpg)

### Minecraft con shaders

![Minecraft con shaders](pruebas/capturas/Minecraft_110713.jpg)

Más capturas y el registro completo: [pruebas/](pruebas/README.md). Perfil, scripts y drivers: [perfil/](perfil/README.md).

## Si algo falla

- **Tras aplicar, no hay imagen o el monitor se queda en el logo de arranque.** Apaga con el botón de encendido, quita el pendrive y arranca normal: todo vuelve a como estaba. Guarda el `rebar.log` del pendrive antes de volver a intentarlo.
- **El Administrador de dispositivos muestra «Código 12» en la tarjeta.** Windows no aceptó la dirección elegida; suele estar fuera de la ventana del ACPI. Los scripts de [`diagnostics/`](diagnostics) (solo lectura) exportan los datos para averiguarlo; `Diagnostico_LogConf.ps1` lee justo esa ventana.
- **La pantalla de ReBarLab se queda unos segundos.** Es normal.
- **«NO CONCLUYENTE».** El firmware no deja leer la configuración extendida ni por `PciIo` ni por MMCONFIG; la aplicación no escribe nada.

Si lo pruebas en otro equipo, abre un *issue* con tu `rebar.log` (sin datos personales) y la marca de tu placa y tu tarjeta. Es la forma de saber en qué otras placas funciona.

## Compilar desde el código fuente

Es C sin librerías, para UEFI x64 (PE32+, subsistema 10). Con LLVM:

```sh
clang -target x86_64-unknown-windows -ffreestanding -fno-stack-protector -fshort-wchar -fno-builtin -O2 -Wall -Wextra -c src/rebarlab.c -o rebarlab.obj
lld-link -subsystem:efi_application -entry:efi_main -nodefaultlib -out:BOOTx64.efi rebarlab.obj
```

Se compiló y probó en Linux. En Windows con LLVM debería dar lo mismo, pero no se probó. El binario cambia de hash en cada compilación por una marca de tiempo del PE, así que el tuyo no coincidirá con el de `release/`; el script de preparación te avisa y te pide confirmación si el hash es distinto. Con tu propia compilación, confirma o copia el archivo y el `rebar.cfg` a mano (ver «Sin el script»).

SHA-256 del `release/BOOTx64.efi` (v1.3): `f7ae295fe72a6d65261c28258c47a2464b64d28f9e74f3f8528ea8d7dac38fb8` (también en [`release/SHA256SUMS.txt`](release/SHA256SUMS.txt)).

## Pruebas

[`tests/harness.c`](tests/harness.c) simula un firmware UEFI (PCI, Resizable BAR, sistema de archivos) con la topología real de la placa de prueba y compila el **mismo** `rebarlab.c`. Hoy son 111 comprobaciones, con detectores de errores de memoria y las dos formas de numerar BAR que se vieron en el hardware:

```sh
sh tests/run_tests.sh
```

Necesita Linux, `gcc` y `clang`.

## Estructura

```
adrenalin/      Script experimental para Smart Access Memory en el driver
release/        Lo que se usa: BOOTx64.efi, script, menú .bat y LEEME
src/            Código fuente de la aplicación UEFI (rebarlab.c)
tests/          Simulador de firmware y script de pruebas
diagnostics/    Scripts de solo lectura para entender qué ve Windows
docs/           Notas técnicas y logs reales de ejemplo
```

## English summary

ReBarLab is a self-written UEFI application, run from a FAT32 USB stick, that enables Resizable BAR (BAR0 256 MB → 1 or 2 GB) on an old AMD Polaris card (Radeon RX 570 4 GB, reported as RX 580X, `1002:67DF`) in an Intel H61 board with an AMI Aptio IV BIOS, without flashing the BIOS. It reads extended PCIe config through MMCONFIG (`PciIo` returns nothing above 0x100 on this firmware), relocates BAR0, its neighbour BAR and the root port's prefetchable window, verifies, then boots Windows. Nothing is persistent: remove the USB stick and the PC boots as before.

Key finding: Windows only accepts a BAR inside the 64-bit window declared by the ACPI `_CRS` of the root bus (here `0x41F000000`–`0x81EFFFFFF`, from the end of RAM to the last BIOS-assigned BAR). Placing BAR0 outside it gave Device Manager Code 12, no AMD driver and a monitor stuck on the boot logo (v1.2). Version 1.3 estimates that window and relocates inside it.

Tested on one machine only. No performance gain has been demonstrated yet: the game measurements do not compare ReBAR on and off. Written by a hobbyist with help from Claude (an AI by Anthropic). Official project support is provided by the author through GitHub issues (this is not AMD support). No warranty. The app is unsigned, so Secure Boot must be off. Quick start: copy `release/`, run `Preparar_USB_ReBAR.ps1 -Accion Preparar -Modo Probe`, boot the USB via the UEFI boot menu, read the log with `-Accion Log`, and only apply if it says a relocation plan exists.

## Licencia y créditos

[MIT](LICENSE). Hecho por un aficionado, con ayuda de Claude (Anthropic), probado en una sola máquina y sin garantía de ningún tipo.
