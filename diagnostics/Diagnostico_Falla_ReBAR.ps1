<#
.SYNOPSIS
  Diagnostico de SOLO LECTURA: recoge de Windows lo que paso en el arranque con ReBarLab.
.DESCRIPTION
  No cambia nada. Escribe un archivo de texto en el Escritorio con:
   - horas de arranque/apagado y reinicios inesperados
   - estado de la GPU (codigo de problema, driver)
   - rangos de memoria por encima de 4 GB que Windows tiene asignados
   - errores y avisos del registro de eventos (driver de video, PnP, WHEA)
   - volcados de memoria (si los hubo) y claves de ReBAR del driver AMD
  Comparte ese archivo si pides ayuda.
#>
[CmdletBinding()]
param([int]$Horas = 36)

$ErrorActionPreference = 'Continue'
$desk = [Environment]::GetFolderPath('Desktop')
if (-not $desk -or -not (Test-Path $desk)) { $desk = $env:USERPROFILE }
$out = Join-Path $desk ('ReBar_Diagnostico_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.txt')
$script:buf = New-Object System.Collections.Generic.List[string]

function W([string]$s) { $script:buf.Add($s) }
function Sec([string]$t) { W ''; W ('=== ' + $t + ' ===') }
function Probar([scriptblock]$sb) {
    try { & $sb } catch { W ('  (no disponible: ' + $_.Exception.Message + ')') }
}
function Hex($v) { if ($null -eq $v) { return '?' } try { return ('0x{0:X}' -f [uint64]$v) } catch { return [string]$v } }
function Linea1($m, [int]$max) {
    if (-not $m) { return '' }
    $l = ($m -split '[\r\n]+')[0]
    if ($l.Length -gt $max) { $l = $l.Substring(0, $max) + '...' }
    return $l
}
function Evt($e) {
    return ('  ' + $e.TimeCreated.ToString('yyyy-MM-dd HH:mm:ss') + '  Id=' + $e.Id + '  ' + $e.ProviderName + '  ' + (Linea1 $e.Message 230))
}

$desde = (Get-Date).AddHours(-$Horas)
W 'ReBar - Diagnostico post-fallo (solo lectura)'
W ('Fecha: ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + '   Ventana de eventos: ultimas ' + $Horas + ' horas')

Sec '1. Sistema'
Probar {
    $os = Get-CimInstance Win32_OperatingSystem
    W ('  ' + $os.Caption + '  version ' + $os.Version + '  build ' + $os.BuildNumber)
    W ('  Ultimo arranque de Windows: ' + $os.LastBootUpTime)
    $adm = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
    W ('  Ejecutado como administrador: ' + $adm)
}

Sec '2. Arranques, apagados y reinicios inesperados'
Probar {
    $ev = Get-WinEvent -FilterHashtable @{ LogName = 'System'; StartTime = $desde; Id = 12, 13, 41, 1001, 1074, 6005, 6006, 6008 } -ErrorAction SilentlyContinue |
          Sort-Object TimeCreated
    if (-not $ev) { W '  (sin eventos)' }
    foreach ($e in $ev) { W (Evt $e) }
}

Sec '3. Tarjeta grafica (como la ve Windows ahora)'
Probar {
    foreach ($v in @(Get-CimInstance Win32_VideoController)) {
        W ('  Nombre: ' + $v.Name)
        W ('    Estado: ' + $v.Status + '   Driver: ' + $v.DriverVersion + ' (' + $v.DriverDate + ')')
        W ('    Resolucion actual: ' + $v.CurrentHorizontalResolution + 'x' + $v.CurrentVerticalResolution + '   AdapterRAM: ' + $v.AdapterRAM)
        W ('    PNPDeviceID: ' + $v.PNPDeviceID)
    }
}
Probar {
    foreach ($p in @(Get-CimInstance Win32_PnPEntity | Where-Object { $_.DeviceID -like 'PCI\VEN_1002*' })) {
        W ('  PnP: ' + $p.Name + '   Estado=' + $p.Status + '   CodigoProblema=' + $p.ConfigManagerErrorCode)
    }
}

Sec '4. Rangos de memoria sobre 4 GB asignados por Windows'
Probar {
    $r = @(Get-CimInstance Win32_DeviceMemoryAddress | Where-Object { $_.StartingAddress -ge 4294967296 } | Sort-Object StartingAddress)
    if (-not $r.Count) { W '  (ninguno)' }
    foreach ($x in $r) { W ('  ' + (Hex $x.StartingAddress) + ' - ' + (Hex $x.EndingAddress) + '   ' + $x.Name) }
}
Probar {
    W '  Recursos de la GPU (1002:67DF):'
    $n = 0
    foreach ($a in @(Get-CimInstance Win32_PNPAllocatedResource)) {
        $dep = $a.Dependent
        if ($dep -and $dep.DeviceID -like 'PCI\VEN_1002&DEV_67DF*') {
            $n++
            $ant = $a.Antecedent
            W ('    ' + $ant.CimClass.CimClassName + '  inicio=' + (Hex $ant.StartingAddress))
        }
    }
    if (-not $n) { W '    (no se pudo asociar)' }
}

Sec '5. Errores y avisos del sistema (ultimas horas)'
Probar {
    $ev = Get-WinEvent -FilterHashtable @{ LogName = 'System'; StartTime = $desde; Level = 1, 2, 3 } -ErrorAction SilentlyContinue |
          Sort-Object TimeCreated | Select-Object -First 150
    if (-not $ev) { W '  (sin eventos)' }
    foreach ($e in $ev) { W (Evt $e) }
}

Sec '6. Eventos del driver de video, PnP y hardware (cualquier nivel)'
Probar {
    $prov = 'Display', 'amdkmdag', 'amdkmdap', 'amdwddmg', 'Microsoft-Windows-DxgKrnl', 'Microsoft-Windows-WHEA-Logger', 'Microsoft-Windows-Kernel-PnP'
    $ev = Get-WinEvent -FilterHashtable @{ LogName = 'System'; StartTime = $desde; ProviderName = $prov } -ErrorAction SilentlyContinue |
          Where-Object { $_.ProviderName -ne 'Microsoft-Windows-Kernel-PnP' -or $_.Id -in 219, 411, 441 } |
          Sort-Object TimeCreated | Select-Object -First 100
    if (-not $ev) { W '  (sin eventos)' }
    foreach ($e in $ev) { W (Evt $e) }
}
Probar {
    W '  Registro Kernel-PnP/Configuration (solo lo que menciona AMD, 1002):'
    $ev = Get-WinEvent -FilterHashtable @{ LogName = 'Microsoft-Windows-Kernel-PnP/Configuration'; StartTime = $desde } -ErrorAction SilentlyContinue |
          Where-Object { $_.Message -match '1002' } | Sort-Object TimeCreated | Select-Object -First 40
    if (-not $ev) { W '    (sin eventos)' }
    foreach ($e in $ev) { W ('  ' + (Evt $e)) }
}

Sec '7. Errores de aplicaciones relacionados con el driver AMD'
Probar {
    $ev = Get-WinEvent -FilterHashtable @{ LogName = 'Application'; StartTime = $desde; Level = 2 } -ErrorAction SilentlyContinue |
          Where-Object { $_.Message -match 'amd|ati|radeon|dxgi|d3d' } | Sort-Object TimeCreated | Select-Object -First 30
    if (-not $ev) { W '  (sin eventos)' }
    foreach ($e in $ev) { W (Evt $e) }
}

Sec '8. Volcados de memoria'
Probar {
    $found = $false
    foreach ($d in 'C:\Windows\Minidump', 'C:\Windows\LiveKernelReports') {
        if (Test-Path $d) {
            foreach ($f in @(Get-ChildItem $d -Recurse -ErrorAction SilentlyContinue | Where-Object { -not $_.PSIsContainer } | Sort-Object LastWriteTime -Descending | Select-Object -First 15)) {
                $found = $true
                W ('  ' + $f.LastWriteTime.ToString('yyyy-MM-dd HH:mm') + '  ' + $f.FullName + '  (' + $f.Length + ' bytes)')
            }
        }
    }
    if (Test-Path 'C:\Windows\MEMORY.DMP') { $found = $true; W ('  MEMORY.DMP: ' + (Get-Item 'C:\Windows\MEMORY.DMP').LastWriteTime) }
    if (-not $found) { W '  (no hay volcados)' }
}

Sec '9. Claves de ReBAR del driver AMD en el registro'
Probar {
    $base = 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}'
    foreach ($k in @(Get-ChildItem $base -ErrorAction SilentlyContinue | Where-Object { $_.PSChildName -match '^\d{4}$' })) {
        $p = Get-ItemProperty $k.PSPath -ErrorAction SilentlyContinue
        if ($p -and $p.DriverDesc) {
            W ('  ' + $k.PSChildName + '  ' + $p.DriverDesc)
            foreach ($n in 'KMD_RebarControlMode', 'KMD_RebarControlSupport', 'KMD_EnableReBarForLegacyASIC') {
                $val = $p.$n
                if ($null -ne $val) { W ('      ' + $n + ' = ' + $val) }
            }
        }
    }
}

W ''
W 'Fin del diagnostico.'
$utf8 = New-Object System.Text.UTF8Encoding($true)
[IO.File]::WriteAllLines($out, $script:buf.ToArray(), $utf8)
Write-Host ''
Write-Host ('Listo. Archivo guardado en: ' + $out) -ForegroundColor Green
Write-Host 'Comparte ese archivo si pides ayuda.'
