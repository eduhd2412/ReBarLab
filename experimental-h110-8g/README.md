# Prueba de BAR0 de 8 GiB en una RX 580 con H110-PLUS

Este directorio conserva un experimento aislado basado en ReBarLab 1.3. La versión normal sigue intacta. **Un arranque confirmado en un solo equipo.** No se ha medido el rendimiento ni se han comprobado juegos, suspensión, DirectCompute, DirectML u OpenGL. El ID PCI por sí solo no identifica la cantidad de VRAM.

## Resultado observado

ASUS H110-PLUS, BIOS 4210, Above 4G activo, CSM desactivado, arranque UEFI. Radeon RX 580 de 8 GiB (1002:67DF), controlador 31.0.21927.6001. El firmware dejó BAR0 en 0xE0000000 incluso con Above 4G. La versión 1.3 descarta esa asignación. Una prueba previa de 512 MiB en el mismo equipo permitió comprobar que Windows redistribuía las reservas de los puertos vacíos.

| Recurso | Antes (UEFI) | Después (UEFI y recursos traducidos de Windows) |
| --- | --- | --- |
| BAR0 | 256 MiB en 0xE0000000 | 8192 MiB en 0x2000000000–0x21FFFFFFFF |
| BAR2 (registro 0x18) | 2 MiB en 0xF0000000 | 2 MiB en 0x2200000000–0x22001FFFFF |
| Ventana prefetchable 00:01.0 | 0xE0000000–0xF01FFFFF | 0x2000000000–0x22001FFFFF |

La lectura de control ReBAR devolvió el código 13. Windows mostró la RX 580 con estado OK y ConfigManagerErrorCode 0. Extractos de dos arranques independientes:

```text
H110-P8 PROBE READY 8192
No PCI writes. Windows compatibility untested.
```

```text
    BAR0 en 0x2000000000 (esperado 0x2000000000), ReBAR codigo 13
H110 APPLIED 8 GiB. Verify in Windows.
```

## Alcance y riesgos

La ventana del host vista en Windows era 0x2000000000–0x2FFFFFFFFF. RootBridgeIo solo mostraba la zona ocupada al final. El programa usa una dirección fija obtenida de ese equipo. No interpreta dinámicamente las tablas de recursos de Windows. Comprueba el mapa UEFI, los puentes, la GPU, el framebuffer GOP y la capacidad anunciada. El límite superior del puente pasa de 0 a 0x22. Si el cargador devuelve el control, intenta restaurar los registros.

El perfil no comprueba el modelo de placa por SMBIOS ni la VRAM física. Otra máquina podría superar los filtros con un mapa incompatible. Hay riesgo de pantalla negra, bloqueo o fallo del controlador. No distribuir este EFI como versión general. En caso de fallo, apagar, retirar el USB y arrancar en frío desde Windows Boot Manager.

El modo predeterminado solo registra la prueba en el USB. Ignora rebar.cfg. Para escribir exige la marca de una prueba P8 previa en rebar.log y una solicitud H1108.ON que se consume antes del intento. El repositorio no incluye la solicitud ni binarios.

## Reproducción sin tocar el hardware

Con Windows x64, Python de 64 bits y Zig 0.14.1, ejecutar desde este directorio:

```powershell
python verify.py C:\ruta\a\zig.exe
```

Se compilan el EFI y el simulador en un directorio temporal. Solo se ejecuta el simulador. Se comprueban 28 casos y el SHA-256 del EFI usado en la prueba física:

```text
34da2d1278f2219f6fcc228ac8c2e07a7455aef6f5df16fd774af1b58b9d21bb
```

Los casos cubren la numeración de BAR de AMI, el acceso MMCONFIG, colisiones en la mitad alta y al final de BAR2, puertos ocupados, solicitudes antiguas y restauración simulada. La simulación no comprueba la reasignación de recursos por el sistema operativo.
