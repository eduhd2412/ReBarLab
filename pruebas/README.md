# Pruebas de fluidez (25/12/2026)

Equipo: Core i7-3770, placa H61, RX 570 de 4 GB (Windows la nombra «RX 580X»), 16 GB de RAM, Windows 11, 1366x768.
Driver durante las pruebas: R.ID 25.3.1 R2.5, modificado por la comunidad (AMD Software muestra 25.3.1, 25/2/2025).  
Fuente de los datos: registro de MSI Afterburner (`HardwareMonitoring_2026-12-25.hml`) y capturas en `capturas/`.

| Prueba | Horario | FPS mediana | FPS percentil 5 | Uso GPU | Uso CPU | Temp. GPU mediana / máx. (°C) | Temp. CPU máx. (°C) | Core (MHz) | Consumo GPU (W) | VRAM (MB) |
|---|---|---|---|---|---|---|---|---|---|---|
| Metro Exodus (DX12) | 10:58–11:03 | 65 | 57 | 100 % | 51 % | 74 / 85 | 73 | 1283 | 136 | 3716 |
| Minecraft con shaders (OpenGL) | 11:07–11:07 | 87 | 64 | 99 % | 46 % | 71 / 74 | 72 | 1320 | 119 | 1938 |
| Call of Duty MW4, con generación de fotogramas | 11:15–11:16 | 111 | 67 | 100 % | 91 % | 65 / 69 | 81 | 1320 | 105 | 3907 |
| God of War (DX11) | 11:40–11:42 | 67 | 56 | 98 % | 69 % | 72 / 75 | 81 | 1320 | 119 | 3228 |
| Tramo sin capturas | 11:19–11:38 | 109 | 78 | 90 % | 79 % | 64 / 78 | 80 | 1320 | 94 | 2649 |

## Cómo leer la tabla

- Valores calculados sobre las muestras de cada horario. Los tramos incluyen menús, cargas y cinemáticas, así que no es un benchmark repetible.
- El percentil 5 de FPS (se excluyen muestras de 5 FPS o menos) no equivale al «1 % low».
- En Call of Duty los FPS incluyen fotogramas generados (AMD FSR).
- El estado de Resizable BAR durante estas pruebas no quedó registrado, así que no sirven para medir su efecto.
- El identificador numérico de las capturas de Call of Duty está difuminado.
