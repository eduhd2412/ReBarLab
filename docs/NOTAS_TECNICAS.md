# Notas técnicas

Lo que se aprendió construyendo ReBarLab en una placa Intel H61 OEM (AMI Aptio IV 4.6.5), con un Core i7-3770 (Ivy Bridge, 36 bits de dirección física) y una Radeon con chip Polaris 10 (`1002:67DF`) con 4 GB. Todo salió de pruebas en el hardware real; los logs de ejemplo están en esta misma carpeta.

## Diseño

ReBarLab es una aplicación UEFI x64 (PE32+, subsistema 10) sin librerías, que se ejecuta desde `\EFI\BOOT\BOOTx64.efi` en un pendrive FAT32 y, al terminar, arranca `bootmgfw.efi` de Windows.

Secuencia de la acción (`mode=apply`), tal como aparece en el log:

1. `[1/6]` apagar la decodificación de la tarjeta (comando PCI), para que nada lea o escriba su memoria mientras se mueve;
2. `[2/6]` ampliar las ventanas prefetchables de los puentes superiores;
3. `[3/6]` escribir el tamaño nuevo en el control de la capacidad Resizable BAR (ID de capacidad extendida `0x15`);
4. `[4/6]` reubicar los BAR que quedan pisados (el BAR vecino de 2 MB y, si hace falta, BAR0);
5. `[5/6]` verificar todo leyendo de vuelta; si algo no coincide, deshacer;
6. `[6/6]` reactivar la tarjeta, y corregir `FrameBufferBase` de la GOP para que la consola siga dibujando en el BAR0 nuevo (`0x800000000 -> 0x780000000` en la prueba de 2 GB).

Reglas de seguridad: por defecto solo prueba (`mode=probe`); solo escribe con la decodificación apagada; comprueba conflictos con otros BAR, con ventanas de puentes y con el mapa de memoria de UEFI; no sube de `maxsize`; si el plan no es viable no toca nada y lo dice en el log.

## Hallazgos sobre el firmware (AMI Aptio IV)

- **`PciIo` no lee la configuración extendida.** Cualquier lectura desde `0x100` falla o devuelve unos. La capacidad Resizable BAR está justo ahí (en `0x200` en esta tarjeta). Solución: leer por **MMCONFIG/ECAM**, con la base (`0xF8000000`) tomada de la tabla ACPI **MCFG** y validada comparando una lectura con la de `PciIo`.
- **La numeración de BAR de `PciIo` es lógica**, no la física del encabezado PCI (el BAR de 2 MB aparece como «BAR1»). Se resuelve buscando cada BAR por su dirección base.
- **`RootBridgeIo->Configuration` devuelve solo lo ya asignado**, no el límite real del host bridge: aquí dos rangos (`0x800000000`–`0x8104FFFFF` y `0x81EF00000`–`0x81EF05FFF`) que coinciden exactamente con los bordes de BAR existentes. Se detecta (`EdgeMatch`) y se trata como lo ocupado.
- **Crecer en el sitio no cabe**: BAR0 a 1 GB pisaría el audio HDA (`00:1B.0`), el SMBus (`00:1F.3`) y las ventanas de dos tarjetas de red tras los puentes `1C.3` y `1C.5`. La salida es **reubicar** BAR0 y el BAR vecino juntos a un hueco libre.

## La ventana que de verdad importa: el ACPI

La v1.2 colocó BAR0 en `0x840000000`, por encima de lo que la BIOS había asignado. El registro se verificó y la tarjeta aceptó el tamaño, pero Windows dejó la tarjeta con **Código 12** («no hay recursos suficientes»), el driver de AMD no cargó y el monitor se quedó en el logo de arranque.

La causa, leída del Registro con `reg export` de `Enum\ACPI\PNP0A08\0\LogConf` (y decodificando `REG_RESOURCE_REQUIREMENTS_LIST`): el bus raíz declara su ventana de memoria de 64 bits como

```
0x41F000000 – 0x81EFFFFFF   (16 GB, alineación 0x100)
```

- el inicio es **el byte siguiente al final de la RAM** (la RAM termina en `0x41EFFFFFF`);
- el final es **el último rango asignado por la BIOS** (`0x81EF05FFF`) redondeado hacia arriba a 1 MB.

Windows solo acepta BAR dentro de esa ventana. `0x840000000` estaba fuera.

**Corrección en la v1.3** (`WidenAperture`): si los rangos que informa el firmware son «apretados», la ventana se estima como `[fin de RAM + 1, último rango asignado]` y **no se sube más**. Además, la búsqueda de hueco (`TryPlan`) prueba candidatos alineados al tamaño del BAR ordenados por cercanía al BAR0 actual, con los vecinos pegados justo debajo de BAR0, y exige que todo (BAR0, vecinos y ventana del puente) quede dentro de la ventana, sin conflictos y sin solaparse con las direcciones viejas. Resultado en esta placa:

| Tamaño | BAR0 | BAR2 | Ventana del puente `00:01.0` |
|---|---|---|---|
| 1 GB | `0x7C0000000` | `0x7BFE00000` | `0x7BFE00000`–`0x7FFFFFFFF` |
| 2 GB | `0x780000000` | `0x77FE00000` | `0x77FE00000`–`0x7FFFFFFFF` |

Ambos funcionaron: Windows arrancó con imagen, el driver cargó y GPU-Z mostró *Resizable BAR: Enabled* con 1024 MB y 2048 MB.

Cómo ver la ventana de tu placa (solo lectura): [`diagnostics/Diagnostico_LogConf.ps1`](../diagnostics/Diagnostico_LogConf.ps1).

## Versiones

| Versión | Qué pasó |
|---|---|
| 1.0 – 1.1 | Desarrollo inicial y pruebas de solo lectura: lectura de la configuración extendida por MMCONFIG, búsqueda de BAR por dirección base, hallazgo de que en el sitio no cabe. |
| 1.2 | Reubica BAR0 fuera de la ventana que declara el ACPI (`0x840000000`). El registro se verifica, pero Windows da Código 12. |
| 1.3 | Estima la ventana como el ACPI (fin de RAM a último rango asignado) y reubica dentro. Funciona con 1 GB y 2 GB. |

## Cosas de Windows que conviene saber

- `Enum\ACPI\PNP0A08\0\LogConf` guarda `REG_RESOURCE_LIST` y `REG_RESOURCE_REQUIREMENTS_LIST`. `RegistryKey.GetValue` de .NET no los devuelve; `reg export` sí los vuelca (como `hex(8)` y `hex(a)`) y se pueden decodificar a mano.
- GPU-Z muestra «Graphics Driver Support: Unsupported GPU» en Polaris: AMD no da soporte oficial. El Resizable BAR se ve igualmente en «Advanced → PCIe Resizable BAR», porque lo lee del hardware y no del driver.
- ReBarLab aplica el cambio antes de Windows, así que no depende del driver. Una instalación limpia de driver puede reiniciar claves `KMD_*` del Registro de AMD; no se midió cuánto influyen.

## Limitaciones conocidas

- Probado en una sola placa y una sola tarjeta. Otras BIOS pueden comportarse distinto (ventanas, numeración de BAR, lectura de configuración extendida).
- Requiere que la tarjeta ya esté por encima de 4 GB (Above 4G Decoding activado y CSM desactivado).
- La aplicación no está firmada: requiere Secure Boot desactivado.
- El efecto dura una sesión: tras suspender o hibernar, el firmware puede restaurar las ventanas originales; usa *Reiniciar*.
- No hay una mejora de rendimiento demostrada: las mediciones en juegos (ver pruebas/) no comparan con y sin ReBAR.
