# Ayudante para instalar el INF modificado (sin firma). EXPERIMENTAL: no probado en Windows.
$ErrorActionPreference = 'Stop'
$Aqui     = $PSScriptRoot
$Respaldo = Join-Path $Aqui 'respaldo_driver'

function TarjetaAMD {
    Get-CimInstance Win32_PnPSignedDriver |
        Where-Object { $_.DeviceClass -eq 'DISPLAY' -and $_.DeviceID -match 'VEN_1002' } |
        Select-Object -First 1
}

function Punto {
    Enable-ComputerRestore -Drive ($env:SystemDrive + '\')
    Checkpoint-Computer -Description 'Antes del driver ReBARLab' -RestorePointType MODIFY_SETTINGS
    Write-Host 'Si no salio ningun aviso, el punto quedo creado (Windows permite uno cada 24 h).' -ForegroundColor Green
}

function Respaldar {
    $t = TarjetaAMD
    if (-not $t) { throw 'No se encontro la tarjeta AMD.' }
    if (Test-Path -LiteralPath $Respaldo) { Write-Host ('Ya existe un respaldo, no se pisa: ' + $Respaldo) -ForegroundColor Yellow; return }
    New-Item -ItemType Directory -Path $Respaldo | Out-Null
    pnputil /export-driver $t.InfName $Respaldo
    if ($LASTEXITCODE -ne 0) { Remove-Item -LiteralPath $Respaldo -Recurse -Force; throw 'No se pudo respaldar el driver.' }
    Write-Host ('Driver actual ' + $t.DriverVersion + ' guardado en ' + $Respaldo) -ForegroundColor Green
}

function ReiniciarSinFirma {
    Write-Host 'Al reiniciar: Solucionar problemas > Opciones avanzadas > Configuracion de inicio > Reiniciar > tecla 7.'
    Write-Host 'Si usas BitLocker, ten a mano la clave de recuperacion. Guarda tu trabajo.'
    if ((Read-Host 'Escribe SI para reiniciar ahora') -eq 'SI') { shutdown /r /o /t 5 }
}

function Instalar {
    if (-not (Test-Path -LiteralPath $Respaldo)) { throw 'Primero haz el respaldo (opcion 2).' }
    $carpeta = (Read-Host 'Ruta de la carpeta WT6A_INF del driver nuevo (usa una COPIA)').Trim('"',' ')
    $destino = Join-Path $carpeta 'u0206598.inf'
    if (-not (Test-Path -LiteralPath $destino)) { throw 'En esa carpeta no hay u0206598.inf.' }
    & (Join-Path $Aqui 'Modificar_INF.ps1') -Inf $destino
    pnputil /add-driver $destino /install
    if ($LASTEXITCODE -eq 0 -or $LASTEXITCODE -eq 3010) {
        Write-Host 'pnputil termino. Reinicia y usa la opcion 5.' -ForegroundColor Green
    } else {
        Write-Host ('pnputil fallo (codigo ' + $LASTEXITCODE + ').') -ForegroundColor Yellow
        Write-Host 'Comprueba que arrancaste con la tecla 7, o instala a mano:'
        Write-Host 'Administrador de dispositivos > tarjeta > Actualizar controlador > Buscar en mi equipo >'
        Write-Host 'Elegir de una lista > Usar disco > ' $destino
    }
}

function Verificar {
    $t = TarjetaAMD
    if ($t) { Write-Host ('Driver: ' + $t.DriverVersion + '  (' + $t.InfName + ')') }
    Get-PnpDevice -Class Display | Format-Table FriendlyName, Status, Problem -AutoSize | Out-Host
    $base = 'HKLM:\SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}'
    Get-ChildItem $base -ErrorAction SilentlyContinue | Where-Object { $_.PSChildName -match '^\d{4}$' } | ForEach-Object {
        $p = Get-ItemProperty (Join-Path $base $_.PSChildName)
        if ($p.MatchingDeviceId -match 'ven_1002') {
            $p | Format-List DriverDesc, KMD_RebarControlMode, KMD_RebarControlSupport, KMD_EnableReBarForLegacyASIC,
                EnableUlps, PP_SclkDeepSleepDisable, PP_ForceHighDPMLevel, KMD_OSControlsGPUPower, PP_GPUPowerDownEnabled | Out-Host
        }
    }
}

function Restaurar {
    $inf = Get-ChildItem -LiteralPath $Respaldo -Filter *.inf -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $inf) { throw 'No hay respaldo.' }
    $t = TarjetaAMD
    if ((Read-Host 'Se quitara el driver actual y se instalara el respaldo. Escribe SI') -ne 'SI') { return }
    # Solo se borra un paquete de terceros (oemNN.inf); nunca el driver basico de Windows.
    if ($t -and $t.InfName -match '^oem\d+\.inf$') { pnputil /delete-driver $t.InfName /uninstall /force }
    pnputil /add-driver $inf.FullName /install
    Write-Host 'Reinicia. Si la tarjeta sigue mal, usa el punto de restauracion.'
}

function PonerModoPrueba {
    Write-Host 'Activa el modo de prueba de Windows. Algunos anti-trampas no dejan jugar asi.' -ForegroundColor Yellow
    Write-Host 'Para instalar un INF sin firma puede no bastar: en ese caso usa tambien la opcion 3 (tecla 7).'
    if ((Read-Host 'Escribe SI para activarlo') -ne 'SI') { return }
    bcdedit /set testsigning on
    if ($LASTEXITCODE -ne 0) { throw 'bcdedit fallo. Revisa que Secure Boot este desactivado.' }
    Write-Host 'Activado. Reinicia. Para quitarlo usa la opcion 8.' -ForegroundColor Green
}

function QuitarModoPrueba {
    bcdedit /set testsigning off
    if ($LASTEXITCODE -ne 0) { throw 'bcdedit fallo.' }
    Write-Host 'Modo de prueba quitado. Reinicia.' -ForegroundColor Green
}

while ($true) {
    Write-Host ''
    Write-Host '1. Crear punto de restauracion'
    Write-Host '2. Respaldar el driver actual'
    Write-Host '3. Reiniciar para instalar sin firma (tecla 7)'
    Write-Host '4. Instalar el driver modificado'
    Write-Host '5. Verificar'
    Write-Host '6. Volver al driver respaldado'
    Write-Host '7. Activar modo de prueba (testsigning on)'
    Write-Host '8. Quitar ese comando (testsigning off)'
    Write-Host '0. Salir'
    $op = Read-Host 'Opcion'
    try {
        switch ($op) {
            '1' { Punto }  '2' { Respaldar }  '3' { ReiniciarSinFirma }
            '4' { Instalar }  '5' { Verificar }  '6' { Restaurar }  '7' { PonerModoPrueba }  '8' { QuitarModoPrueba }  '0' { exit }
        }
    } catch { Write-Host $_.Exception.Message -ForegroundColor Red }
}
