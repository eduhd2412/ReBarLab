# Agrega la seccion ReBARLab a un INF de AMD (Polaris10) sin cambiar nada mas.
param([Parameter(Mandatory=$true)][string]$Inf)
$ErrorActionPreference = 'Stop'
$ruta = (Resolve-Path -LiteralPath $Inf).ProviderPath
$enc  = [Text.Encoding]::GetEncoding(28591)   # conserva los bytes tal cual
$txt  = $enc.GetString([IO.File]::ReadAllBytes($ruta))
if ($txt.Contains('[ati2mtag_ReBARLab_Tweaks]')) { Write-Host 'Este INF ya esta modificado.'; return }
$nl = "`n"; if ($txt.Contains("`r`n")) { $nl = "`r`n" }
$lineas = New-Object 'System.Collections.Generic.List[string]'
$lineas.AddRange([string[]]($txt -split $nl))
$ini = $lineas.IndexOf('[ati2mtag_Polaris10]')
$srv = $lineas.IndexOf('[ati2mtag_Polaris10.Services]')
if ($ini -lt 0 -or $srv -lt 0) { throw 'Este INF no tiene las secciones de Polaris10: no se cambio nada.' }
$ultimo = -1
for ($k = $ini + 1; $k -lt $lineas.Count -and -not $lineas[$k].StartsWith('['); $k++) {
    if ($lineas[$k] -match '^\s*AddReg\s*=') { $ultimo = $k }
}
if ($ultimo -lt 0) { throw 'No se encontro AddReg en la seccion Polaris10.' }
$seccion = [string[]]@(
    '[ati2mtag_ReBARLab_Tweaks]',
    '; ReBAR',
    'HKR,,KMD_RebarControlMode,%REG_DWORD%,1',
    'HKR,,KMD_RebarControlSupport,%REG_DWORD%,1',
    'HKR,,KMD_EnableReBarForLegacyASIC,%REG_DWORD%,1',
    '; ULPS (13)',
    'HKR,,EnableUlps,%REG_DWORD%,0',
    'HKR,,PP_DisableULPS,%REG_DWORD%,1',
    '; Reposo (14)',
    'HKR,,PP_SclkDeepSleepDisable,%REG_DWORD%,1',
    'HKR,,PP_EnableSclkDeepSleepAboveLow,%REG_DWORD%,0',
    'HKR,,PP_DisableLightSleep,%REG_DWORD%,1',
    'HKR,,DisableSamuLightSleep,%REG_DWORD%,1',
    'HKR,,DisableVceLightSleep,%REG_DWORD%,1',
    'HKR,,DisableXdmaLightSleep,%REG_DWORD%,1',
    '; Rendimiento Overdrive (15)',
    'HKR,,PP_Force3DPerformanceMode,%REG_DWORD%,1',
    'HKR,,PP_ForceHighDPMLevel,%REG_DWORD%,1',
    'HKR,,PP_ForceSCLKHigh,%REG_DWORD%,1',
    'HKR,,PP_ForceMCLKHigh,%REG_DWORD%,1',
    'HKR,,PP_ForceHighUVDState,%REG_DWORD%,1',
    'HKR,,DisableAspmL0s,%REG_DWORD%,1',
    'HKR,,DisableAspmL1,%REG_DWORD%,1',
    'HKR,,EnableAspmL0s,%REG_DWORD%,0',
    'HKR,,EnableAspmL1,%REG_DWORD%,0',
    'HKR,,AsicOnLowPower,%REG_DWORD%,0',
    '; Energia del sistema (16)',
    'HKR,,KMD_OSControlsGPUPower,%REG_DWORD%,0',
    'HKR,,KMD_UseBestGPUPowerOption,%REG_DWORD%,1',
    '; Ahorro (18)',
    'HKR,,PP_GPUPowerDownEnabled,%REG_DWORD%,0',
    'HKR,UMD,PP_GPUPowerDownEnabled,%REG_BINARY%,30,00',
    'HKR,UMD,PowerState,%REG_BINARY%,30,00',
    ''
)
# Primero la seccion (esta mas abajo) para no mover el indice de arriba.
$lineas.InsertRange($srv, $seccion)
$lineas.Insert($ultimo + 1, 'AddReg = ati2mtag_ReBARLab_Tweaks')
Copy-Item -LiteralPath $ruta -Destination ($ruta + '.original')
[IO.File]::WriteAllBytes($ruta, $enc.GetBytes(($lineas -join $nl)))
Write-Host 'INF modificado. El original queda como .original.' -ForegroundColor Green
