param([ValidateSet('Comprobar','Aplicar','Activar','Inicio','Quitar')][string]$Accion = 'Comprobar')
$ErrorActionPreference = 'Stop'
$dest = Join-Path $env:ProgramFiles 'PerfilEdu'
$marca = Join-Path $dest 'ultima_aplicacion.txt'
$log = Join-Path $dest 'registro.txt'
$exe = Join-Path $PSScriptRoot 'PerfilEdu.exe'

function Ejecutar($modo) {
    $salida = & $exe $modo 2>&1
    $script:codigo = $LASTEXITCODE
    $salida | ForEach-Object { Write-Host $_ }
    if (Test-Path $dest) { Add-Content $log (@("--- $(Get-Date -Format s) $modo (codigo $script:codigo)") + $salida) }
}
function Aplicar {
    New-Item -ItemType Directory $dest -Force | Out-Null
    Set-Content $marca (Get-Date -Format o)
    Ejecutar '--aplicar'
}

switch ($Accion) {
    'Comprobar' { Ejecutar '--ver' }
    'Aplicar'   { Aplicar }
    'Activar' {
        Aplicar
        if ($script:codigo -ne 0) { Write-Host 'Hubo fallos: NO se activo el arranque automatico.' -ForegroundColor Red; break }
        foreach ($a in 'PerfilEdu.exe','PerfilEdu.ps1','perfil.xml') {
            if ($PSScriptRoot -ne $dest) { Copy-Item (Join-Path $PSScriptRoot $a) $dest -Force }
        }
        $ac = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument "-NoProfile -WindowStyle Hidden -ExecutionPolicy Bypass -File `"$dest\PerfilEdu.ps1`" -Accion Inicio"
        $quien = [Security.Principal.WindowsIdentity]::GetCurrent().Name
        $tr = New-ScheduledTaskTrigger -AtLogOn -User $quien
        $tr.Delay = 'PT60S'
        $pr = New-ScheduledTaskPrincipal -UserId $quien -RunLevel Highest
        $cf = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries
        Register-ScheduledTask -TaskName 'PerfilEdu' -Action $ac -Trigger $tr -Principal $pr -Settings $cf -Force | Out-Null
        Write-Host 'Activado: se aplica 60 segundos despues de iniciar sesion.' -ForegroundColor Green
    }
    'Inicio' {
        if (Test-Path $marca) {
            $desde = [datetime](Get-Content $marca -Raw).Trim()
            $mal = Get-WinEvent -FilterHashtable @{LogName='System'; ProviderName='Microsoft-Windows-Kernel-Power'; Id=41; StartTime=$desde} -MaxEvents 1 -ErrorAction SilentlyContinue
            if ($mal) { Add-Content $log "--- $(Get-Date -Format s) NO aplicado: hubo un apagado incorrecto desde la ultima vez."; break }
        }
        Aplicar
    }
    'Quitar' {
        Unregister-ScheduledTask -TaskName 'PerfilEdu' -Confirm:$false -ErrorAction SilentlyContinue
        Remove-Item $marca -ErrorAction SilentlyContinue
        Write-Host 'Arranque automatico quitado. Para volver a fabrica usa la flecha circular de Adrenalin.' -ForegroundColor Green
    }
}
