# Perfil de overclock RX 570 (1400 / 2000 MHz)

Perfil de AMD Software (Adrenalin) probado en la RX 570 Red Devil de 4 GB del equipo de ReBarLab (`1002:67DF`, revisión `EF`). Es un overclock: **úsalo bajo tu responsabilidad**.

## Ajustes

| Ajuste | Valor |
|---|---|
| Núcleo, estado 7 | 1400 MHz |
| Voltaje, estados 4 a 7 | 1150 mV |
| Memoria | 2000 MHz, timing sin cambios (automático) |
| Límite de potencia | +50 % |
| Ventilador | 30 °C 90 %, 45 °C 95 %, 55 °C o más 100 % |

Todos los valores están en [Perfil_RX570_1400_2000.xml](Perfil_RX570_1400_2000.xml).

## Estabilidad: de qué damos fe y de qué no

**Comprobado (28/12/2026):** 6 pasadas de Unigine Tropics 1.3 en dos series de 3, sin congelamientos, con 61 a 63 °C en las capturas y unos 126 a 128 W de GPU. El núcleo marcó 1400 MHz y la memoria 2000 MHz.

**Arranque automático (29/12/2026):** probado en el equipo de prueba; el perfil se aplica pasados los 60 segundos de iniciar sesión. No se ha probado su bloqueo tras un apagado incorrecto.

**Reporte de uso (29/12/2026):** el usuario del equipo de prueba informa que el perfil se portó totalmente estable, como un perfil predefinido, sin fallas. No se registraron duración ni juegos.

**Todavía sin comprobar:**
- Sesiones de juego con duración y temperaturas registradas.
- Que Adrenalin conserve el perfil por sí solo tras reiniciar (sin el arranque automático).
- Otras tarjetas, incluidas otras RX 570.

Por lo tanto es **estable en las pruebas realizadas**, no una garantía de estabilidad general.

## Resultados

Tropics 1.3, Direct3D 11, 1366x768, 8xAA, anisotrópico 8x, Adrenalin 26.12.1, i7-3770.

| | Pasada 1 | Pasada 2 | Pasada 3 | Promedio |
|---|---|---|---|---|
| Sin el perfil (27/12) | 207,5 | 205,9 | 206,7 | 206,7 |
| Serie 1 | 219,1 | 219,2 | 219,2 | 219,2 |
| Serie 2 | 219,9 | 219,1 | 219,7 | 219,6 |

| Mínimos (FPS) | Pasada 1 | Pasada 2 | Pasada 3 |
|---|---|---|---|
| Serie 1 | 129,5 | 127,9 | 126,9 |
| Serie 2 | 128,3 | 119,4 | 116,6 |

Para la serie 2 se importó una copia pensada para 1200 mV, pero Adrenalin **siguió en 1150 mV**. Las dos series corresponden al mismo voltaje configurado. En la serie 2 se midieron 1,162 V.

## Intentos anteriores

| Intento | Resultado |
|---|---|
| Núcleo 1500 MHz, 1200 mV, memoria 2000 MHz, +50 % | El PC se congeló y hubo que reiniciar |
| Pasar el estado 7 a 1200 mV | No se aplicó: quedó en 1150 mV |

## Ventajas

- Cerca de **+6 %** de FPS promedio en Tropics frente a la línea base. No se ha medido en juegos.
- Temperatura moderada en la prueba, gracias a la curva agresiva.

## Riesgos

- Congelamientos, pantalla negra, rayas, cierres de juegos o pérdida de datos sin guardar.
- Cada chip es distinto: lo que aguanta esta tarjeta puede no aguantarlo otra.
- Más consumo y calor que sin overclock; usa una fuente suficiente (la del equipo de prueba es de 650 W 80 Plus Bronze).
- Ventiladores casi al máximo: mucho ruido y más desgaste.
- El overclock puede afectar la garantía del fabricante y acortar la vida de la tarjeta.

## Cómo usarlo

1. Exporta tu perfil actual como respaldo.
2. Cierra otros programas que cambien relojes o ventiladores.
3. En Adrenalin, *Rendimiento → Ajuste*, importa el XML y comprueba los valores.
4. Prueba antes de usarlo a diario. Para volver atrás, pulsa restablecer (flecha circular).

El XML lleva la revisión `EF`. Si tu tarjeta es otra, no lo fuerces.

## Arranque automático (experimental, probado en un solo PC)

[PerfilEdu_autoinicio.zip](PerfilEdu_autoinicio.zip) aplica el perfil al iniciar sesión mediante ADLX, la API de AMD. Sirve para que el perfil se vuelva a aplicar en cada inicio.

Descomprime todo y abre `MENU.bat`: **1** comprueba sin cambiar nada, **2** aplica, **3** aplica y activa en cada inicio, **4** quita el arranque automático.

Si Windows registra un apagado incorrecto después de la última aplicación, no vuelve a aplicar el perfil hasta que elijas otra vez la opción 3. No cambia el timing de memoria. El `.exe` no está firmado.

Fuente: [autoinicio/PerfilEdu_fuente.cpp](autoinicio/PerfilEdu_fuente.cpp). Se compiló con `zig c++` para `x86_64-windows-gnu` junto con `ADLXHelper.cpp` y `WinAPIs.cpp` del [SDK ADLX de AMD](https://github.com/GPUOpen-LibrariesAndSDKs/ADLX) (carpeta `SDK/`, con un `Windows.h` que incluye `windows.h`).

## Capturas

### Serie 1
![Pasada 1](capturas/serie1_pasada1.png)
![Pasada 2](capturas/serie1_pasada2.png)
![Pasada 3](capturas/serie1_pasada3.png)

### Serie 2
![Pasada 1](capturas/serie2_pasada1.png)
![Pasada 2](capturas/serie2_pasada2.png)
![Pasada 3](capturas/serie2_pasada3.png)
