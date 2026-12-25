# Perfil RX 570 (ID 1002:67DF). Ronda C: aplicar sobre Adrenalin 26.12.1 limpia.
# Uso: -Accion Estado | Aplicar | Fijar | Deshacer
param(
    [ValidateSet('Estado','Aplicar','Fijar','Deshacer')][string]$Accion = 'Estado'
)
$ErrorActionPreference = 'Stop'

$admin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole('Administrators')
if (-not $admin) { Write-Host 'Abre PowerShell como administrador.' -ForegroundColor Red; exit 1 }

$Destino  = Join-Path $env:ProgramFiles 'PerfilRX570'
$Respaldo = Join-Path $Destino 'respaldo.json'
$Tarea    = 'PerfilRX570'
$Plan     = '7a1c5e70-5700-4c0d-9e0a-000000000570'
$Clase    = 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}'
$WU       = 'HKLM:\SOFTWARE\Policies\Microsoft\Windows\WindowsUpdate'

$gpu = Get-ChildItem $Clase -ErrorAction SilentlyContinue |
    Where-Object { $_.PSChildName -match '^\d{4}$' } |
    Where-Object { (Get-ItemProperty $_.PSPath).MatchingDeviceId -match 'ven_1002&dev_67df' } |
    Select-Object -First 1
if (-not $gpu) { Write-Host 'No encontre la RX 570 (1002:67DF). No cambie nada.' -ForegroundColor Red; exit 1 }
$K = $gpu.PSPath

$Valores = @(
    @{ Ruta = $K;       Nombre = 'EnableUlps';                Tipo = 'DWord';  Valor = 0 }
    @{ Ruta = $K;       Nombre = 'PP_SclkDeepSleepDisable';   Tipo = 'DWord';  Valor = 1 }
    @{ Ruta = "$K\UMD"; Nombre = 'ShaderCache';               Tipo = 'Binary'; Valor = [byte[]](0x32,0x00) }
    @{ Ruta = $WU;      Nombre = 'ExcludeWUDriversInQualityUpdate'; Tipo = 'DWord'; Valor = 1 }
)

function Leer($ruta, $nombre) {
    $p = Get-ItemProperty -Path $ruta -Name $nombre -ErrorAction SilentlyContinue
    if ($null -eq $p) { return $null }
    return $p.$nombre
}

function PlanActivo {
    if ((powercfg /getactivescheme) -match '([0-9a-fA-F-]{36})') { return $Matches[1] }
}

function Guardar-Respaldo {
    New-Item -ItemType Directory -Path $Destino -Force | Out-Null
    # Solo la primera vez, para no pisar los valores originales
    if (Test-Path $Respaldo) { return }
    $lista = foreach ($v in $Valores) {
        $actual = Leer $v.Ruta $v.Nombre
        @{ Ruta = $v.Ruta; Nombre = $v.Nombre; Tipo = $v.Tipo; Existia = ($null -ne $actual); Valor = $actual }
    }
    @{ Plan = (PlanActivo); Valores = @($lista) } | ConvertTo-Json -Depth 4 | Set-Content $Respaldo -Encoding UTF8
    $claveReg = ($K -replace '^.*?HKEY_LOCAL_MACHINE', 'HKLM')
    reg export $claveReg (Join-Path $Destino 'gpu_original.reg') /y | Out-Null
}

function Aplicar {
    Guardar-Respaldo
    foreach ($v in $Valores) {
        if (-not (Test-Path $v.Ruta)) { New-Item -Path $v.Ruta -Force | Out-Null }
        New-ItemProperty -Path $v.Ruta -Name $v.Nombre -PropertyType $v.Tipo -Value $v.Valor -Force | Out-Null
    }
    if (-not ((powercfg /list) -match $Plan)) {
        # Maximo rendimiento (Ultimate Performance); si no existe, Alto rendimiento
        powercfg /duplicatescheme e9a42b02-d5df-448d-aa00-03f14749eb61 $Plan | Out-Null
        if ($LASTEXITCODE -ne 0) {
            Write-Host 'Maximo rendimiento no disponible: uso Alto rendimiento.' -ForegroundColor Yellow
            powercfg /duplicatescheme 8c5e7fda-e8bf-4a96-9a85-a6e23a8c635c $Plan | Out-Null
        }
        powercfg /changename $Plan 'Maximo rendimiento RX570' | Out-Null
    }
    powercfg /setacvalueindex $Plan SUB_PCIEXPRESS ASPM 0
    powercfg /setacvalueindex $Plan SUB_SLEEP STANDBYIDLE 0
    powercfg /setacvalueindex $Plan SUB_SLEEP HIBERNATEIDLE 0
    powercfg /setacvalueindex $Plan SUB_PROCESSOR PROCTHROTTLEMIN 100
    powercfg /setacvalueindex $Plan SUB_PROCESSOR PROCTHROTTLEMAX 100
    powercfg /setactive $Plan
    Write-Host 'Perfil aplicado. Reinicia el PC.' -ForegroundColor Green
}

switch ($Accion) {
    'Estado' {
        foreach ($v in $Valores) {
            $a = Leer $v.Ruta $v.Nombre
            if ($null -eq $a) { $a = '(no existe)' }
            '{0,-34} actual: {1,-12} perfil: {2}' -f $v.Nombre, ($a -join ' '), ($v.Valor -join ' ')
        }
        powercfg /getactivescheme
    }
    'Aplicar' { Aplicar }
    'Fijar' {
        Aplicar
        $copia = Join-Path $Destino 'PerfilRX570.ps1'
        if ($PSCommandPath -ne $copia) { Copy-Item $PSCommandPath $copia -Force }
        $accionT = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument "-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File `"$copia`" -Accion Aplicar"
        $disparo = New-ScheduledTaskTrigger -AtLogOn
        $quien = New-ScheduledTaskPrincipal -UserId ([Security.Principal.WindowsIdentity]::GetCurrent().Name) -RunLevel Highest
        Register-ScheduledTask -TaskName $Tarea -Action $accionT -Trigger $disparo -Principal $quien -Force | Out-Null
        Write-Host 'Perfil fijado: se vuelve a aplicar en cada inicio de sesion.' -ForegroundColor Green
    }
    'Deshacer' {
        Unregister-ScheduledTask -TaskName $Tarea -Confirm:$false -ErrorAction SilentlyContinue
        if (-not (Test-Path $Respaldo)) { Write-Host 'No hay respaldo: nada que restaurar.'; break }
        $r = Get-Content $Respaldo -Raw | ConvertFrom-Json
        foreach ($v in $r.Valores) {
            if ($v.Existia) {
                $val = $v.Valor
                if ($v.Tipo -eq 'Binary') { $val = [byte[]]$val }
                New-ItemProperty -Path $v.Ruta -Name $v.Nombre -PropertyType $v.Tipo -Value $val -Force | Out-Null
            } else {
                Remove-ItemProperty -Path $v.Ruta -Name $v.Nombre -ErrorAction SilentlyContinue
            }
        }
        powercfg /setactive $r.Plan
        powercfg /delete $Plan
        Remove-Item $Respaldo
        Write-Host 'Valores originales restaurados. Reinicia el PC.' -ForegroundColor Green
    }
}
