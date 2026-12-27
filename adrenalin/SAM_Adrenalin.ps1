<#
  Activa (o deshace) los valores de registro con los que el driver de AMD usa
  Resizable BAR en tarjetas sin soporte oficial (Polaris / Vega).
  Metodo de la comunidad (foro Guru3D). EXPERIMENTAL: no probado aun en este proyecto.
  -Accion Ver (solo lee, por defecto) | Activar | Deshacer
#>
param(
    [ValidateSet('Ver','Activar','Deshacer')]
    [string]$Accion = 'Ver'
)
$ErrorActionPreference = 'Stop'
$Base     = 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}'
$Valores  = 'KMD_RebarControlMode','KMD_RebarControlSupport','KMD_EnableReBarForLegacyASIC'
$Respaldo = Join-Path $PSScriptRoot 'respaldo_SAM.json'

if ($Accion -ne 'Ver' -and $env:OS -eq 'Windows_NT') {
    $yo = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
    if (-not $yo.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
        Write-Host 'Hace falta abrir como administrador.' -ForegroundColor Yellow; exit 1
    }
}

$tarjetas = @(Get-ChildItem -Path $Base -ErrorAction SilentlyContinue |
    Where-Object { $_.PSChildName -match '^\d{4}$' } |
    ForEach-Object {
        $p = Get-ItemProperty -Path (Join-Path $Base $_.PSChildName) -ErrorAction SilentlyContinue
        if ($p.MatchingDeviceId -match 'ven_1002') {
            New-Object psobject -Property @{ Clave = $_.PSChildName; Nombre = $p.DriverDesc; Datos = $p }
        }
    })
if ($tarjetas.Count -eq 0) { Write-Host 'No se encontro ninguna tarjeta AMD.' -ForegroundColor Yellow; exit 1 }

function Mostrar {
    foreach ($t in $tarjetas) {
        Write-Host ('[' + $t.Clave + '] ' + $t.Nombre)
        $p = Get-ItemProperty -Path (Join-Path $Base $t.Clave)
        foreach ($v in $Valores) {
            $x = $p.$v; if ($null -eq $x) { $x = '(no existe)' }
            Write-Host ('    ' + $v + ' = ' + $x)
        }
    }
}

if ($Accion -eq 'Activar') {
    # El respaldo solo se crea la primera vez, para no pisar los valores originales.
    if (-not (Test-Path -LiteralPath $Respaldo)) {
        $copia = foreach ($t in $tarjetas) {
            foreach ($v in $Valores) {
                New-Object psobject -Property @{ Clave = $t.Clave; Valor = $v; Antes = $t.Datos.$v }
            }
        }
        ConvertTo-Json @($copia) | Set-Content -LiteralPath $Respaldo -Encoding UTF8
    }
    foreach ($t in $tarjetas) {
        foreach ($v in $Valores) {
            New-ItemProperty -Path (Join-Path $Base $t.Clave) -Name $v -Value 1 -PropertyType DWord -Force | Out-Null
        }
    }
    Mostrar
    Write-Host 'Listo. Reinicia arrancando con el pendrive de ReBARLab.' -ForegroundColor Green
}
elseif ($Accion -eq 'Deshacer') {
    if (-not (Test-Path -LiteralPath $Respaldo)) { Write-Host 'No hay respaldo: no se cambio nada.' -ForegroundColor Yellow; exit 1 }
    $copia = Get-Content -LiteralPath $Respaldo -Raw | ConvertFrom-Json
    foreach ($r in $copia) {
        $ruta = Join-Path $Base $r.Clave
        if ($null -eq $r.Antes) { Remove-ItemProperty -Path $ruta -Name $r.Valor -ErrorAction SilentlyContinue }
        else { New-ItemProperty -Path $ruta -Name $r.Valor -Value $r.Antes -PropertyType DWord -Force | Out-Null }
    }
    Remove-Item -LiteralPath $Respaldo
    Mostrar
    Write-Host 'Valores originales restaurados. Reinicia.' -ForegroundColor Green
}
else { Mostrar }
