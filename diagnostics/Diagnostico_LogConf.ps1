<#
.SYNOPSIS
  Volcado de SOLO LECTURA de la configuracion de recursos que Windows guarda en el registro.
.DESCRIPTION
  No cambia nada y NO necesita el USB. Usa "reg export" (solo lee) para copiar a un .txt del
  Escritorio los datos binarios (hexadecimal) de la raiz PCI, los puentes, la GPU y los recursos
  de placa base. De ahi se puede leer que ventana de memoria sobre 4 GB le declaro la BIOS a Windows.
  Pide permisos de administrador.
#>
[CmdletBinding()]
param([switch]$Elevado)

$ErrorActionPreference = 'Continue'

function EsAdmin {
    return ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}
if (-not (EsAdmin)) {
    Write-Host 'Se necesitan permisos de administrador. Se abrira una ventana nueva (acepta el aviso de Windows)...' -ForegroundColor Yellow
    Start-Process -FilePath 'powershell.exe' -Verb RunAs -ArgumentList ('-NoProfile -ExecutionPolicy Bypass -File "' + $PSCommandPath + '" -Elevado')
    Write-Host 'El archivo aparecera en el Escritorio cuando termine la ventana nueva.'
    return
}

$desk = [Environment]::GetFolderPath('Desktop')
if (-not $desk -or -not (Test-Path $desk)) { $desk = $env:USERPROFILE }
$out = Join-Path $desk ('ReBar_LogConf_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.txt')
$script:buf = New-Object System.Collections.Generic.List[string]

function W([string]$s) { $script:buf.Add($s) }

function Exportar([string]$regPath) {
    $tmp = Join-Path $env:TEMP ('rb_' + [guid]::NewGuid().ToString('N') + '.reg')
    & reg.exe export $regPath $tmp /y 2>&1 | Out-Null
    $r = @()
    if (Test-Path -LiteralPath $tmp) {
        $r = @(Get-Content -LiteralPath $tmp -Encoding Unicode)
        Remove-Item -LiteralPath $tmp -Force -ErrorAction SilentlyContinue
    }
    return $r
}

function Volcar([string]$titulo, [string[]]$claves) {
    W ''
    W ('--- ' + $titulo)
    $alguno = $false
    foreach ($c in $claves) {
        $lineas = Exportar $c
        if ($lineas.Count) {
            $alguno = $true
            foreach ($l in $lineas) {
                if ($l -and $l -notmatch '^Windows Registry Editor') { W ('  ' + $l) }
            }
        }
    }
    if (-not $alguno) { W '  (sin datos o sin acceso)' }
}

W 'ReBar - volcado de LogConf (solo lectura, via reg export)'
W ('Fecha: ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'))

$rutaEnum = 'HKLM\SYSTEM\CurrentControlSet\Enum\'
$ids = New-Object System.Collections.Generic.List[string]
$ids.Add('ACPI\PNP0A08\0')
try {
    foreach ($p in @(Get-CimInstance Win32_PnPEntity)) {
        $d = [string]$p.DeviceID
        if ($d -match '^PCI\\VEN_8086&DEV_(0150|0151)' -or $d -match '^PCI\\VEN_1002&DEV_67DF' -or $d -match '^PCI\\VEN_8086&DEV_1C(16|1A|20|22)' -or $d -match '^ACPI\\PNP0C02') {
            if (-not $ids.Contains($d)) { $ids.Add($d) }
        }
    }
} catch { W ('(no se pudo listar dispositivos: ' + $_.Exception.Message + ')') }

foreach ($id in $ids) {
    try { Volcar $id @(($rutaEnum + $id + '\LogConf'), ($rutaEnum + $id + '\Control')) } catch { W ('  (error: ' + $_.Exception.Message + ')') }
}
try { Volcar 'Mapa de memoria fisica que ve Windows (RESOURCEMAP)' @('HKLM\HARDWARE\RESOURCEMAP\System Resources\Physical Memory') } catch { W ('  (error: ' + $_.Exception.Message + ')') }

W ''
W 'Fin.'
$utf8 = New-Object System.Text.UTF8Encoding($true)
[IO.File]::WriteAllLines($out, $script:buf.ToArray(), $utf8)
Write-Host ''
Write-Host ('Listo. Archivo guardado en: ' + $out) -ForegroundColor Green
Write-Host 'Comparte ese archivo si pides ayuda.'
if ($Elevado) { Read-Host 'Pulsa Enter para cerrar' }
