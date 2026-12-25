<#
.SYNOPSIS
  Lectura (SOLO LECTURA) de los rangos de memoria que Windows cree disponibles en tu placa.
.DESCRIPTION
  No cambia nada y NO necesita arrancar con el USB. Escribe un .txt en el Escritorio con:
   A) recursos de los puentes (Root Complex, host bridge, puentes PCI Express)
   B) todos los rangos de memoria por encima de 4 GB, con su dueno y tamano
   C) descriptores de memoria que la BIOS declara en su tabla ACPI (DSDT)
  Con eso se ve hasta donde permite Windows colocar un BAR grande.
#>
[CmdletBinding()]
param()

$ErrorActionPreference = 'Continue'
$desk = [Environment]::GetFolderPath('Desktop')
if (-not $desk -or -not (Test-Path $desk)) { $desk = $env:USERPROFILE }
$out = Join-Path $desk ('ReBar_Rangos_ACPI_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.txt')
$script:buf = New-Object System.Collections.Generic.List[string]

function W([string]$s) { $script:buf.Add($s) }
function Sec([string]$t) { W ''; W ('=== ' + $t + ' ===') }
function Hex($v) { if ($null -eq $v) { return '?' } try { return ('0x{0:X}' -f [uint64]$v) } catch { return [string]$v } }
function Probar([scriptblock]$sb) {
    try { & $sb } catch { W ('  (no disponible: ' + $_.Exception.Message + ')') }
}

W 'ReBar - rangos de memoria y ACPI (solo lectura)'
W ('Fecha: ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'))

$nombres = @{}
$memFin = @{}
$ioFin = @{}
$res = New-Object System.Collections.Generic.List[object]
$porDisp = @{}

Probar {
    foreach ($p in @(Get-CimInstance Win32_PnPEntity)) { $nombres[[string]$p.DeviceID] = $p.Name }
    foreach ($m in @(Get-CimInstance Win32_DeviceMemoryAddress)) { $memFin[[string]$m.StartingAddress] = $m.EndingAddress }
    foreach ($m in @(Get-CimInstance Win32_PortResource)) { $ioFin[[string]$m.StartingAddress] = $m.EndingAddress }
    foreach ($a in @(Get-CimInstance Win32_PNPAllocatedResource)) {
        $dep = $a.Dependent
        $ant = $a.Antecedent
        if (-not $dep -or -not $ant) { continue }
        $id = [string]$dep.DeviceID
        $cn = $ant.CimClass.CimClassName
        $txt = $null
        $ini = [uint64]0
        $fin = $null
        if ($cn -eq 'Win32_DeviceMemoryAddress') {
            $ini = [uint64]$ant.StartingAddress
            $fin = $memFin[[string]$ini]
            $txt = 'memoria ' + (Hex $ini) + ' - ' + (Hex $fin)
            $res.Add([pscustomobject]@{ Id = $id; Ini = $ini; Fin = $fin })
        } elseif ($cn -eq 'Win32_PortResource') {
            $ini = [uint64]$ant.StartingAddress
            $txt = 'puerto  ' + (Hex $ini) + ' - ' + (Hex $ioFin[[string]$ini])
        } elseif ($cn -eq 'Win32_IRQResource') {
            $txt = 'irq     ' + $ant.IRQNumber
        }
        if ($txt) {
            if (-not $porDisp.ContainsKey($id)) { $porDisp[$id] = New-Object System.Collections.Generic.List[string] }
            $porDisp[$id].Add($txt)
        }
    }
}

Sec 'A. Recursos de puentes y raices PCI (lo que Windows recibio de la BIOS/ACPI)'
Probar {
    $ids = @($porDisp.Keys | Where-Object {
        $_ -match '^ACPI\\PNP0A0[38]' -or $_ -match '^PCI\\VEN_8086&DEV_01(50|51)' -or $_ -match '^PCI\\VEN_8086&DEV_1C1[0-9A-F]'
    } | Sort-Object)
    foreach ($n in $nombres.Keys) {
        if ($nombres[$n] -match 'Root Complex|Root Port|Host Bridge|Puente|Bridge') {
            if ($porDisp.ContainsKey($n) -and ($ids -notcontains $n)) { $ids += $n }
        }
    }
    if (-not $ids.Count) { W '  (sin datos)' }
    foreach ($id in $ids) {
        W ('  ' + $nombres[$id] + '   [' + $id + ']')
        foreach ($t in $porDisp[$id]) { W ('      ' + $t) }
    }
}

Sec 'B. Todos los rangos de memoria sobre 4 GB, con su dueno'
Probar {
    $lista = @($res | Where-Object { $_.Ini -ge 4294967296 } | Sort-Object Ini)
    if (-not $lista.Count) { W '  (ninguno)' }
    foreach ($r in $lista) {
        $tam = ''
        if ($null -ne $r.Fin) { $tam = '   (' + [math]::Round((([uint64]$r.Fin - $r.Ini + 1) / 1MB), 2) + ' MB)' }
        W ('  ' + (Hex $r.Ini) + ' - ' + (Hex $r.Fin) + $tam + '   ' + $nombres[$r.Id] + '   [' + $r.Id + ']')
    }
}

Sec 'C. Descriptores de memoria en la tabla ACPI (DSDT)'
Probar {
    Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class RbFw {
    [DllImport("kernel32.dll", SetLastError = true)]
    public static extern uint GetSystemFirmwareTable(uint sig, uint id, byte[] buf, uint size);
}
'@
    $sigAcpi = [uint32]0x41435049
    $idDsdt = [BitConverter]::ToUInt32([Text.Encoding]::ASCII.GetBytes('DSDT'), 0)
    $n = [RbFw]::GetSystemFirmwareTable($sigAcpi, $idDsdt, $null, 0)
    if ($n -eq 0) { W '  (no se pudo leer la DSDT)'; return }
    $b = New-Object byte[] $n
    $r = [RbFw]::GetSystemFirmwareTable($sigAcpi, $idDsdt, $b, $n)
    W ('  DSDT: ' + $r + ' bytes   OEM=' + [Text.Encoding]::ASCII.GetString($b, 10, 6) + '   revision=' + $b[8])
    W '  (los valores pueden ser plantillas que la BIOS rellena al arrancar; ceros = relleno posterior)'
    $cuenta = 0
    for ($i = 0; $i -lt ($r - 50); $i++) {
        if ($b[$i] -eq 0x8A -and $b[$i + 1] -eq 0x2B -and $b[$i + 2] -eq 0 -and $b[$i + 3] -eq 0) {
            $mn = [BitConverter]::ToUInt64($b, $i + 14)
            $mx = [BitConverter]::ToUInt64($b, $i + 22)
            $ln = [BitConverter]::ToUInt64($b, $i + 38)
            W ('  QWord memoria @' + $i + '   min=' + (Hex $mn) + '   max=' + (Hex $mx) + '   largo=' + (Hex $ln))
            $cuenta++
        } elseif ($b[$i] -eq 0x87 -and $b[$i + 1] -eq 0x17 -and $b[$i + 2] -eq 0 -and $b[$i + 3] -eq 0) {
            $mn = [BitConverter]::ToUInt32($b, $i + 10)
            $mx = [BitConverter]::ToUInt32($b, $i + 14)
            $ln = [BitConverter]::ToUInt32($b, $i + 22)
            W ('  DWord memoria @' + $i + '   min=' + (Hex $mn) + '   max=' + (Hex $mx) + '   largo=' + (Hex $ln))
            $cuenta++
        }
        if ($cuenta -ge 80) { W '  (lista cortada en 80)'; break }
    }
    if (-not $cuenta) { W '  (no se encontraron descriptores)' }
}

W ''
W 'Fin.'
$utf8 = New-Object System.Text.UTF8Encoding($true)
[IO.File]::WriteAllLines($out, $script:buf.ToArray(), $utf8)
Write-Host ''
Write-Host ('Listo. Archivo guardado en: ' + $out) -ForegroundColor Green
Write-Host 'Comparte ese archivo si pides ayuda.'
