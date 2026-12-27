# Smart Access Memory en Adrenalin (experimental)

ReBarLab agranda el BAR0 en el hardware. **Antes de usar este script, mira en AMD Software → Rendimiento → Ajuste: si ya dice «Resizable BAR: Activado», no lo necesitas** (así aparece en el [equipo de prueba](adrenalin_rebar_activado_2gb.png)). Si no aparece, este script pone tres valores de registro que la comunidad usa para activarlo:

`KMD_RebarControlMode`, `KMD_RebarControlSupport` y `KMD_EnableReBarForLegacyASIC`, los tres en `1`.

**Estado: sin probar en este proyecto.** El script se probó simulando el registro, no en Windows. No es soporte oficial de AMD y no garantiza más FPS: en algunos juegos puede no cambiar nada o ir peor.

## Uso
1. Crea un punto de restauración de Windows.
2. Copia esta carpeta a tu PC y abre `SAM_Adrenalin.bat` (pide permisos de administrador).
3. Opción `1` para ver el estado actual, opción `2` para activar.
4. Reinicia arrancando con el pendrive de ReBarLab.
5. Comprueba en AMD Software si aparece Smart Access Memory.

**Deshacer:** opción `3` y reinicia. No borres `respaldo_SAM.json`: ahí quedan los valores originales. Si no hay imagen, arranca sin el pendrive (o en modo seguro) y usa la opción `3`.

Una reinstalación del driver o una actualización de Windows puede borrar los valores.

Método: [Guru3D](https://forums.guru3d.com/threads/performance-for-free-unlocking-resizable-bar-for-unsupported-amd-gpus-polaris-vega-radeon-vii.445141/) y [Vega-ReBAR-Fix](https://github.com/FamousMonsterr/Vega-ReBAR-Fix).
