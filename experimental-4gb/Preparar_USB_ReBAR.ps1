<#
.SYNOPSIS
    Prepara (y deshace) el USB de ReBarLab: Resizable BAR SIN flashear la BIOS.

.DESCRIPTION
    ReBarLab es una aplicacion UEFI (BOOTx64.efi). Se arranca desde un USB, ANTES de Windows:
    agranda el BAR0 de la Radeon (Resizable BAR), recoloca lo que haga falta y despues
    entrega el control a Windows para que arranque normal en esa misma sesion.
    No escribe nada en la BIOS, ni en la NVRAM, ni en el disco: al quitar el USB todo vuelve
    a ser como antes.

    Este script solo toca el USB (copia BOOTx64.efi + rebar.cfg). No formatea nada y no
    modifica el disco del sistema. Si el USB ya tiene otro \EFI\BOOT\BOOTx64.efi, lo guarda
    con otro nombre y lo restaura con -Accion Quitar.

.PARAMETER Accion
    Estado     Revisa el entorno (UEFI, Secure Boot, BitLocker) y lista los USB. Solo lectura.
    Preparar   Copia ReBarLab al USB y escribe su configuracion.
    Log        Muestra y guarda en el Escritorio el rebar.log que dejo el USB tras arrancar.
    Quitar     Deja el USB como estaba (borra lo que puso este script, restaura lo guardado).

.PARAMETER Modo
    Probe      (por defecto) SOLO LECTURA: calcula y muestra el plan, no escribe en la GPU.
    Aplicar    Hace el cambio de verdad (en esta sesion de arranque; no es permanente).

.PARAMETER Tamano
    512MB, 1GB (por defecto), 2GB o 4GB (EXPERIMENTAL: con 4GB, GPU-Z pierde funciones; ver README.md).

.PARAMETER Unidad
    Letra del USB (ej. E). Si no se indica, se detecta.

.PARAMETER Pausa
    Segundos que el USB espera en pantalla antes de arrancar Windows (por defecto 6).

.PARAMETER Reubicar
    Permite que, si BAR0 no cabe en su sitio, se mueva (junto con BAR2) a un hueco libre de la ventana MMIO.
    Solo usalo si el log de la prueba (Probe) dice "SI hay plan reubicando BAR0". Escribe allowmove=1.

.PARAMETER Force
    No pedir confirmaciones.

.EXAMPLE
    powershell -NoProfile -ExecutionPolicy Bypass -File .\Preparar_USB_ReBAR.ps1 -Accion Preparar -Modo Probe
#>
[CmdletBinding()]
param(
    [ValidateSet('Estado','Preparar','Log','Quitar')]
    [string]$Accion = 'Estado',
    [ValidateSet('Probe','Aplicar')]
    [string]$Modo = 'Probe',
    [ValidateSet('512MB','1GB','2GB','4GB')]
    [string]$Tamano = '1GB',
    [string]$Unidad = '',
    [ValidateRange(0,60)]
    [int]$Pausa = 6,
    [switch]$Reubicar,
    [switch]$Force
)

$ErrorActionPreference = 'Continue'
$EfiNombre  = 'BOOTx64.efi'
$EfiHashOk  = '22db9598b8d88e36340e7105beb5975c16cb020b367e9ec98c3a5136eb29f8ef'
$SufijoOrig = '.rebarlab-orig'
$AquiDir    = $PSScriptRoot
if ([string]::IsNullOrEmpty($AquiDir)) { $AquiDir = Split-Path -Parent $MyInvocation.MyCommand.Path }
$OutDir = [Environment]::GetFolderPath('Desktop')
if ([string]::IsNullOrEmpty($OutDir) -or -not (Test-Path -LiteralPath $OutDir)) { $OutDir = $env:TEMP }

# ----------------------------------------------------------------------------
# Utilidades
# ----------------------------------------------------------------------------
function Say([string]$Texto, [string]$Color = 'Gray') { Write-Host $Texto -ForegroundColor $Color }

function Titulo([string]$Texto) {
    Write-Host ''
    Write-Host ('=== ' + $Texto + ' ===') -ForegroundColor Cyan
}

function Confirmar([string]$Pregunta) {
    if ($Force) { return $true }
    $r = Read-Host ($Pregunta + ' (S/N)')
    return ($r -match '^\s*[sSyY]')
}

function Hash-Archivo([string]$Ruta) {
    try { return (Get-FileHash -LiteralPath $Ruta -Algorithm SHA256 -ErrorAction Stop).Hash.ToLower() } catch { return $null }
}

function Get-Candidatos {
    # Solo unidades USB/extraibles. Nunca la unidad del sistema.
    $sys = ([string]$env:SystemDrive).TrimEnd(':').ToUpper()
    $lista = New-Object System.Collections.Generic.List[object]
    $discosUsb = @()
    try { $discosUsb = @(Get-Disk -ErrorAction Stop | Where-Object { $_.BusType -eq 'USB' } | ForEach-Object { $_.Number }) } catch { }
    $vols = @()
    try { $vols = @(Get-Volume -ErrorAction Stop | Where-Object { $_.DriveLetter -and $_.Size -gt 0 }) } catch { }
    foreach ($v in $vols) {
        $l = ([string]$v.DriveLetter).ToUpper()
        if ($l -eq $sys) { continue }
        $esUsb = ($v.DriveType -eq 'Removable')
        if (-not $esUsb -and $discosUsb.Count -gt 0) {
            try {
                $p = Get-Partition -DriveLetter $l -ErrorAction Stop
                if ($discosUsb -contains $p.DiskNumber) { $esUsb = $true }
            } catch { }
        }
        if (-not $esUsb) { continue }
        $lista.Add([pscustomobject]@{
            Letra    = $l
            Etiqueta = [string]$v.FileSystemLabel
            Formato  = [string]$v.FileSystem
            TamanoGB = [math]::Round($v.Size / 1GB, 1)
            LibreGB  = [math]::Round($v.SizeRemaining / 1GB, 1)
        })
    }
    if ($lista.Count -eq 0) {
        try {
            foreach ($d in (Get-CimInstance -ClassName Win32_LogicalDisk -Filter 'DriveType=2' -ErrorAction Stop)) {
                $l = ([string]$d.DeviceID).TrimEnd(':').ToUpper()
                if ($l -eq $sys -or -not $d.Size) { continue }
                $lista.Add([pscustomobject]@{
                    Letra    = $l
                    Etiqueta = [string]$d.VolumeName
                    Formato  = [string]$d.FileSystem
                    TamanoGB = [math]::Round(([double]$d.Size) / 1GB, 1)
                    LibreGB  = [math]::Round(([double]$d.FreeSpace) / 1GB, 1)
                })
            }
        } catch { }
    }
    return $lista.ToArray()
}

function Elegir-Volumen {
    if (-not [string]::IsNullOrWhiteSpace($Unidad)) {
        $l = $Unidad.Trim().TrimEnd(':', '\').ToUpper()
        if ($l -notmatch '^[A-Z]$') { Say 'La letra de unidad no es valida.' 'Red'; return $null }
        $c = @(Get-Candidatos | Where-Object { $_.Letra -eq $l })
        if ($c.Count -eq 0) {
            Say ('La unidad ' + $l + ': no es un USB/extraible (o es la unidad del sistema). Por seguridad solo trabajo con USB.') 'Red'
            return $null
        }
        return $c[0]
    }
    $c = @(Get-Candidatos)
    if ($c.Count -eq 0) {
        Say 'No encontre ningun USB. Conecta un pendrive FAT32 (el USB se usa solo para este arranque) y vuelve a ejecutar.' 'Red'
        Say 'Si ya lo conectaste: debe tener letra de unidad y formato FAT32 (ver LEEME.txt, seccion 1).' 'Yellow'
        return $null
    }
    Say 'Unidades USB encontradas:' 'White'
    ($c | Format-Table Letra, Etiqueta, Formato, TamanoGB, LibreGB -AutoSize | Out-String).TrimEnd() | Write-Host
    if ($c.Count -eq 1) { return $c[0] }
    $r = (Read-Host 'Escribe la letra del USB a usar').Trim().TrimEnd(':', '\').ToUpper()
    $m = @($c | Where-Object { $_.Letra -eq $r })
    if ($m.Count -eq 0) { Say 'Esa letra no esta en la lista.' 'Red'; return $null }
    return $m[0]
}

function Get-BitLockerSistema {
    try {
        $sh = New-Object -ComObject Shell.Application
        return $sh.NameSpace(([string]$env:SystemDrive) + '\').Self.ExtendedProperty('System.Volume.BitLockerProtection')
    } catch { return $null }
}

function Get-ModoArranque {
    try { return (Get-ItemProperty -Path 'HKLM:\SYSTEM\CurrentControlSet\Control' -Name PEFirmwareType -ErrorAction Stop).PEFirmwareType } catch { return $null }
}

function Get-SecureBoot {
    try { return (Get-ItemProperty -Path 'HKLM:\SYSTEM\CurrentControlSet\Control\SecureBoot\State' -Name UEFISecureBootEnabled -ErrorAction Stop).UEFISecureBootEnabled } catch { return $null }
}

function Avisos-Entorno {
    # Devuelve $true si no hay bloqueos graves.
    $ok = $true
    $fw = Get-ModoArranque
    if ($fw -eq 2) { Say 'Arranque de Windows: UEFI  -> OK' 'Green' }
    elseif ($fw -eq 1) { Say 'Arranque de Windows: BIOS heredada (CSM)  -> ReBarLab necesita UEFI. No funcionaria.' 'Red'; $ok = $false }
    else { Say 'No pude determinar si Windows arranca en UEFI (se asume que si, la placa ya mostraba UEFI + GPT).' 'Yellow' }
    $sb = Get-SecureBoot
    if ($sb -eq 1) { Say 'Secure Boot: ACTIVADO  -> el USB NO arrancara (el .efi no esta firmado). Desactivalo en la BIOS solo para esta prueba.' 'Red'; $ok = $false }
    elseif ($sb -eq 0) { Say 'Secure Boot: desactivado  -> OK' 'Green' }
    else { Say 'Secure Boot: no disponible/desconocido (normal en una placa H61)  -> OK' 'Green' }
    $bl = Get-BitLockerSistema
    if ($bl -eq 1) { Say 'BitLocker parece ACTIVO en C:. Arrancar otro EFI puede pedir la clave de recuperacion: tenla a mano antes de seguir.' 'Yellow' }
    return $ok
}

function Estado-Usb([object]$Vol) {
    $root = $Vol.Letra + ':\'
    $dst  = Join-Path $root ('EFI\BOOT\' + $EfiNombre)
    $cfg  = Join-Path $root 'rebar.cfg'
    $log  = Join-Path $root 'rebar.log'
    if (Test-Path -LiteralPath $dst) {
        $h = Hash-Archivo $dst
        if ($h -eq $EfiHashOk) { Say ('  ' + $Vol.Letra + ': tiene ReBarLab instalado.') 'Green' }
        else { Say ('  ' + $Vol.Letra + ': tiene OTRO ' + $EfiNombre + ' (no es ReBarLab).') 'Yellow' }
    } else { Say ('  ' + $Vol.Letra + ': sin ReBarLab.') 'Gray' }
    if (Test-Path -LiteralPath $cfg) {
        $t = [IO.File]::ReadAllText($cfg)
        $mm = [regex]::Match($t, '(?im)^\s*mode\s*=\s*(\w+)')
        $ss = [regex]::Match($t, '(?im)^\s*size\s*=\s*(\d+)')
        Say ('      configuracion: modo=' + $mm.Groups[1].Value + ' size=' + $ss.Groups[1].Value) 'Gray'
    }
    if (Test-Path -LiteralPath $log) { Say '      hay un rebar.log (usa -Accion Log para verlo).' 'Gray' }
}

# ----------------------------------------------------------------------------
# Acciones
# ----------------------------------------------------------------------------
function Accion-Estado {
    Titulo 'Entorno'
    [void](Avisos-Entorno)
    Titulo 'USB disponibles'
    $c = @(Get-Candidatos)
    if ($c.Count -eq 0) { Say 'No hay USB con letra de unidad.' 'Yellow'; return }
    ($c | Format-Table Letra, Etiqueta, Formato, TamanoGB, LibreGB -AutoSize | Out-String).TrimEnd() | Write-Host
    foreach ($v in $c) {
        if ($v.Formato -notin @('FAT32', 'FAT')) { Say ('  ' + $v.Letra + ': formato ' + $v.Formato + ' -> el firmware UEFI solo lee FAT32. No sirve tal cual.') 'Yellow' }
        Estado-Usb $v
    }
    Titulo 'Archivo de ReBarLab'
    $src = Join-Path $AquiDir $EfiNombre
    if (Test-Path -LiteralPath $src) {
        $h = Hash-Archivo $src
        if ($h -eq $EfiHashOk) { Say ($EfiNombre + ' presente y con el hash esperado.') 'Green' } else { Say ($EfiNombre + ' presente pero con hash DISTINTO al entregado: ' + $h) 'Yellow' }
    } else { Say ('Falta ' + $EfiNombre + ' junto a este script.') 'Red' }
}

function Accion-Preparar {
    $src = Join-Path $AquiDir $EfiNombre
    if (-not (Test-Path -LiteralPath $src)) { Say ('Falta ' + $EfiNombre + ' junto a este script (' + $AquiDir + ').') 'Red'; return }
    $h = Hash-Archivo $src
    if ($h -ne $EfiHashOk) {
        Say ('El hash de ' + $EfiNombre + ' no coincide con el entregado:') 'Yellow'
        Say ('   esperado: ' + $EfiHashOk) 'Yellow'
        Say ('   actual:   ' + $h) 'Yellow'
        if (-not (Confirmar 'Puede estar corrupto o ser otra version. Continuar de todos modos?')) { return }
    }
    Titulo 'Comprobando el entorno'
    $entornoOk = Avisos-Entorno
    if (-not $entornoOk -and -not (Confirmar 'Hay un bloqueo seguro para el arranque desde USB. Preparar el USB igualmente?')) { return }

    Titulo 'Eligiendo el USB'
    $vol = Elegir-Volumen
    if (-not $vol) { return }
    if ($vol.Formato -notin @('FAT32', 'FAT')) {
        Say ('La unidad ' + $vol.Letra + ': esta en formato ' + $vol.Formato + '. El firmware UEFI solo lee FAT32.') 'Red'
        Say 'Este script NO formatea. Usa otro pendrive o formatealo tu mismo a FAT32 (ver LEEME.txt, seccion 1) y repite.' 'Yellow'
        return
    }
    $root    = $vol.Letra + ':\'
    $dirBoot = Join-Path $root 'EFI\BOOT'
    $dst     = Join-Path $dirBoot $EfiNombre
    $bak     = $dst + $SufijoOrig
    $cfgPath = Join-Path $root 'rebar.cfg'
    $logPath = Join-Path $root 'rebar.log'

    $codigo  = @{ '512MB' = 9; '1GB' = 10; '2GB' = 11; '4GB' = 12 }[$Tamano]
    $modoCfg = 'probe'
    if ($Modo -eq 'Aplicar') { $modoCfg = 'apply' }

    # Recomendacion: haber hecho antes un Probe con resultado VIABLE en este mismo USB.
    if ($Modo -eq 'Aplicar' -and -not $Force) {
        $probeVisto = $false
        if (Test-Path -LiteralPath $logPath) {
            try {
                $lt = [IO.File]::ReadAllText($logPath, [Text.Encoding]::UTF8)
                if ($lt -cmatch 'VIABLE\.') { $probeVisto = $true }
                elseif ($Reubicar -and $lt -match 'SI hay plan reubicando') { $probeVisto = $true }
            } catch { }
        }
        if (-not $probeVisto) {
            Say 'Aviso: en este USB no hay un rebar.log de una prueba (Probe) con plan VIABLE.' 'Yellow'
            Say 'Lo recomendado es hacer primero el Probe (solo lectura) y revisar su log.' 'Yellow'
            if (-not (Confirmar 'Preparar el modo APLICAR de todos modos?')) { return }
        }
    }

    Titulo 'Resumen'
    Say ('USB:        ' + $vol.Letra + ': "' + $vol.Etiqueta + '"  ' + $vol.Formato + '  ' + $vol.TamanoGB + ' GB') 'White'
    Say ('Modo:       ' + $Modo + $(if ($Modo -eq 'Probe') { '  (solo lectura: no cambia nada en la GPU)' } else { '  (HACE el cambio en este arranque)' })) 'White'
    Say ('Tamano BAR: ' + $Tamano + '  (codigo ' + $codigo + ')') 'White'
    if ($Reubicar) { Say 'Reubicar:   SI. Si no cabe en su sitio, BAR0 y BAR2 se mueven a un hueco libre; la imagen de arranque puede verse congelada o en negro unos segundos.' 'Yellow' }
    Say 'Se copiaran:  EFI\BOOT\BOOTx64.efi  y  rebar.cfg.  No se formatea ni se borra nada de tus datos.' 'Gray'
    if (-not (Confirmar 'Continuar')) { Say 'Cancelado.' 'Yellow'; return }

    try {
        if (Test-Path -LiteralPath $dst) {
            $hd = Hash-Archivo $dst
            if ($hd -ne $EfiHashOk -and $hd -ne $h) {
                if (Test-Path -LiteralPath $bak) {
                    Say 'Este USB ya tiene un cargador ajeno Y una copia de seguridad previa. No toco nada: usa otro USB.' 'Red'
                    return
                }
                Say 'Ya hay otro EFI\BOOT\BOOTx64.efi en el USB (por ejemplo un instalador).' 'Yellow'
                if (-not (Confirmar ('Lo guardo como ' + $EfiNombre + $SufijoOrig + ' (se restaura con -Accion Quitar)?'))) { return }
                Move-Item -LiteralPath $dst -Destination $bak -ErrorAction Stop
                Say '  Guardado el archivo original.' 'Gray'
            }
        }
        if (-not (Test-Path -LiteralPath $dirBoot)) { New-Item -ItemType Directory -Path $dirBoot -Force -ErrorAction Stop | Out-Null }
        Copy-Item -LiteralPath $src -Destination $dst -Force -ErrorAction Stop
        $hc = Hash-Archivo $dst
        if ($hc -ne $h) { Say 'La copia en el USB no coincide con el original (USB defectuoso?). Prueba con otro.' 'Red'; return }

        $lineas = New-Object System.Collections.Generic.List[string]
        $lineas.Add('# ReBarLab - generado por Preparar_USB_ReBAR.ps1 el ' + (Get-Date -Format 'yyyy-MM-dd HH:mm'))
        $lineas.Add('mode=' + $modoCfg)
        $lineas.Add('size=' + $codigo)
        $lineas.Add('maxsize=' + [Math]::Max(11, $codigo))
        $lineas.Add('chain=1')
        if ($Reubicar) { $lineas.Add('allowmove=1') } else { $lineas.Add('allowmove=0') }
        $lineas.Add('pause=' + $Pausa)
        $texto = ($lineas -join "`r`n") + "`r`n"
        [IO.File]::WriteAllText($cfgPath, $texto, (New-Object System.Text.ASCIIEncoding))
        if (Test-Path -LiteralPath $logPath) { Remove-Item -LiteralPath $logPath -Force -ErrorAction SilentlyContinue }
    } catch {
        Say ('Error al preparar el USB: ' + $_.Exception.Message) 'Red'
        return
    }

    Titulo 'Listo'
    Say ('USB ' + $vol.Letra + ': preparado en modo ' + $Modo + ', ' + $Tamano + '.') 'Green'
    Write-Host ''
    Say 'Que hacer ahora:' 'White'
    Say '  1. Deja el USB puesto y REINICIA el PC (reinicio normal, no apagado rapido).' 'Gray'
    Say '  2. Nada mas arrancar, pulsa la tecla del menu de arranque: F11, F12, F8, F9 o Esc segun la placa.' 'Gray'
    Say '  3. Elige la entrada del USB que diga "UEFI" (por ejemplo "UEFI: nombre del pendrive").' 'Gray'
    Say '     No cambies el orden de arranque permanente de la BIOS.' 'Gray'
    Say ('  4. Veras el informe de ReBarLab ' + $Pausa + ' segundos y despues arranca Windows solo.') 'Gray'
    Say '  5. Ya en Windows: ejecuta este script con -Accion Log (opcion del .bat) y envia el log.' 'Gray'
    if ($Modo -eq 'Aplicar') {
        Say '  6. Para comprobar: GPU-Z (Resizable BAR) o Ejecutar_ReBAR.bat opcion 1: BAR0 debe ser mayor de 256 MB.' 'Gray'
    }
    Write-Host ''
    Say 'Si el PC se queda colgado o la pantalla no da imagen: mantener pulsado el boton de encendido, quitar el USB y encender.' 'Yellow'
    Say 'Si aun asi no hay imagen: apagar con el interruptor de la fuente 30 segundos. No hay nada permanente.' 'Yellow'
}

function Accion-Log {
    $vol = Elegir-Volumen
    if (-not $vol) { return }
    $p = Join-Path ($vol.Letra + ':\') 'rebar.log'
    if (-not (Test-Path -LiteralPath $p)) {
        Say ('No hay rebar.log en ' + $vol.Letra + ':. Significa que el PC no arranco desde ese USB (arranco Windows directo).') 'Yellow'
        Say 'Reinicia, pulsa la tecla del menu de arranque y elige la entrada UEFI del USB.' 'Yellow'
        return
    }
    $txt = [IO.File]::ReadAllText($p, [Text.Encoding]::UTF8)
    Titulo 'rebar.log'
    Write-Host $txt
    $dest = Join-Path $OutDir ('ReBarLab_log_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.txt')
    try {
        [IO.File]::WriteAllText($dest, ($txt -replace "`r?`n", "`r`n"), (New-Object System.Text.UTF8Encoding($true)))
        Say ('Copia guardada en: ' + $dest) 'Green'
    } catch { Say ('No pude guardar la copia: ' + $_.Exception.Message) 'Yellow' }
    $res = [regex]::Matches($txt, '(?m)^\s*RESULTADO[^\r\n]*')
    if ($res.Count -gt 0) { Write-Host ''; Say ('Resultado: ' + $res[$res.Count - 1].Value.Trim()) 'Cyan' }
}

function Accion-Quitar {
    $vol = Elegir-Volumen
    if (-not $vol) { return }
    $root    = $vol.Letra + ':\'
    $dirBoot = Join-Path $root 'EFI\BOOT'
    $dst     = Join-Path $dirBoot $EfiNombre
    $bak     = $dst + $SufijoOrig
    $cfgPath = Join-Path $root 'rebar.cfg'
    $logPath = Join-Path $root 'rebar.log'

    if (Test-Path -LiteralPath $logPath) {
        try {
            $copia = Join-Path $OutDir ('ReBarLab_log_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.txt')
            Copy-Item -LiteralPath $logPath -Destination $copia -Force -ErrorAction Stop
            Say ('Antes de borrar, copie rebar.log a: ' + $copia) 'Gray'
        } catch { }
    }
    if (-not (Confirmar ('Quitar ReBarLab de ' + $vol.Letra + ': (EFI\BOOT\BOOTx64.efi, rebar.cfg, rebar.log)')) ) { Say 'Cancelado.' 'Yellow'; return }

    try {
        if (Test-Path -LiteralPath $dst) {
            $hd = Hash-Archivo $dst
            if ($hd -eq $EfiHashOk) { Remove-Item -LiteralPath $dst -Force -ErrorAction Stop; Say '  Borrado BOOTx64.efi de ReBarLab.' 'Gray' }
            elseif ((Test-Path -LiteralPath $bak)) { Say '  El BOOTx64.efi del USB no es el de ReBarLab: no lo toco.' 'Yellow' }
            else {
                Say '  El BOOTx64.efi del USB no coincide con el de ReBarLab.' 'Yellow'
                if (Confirmar '  Borrarlo igualmente?') { Remove-Item -LiteralPath $dst -Force -ErrorAction Stop }
            }
        }
        if ((Test-Path -LiteralPath $bak) -and -not (Test-Path -LiteralPath $dst)) {
            Move-Item -LiteralPath $bak -Destination $dst -ErrorAction Stop
            Say '  Restaurado el BOOTx64.efi original del USB.' 'Gray'
        }
        foreach ($f in @($cfgPath, $logPath)) { if (Test-Path -LiteralPath $f) { Remove-Item -LiteralPath $f -Force -ErrorAction Stop } }
        # Quitar carpetas vacias que creamos nosotros
        foreach ($d in @($dirBoot, (Join-Path $root 'EFI'))) {
            if ((Test-Path -LiteralPath $d) -and -not (Get-ChildItem -LiteralPath $d -Force -ErrorAction SilentlyContinue)) { Remove-Item -LiteralPath $d -Force -ErrorAction SilentlyContinue }
        }
    } catch {
        Say ('Error al limpiar el USB: ' + $_.Exception.Message) 'Red'
        return
    }
    Say ('USB ' + $vol.Letra + ': limpio.') 'Green'
}

# ----------------------------------------------------------------------------
# Principal
# ----------------------------------------------------------------------------
Write-Host ''
Write-Host 'ReBarLab - Resizable BAR sin flashear la BIOS (preparador de USB)' -ForegroundColor White
switch ($Accion) {
    'Estado'   { Accion-Estado }
    'Preparar' { Accion-Preparar }
    'Log'      { Accion-Log }
    'Quitar'   { Accion-Quitar }
}
Write-Host ''
