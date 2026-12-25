<#
.SYNOPSIS
  Diagnostico del arranque con ReBarLab aplicado, para cuando la pantalla se queda congelada.
.DESCRIPTION
  Como no se puede ver nada en pantalla durante la prueba, este script deja dos tareas
  programadas de UN SOLO USO que trabajan solas en el proximo arranque:
   - al arrancar Windows (como SISTEMA): cada 30 s durante 5 minutos anota el estado de la GPU,
     que direcciones de memoria le dio Windows (y de que tamano), drivers cargados, procesos
     de sesion y errores del sistema;
   - al iniciar sesion: hace capturas de pantalla (para ver si Windows dibuja el escritorio
     aunque el monitor no lo muestre).
  Despues se desactivan solas (siguientes arranques: no hacen nada).

  Acciones:
   Instalar  Prepara las tareas (pide permisos de administrador).
   Leer      Junta lo que dejaron en un .zip en el Escritorio.
   Quitar    Borra las tareas y sus archivos de trabajo.
#>
[CmdletBinding()]
param(
    [ValidateSet('Instalar', 'Leer', 'Quitar')]
    [string]$Accion = 'Leer',
    [switch]$Elevado
)

$ErrorActionPreference = 'Continue'
$dir = 'C:\ProgramData\ReBarDiag'
$tBoot = 'ReBarDiag_Arranque'
$tLogon = 'ReBarDiag_Sesion'

function EsAdmin {
    return ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
}
function Say([string]$m, [string]$c = 'White') { Write-Host $m -ForegroundColor $c }

if ($Accion -ne 'Leer' -and -not (EsAdmin)) {
    Say 'Se necesitan permisos de administrador. Se abrira una ventana nueva (acepta el aviso de Windows)...' 'Yellow'
    Start-Process -FilePath 'powershell.exe' -Verb RunAs -ArgumentList ('-NoProfile -ExecutionPolicy Bypass -File "' + $PSCommandPath + '" -Accion ' + $Accion + ' -Elevado')
    return
}

# ---------------------------------------------------------------------------------------------
# Script que corre como SISTEMA en el arranque
# ---------------------------------------------------------------------------------------------
$bootScript = @'
$dir = 'C:\ProgramData\ReBarDiag'
$arm = Join-Path $dir 'ARM_BOOT'
if (-not (Test-Path $arm)) { return }
Remove-Item $arm -Force -ErrorAction SilentlyContinue
$out = Join-Path $dir ('boot_' + (Get-Date -Format 'yyyyMMdd_HHmmss') + '.txt')

function W([string]$s) { Add-Content -Path $out -Value $s -Encoding UTF8 }
function Hex($v) { if ($null -eq $v) { return '?' } try { return ('0x{0:X}' -f [uint64]$v) } catch { return [string]$v } }
function L1($m, [int]$max) {
    if (-not $m) { return '' }
    $l = ($m -split '[\r\n]+')[0]
    if ($l.Length -gt $max) { $l = $l.Substring(0, $max) + '...' }
    return $l
}

function Snap([int]$n) {
    W ''
    W ('##### muestra ' + $n + '   hora ' + (Get-Date -Format 'HH:mm:ss'))
    try {
        $os = Get-CimInstance Win32_OperatingSystem
        W ('Segundos desde el arranque de Windows: ' + [int](((Get-Date) - $os.LastBootUpTime).TotalSeconds))
    } catch { W ('  (os: ' + $_.Exception.Message + ')') }

    try {
        foreach ($v in @(Get-CimInstance Win32_VideoController)) {
            W ('Video: ' + $v.Name + '   Estado=' + $v.Status + '   ' + $v.CurrentHorizontalResolution + 'x' + $v.CurrentVerticalResolution + '   Driver=' + $v.DriverVersion)
        }
        foreach ($p in @(Get-CimInstance Win32_PnPEntity | Where-Object { $_.DeviceID -like 'PCI\VEN_1002*' })) {
            W ('PnP: ' + $p.Name + '   Estado=' + $p.Status + '   CodigoProblema=' + $p.ConfigManagerErrorCode)
        }
    } catch { W ('  (video: ' + $_.Exception.Message + ')') }

    try {
        $fin = @{}
        $todos = @(Get-CimInstance Win32_DeviceMemoryAddress)
        foreach ($m in $todos) { $fin[[string]$m.StartingAddress] = $m.EndingAddress }
        W 'Recursos de memoria de la GPU (1002:67DF) segun Windows:'
        $n1 = 0
        foreach ($a in @(Get-CimInstance Win32_PNPAllocatedResource)) {
            $dep = $a.Dependent
            if ($dep -and $dep.DeviceID -like 'PCI\VEN_1002&DEV_67DF*') {
                $ant = $a.Antecedent
                $cn = $ant.CimClass.CimClassName
                if ($cn -eq 'Win32_DeviceMemoryAddress') {
                    $s = [uint64]$ant.StartingAddress
                    $e = $fin[[string]$s]
                    $tam = ''
                    if ($null -ne $e) { $tam = '   tamano=' + [math]::Round((([uint64]$e - $s + 1) / 1MB), 2) + ' MB' }
                    W ('   memoria ' + (Hex $s) + ' - ' + (Hex $e) + $tam)
                    $n1++
                }
            }
        }
        if (-not $n1) { W '   (ninguno asociado)' }
        W 'Todos los rangos de memoria sobre 4 GB:'
        foreach ($m in @($todos | Where-Object { $_.StartingAddress -ge 4294967296 } | Sort-Object StartingAddress)) {
            W ('   ' + (Hex $m.StartingAddress) + ' - ' + (Hex $m.EndingAddress))
        }
    } catch { W ('  (recursos: ' + $_.Exception.Message + ')') }

    try {
        foreach ($d in @(Get-CimInstance Win32_SystemDriver | Where-Object { $_.Name -match 'amdkmdag|amdkmpfd|BasicDisplay|BasicRender|dxgkrnl|amdgpio' })) {
            W ('Driver: ' + $d.Name + '   Estado=' + $d.State + '   Iniciado=' + $d.Started)
        }
        foreach ($p in @(Get-Process -Name explorer, LogonUI, dwm, winlogon -ErrorAction SilentlyContinue)) {
            W ('Proceso: ' + $p.ProcessName + '   PID=' + $p.Id + '   Sesion=' + $p.SessionId)
        }
    } catch { W ('  (drivers: ' + $_.Exception.Message + ')') }

    if ($n -eq 1 -or $n -eq 5 -or $n -eq 10) {
        try {
            $desde = (Get-Date).AddMinutes(-12)
            W 'Eventos del sistema (errores/avisos, ultimos 12 min):'
            $ev = Get-WinEvent -FilterHashtable @{ LogName = 'System'; StartTime = $desde; Level = 1, 2, 3 } -ErrorAction SilentlyContinue | Sort-Object TimeCreated | Select-Object -Last 25
            foreach ($e in $ev) { W ('   ' + $e.TimeCreated.ToString('HH:mm:ss') + '  Id=' + $e.Id + '  ' + $e.ProviderName + '  ' + (L1 $e.Message 160)) }
            W 'Eventos de video/PnP/hardware (cualquier nivel):'
            $prov = 'Display', 'amdkmdag', 'amdkmdap', 'Microsoft-Windows-DxgKrnl', 'Microsoft-Windows-WHEA-Logger', 'Microsoft-Windows-Kernel-PnP'
            $ev2 = Get-WinEvent -FilterHashtable @{ LogName = 'System'; StartTime = $desde; ProviderName = $prov } -ErrorAction SilentlyContinue |
                   Where-Object { $_.ProviderName -ne 'Microsoft-Windows-Kernel-PnP' -or $_.Id -in 219, 411, 441 } | Sort-Object TimeCreated | Select-Object -Last 25
            foreach ($e in $ev2) { W ('   ' + $e.TimeCreated.ToString('HH:mm:ss') + '  Id=' + $e.Id + '  ' + $e.ProviderName + '  ' + (L1 $e.Message 160)) }
        } catch { W ('  (eventos: ' + $_.Exception.Message + ')') }
    }
}

W 'ReBar - diagnostico de arranque (tarea del sistema)'
W ('Inicio de la tarea: ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss'))
for ($i = 1; $i -le 10; $i++) {
    try { Snap $i } catch { W ('  (error en muestra ' + $i + ': ' + $_.Exception.Message + ')') }
    if ($i -lt 10) { Start-Sleep -Seconds 30 }
}
W ''
W 'Fin.'
'@

# ---------------------------------------------------------------------------------------------
# Script que corre al iniciar sesion (capturas de pantalla)
# ---------------------------------------------------------------------------------------------
$logonScript = @'
$dir = 'C:\ProgramData\ReBarDiag'
$arm = Join-Path $dir 'ARM_LOGON'
if (-not (Test-Path $arm)) { return }
Remove-Item $arm -Force -ErrorAction SilentlyContinue
$stamp = Get-Date -Format 'yyyyMMdd_HHmmss'
$log = Join-Path $dir ('sesion_' + $stamp + '.txt')
function W([string]$s) { Add-Content -Path $log -Value $s -Encoding UTF8 }

W 'ReBar - diagnostico de sesion (capturas de pantalla)'
W ('Inicio de sesion detectado: ' + (Get-Date -Format 'yyyy-MM-dd HH:mm:ss') + '   usuario=' + $env:USERNAME)
try { Add-Type -AssemblyName System.Windows.Forms, System.Drawing } catch { W ('No se pudo cargar System.Drawing: ' + $_.Exception.Message); return }

function Captura([string]$ruta) {
    $v = [System.Windows.Forms.SystemInformation]::VirtualScreen
    $bmp = New-Object System.Drawing.Bitmap($v.Width, $v.Height)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($v.Left, $v.Top, 0, 0, $bmp.Size)
    $g.Dispose()
    $suma = 0.0; $cuenta = 0
    for ($y = 5; $y -lt $bmp.Height; $y += [math]::Max(1, [int]($bmp.Height / 12))) {
        for ($x = 5; $x -lt $bmp.Width; $x += [math]::Max(1, [int]($bmp.Width / 12))) {
            $c = $bmp.GetPixel($x, $y)
            $suma += ($c.R + $c.G + $c.B) / 3.0
            $cuenta++
        }
    }
    $bmp.Save($ruta, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    $media = 0
    if ($cuenta) { $media = [math]::Round($suma / $cuenta, 1) }
    return ($v.Width.ToString() + 'x' + $v.Height.ToString() + '  brillo medio=' + $media + ' (0=negro, 255=blanco)')
}

$t = 0
$k = 0
foreach ($objetivo in 15, 45, 90) {
    Start-Sleep -Seconds ($objetivo - $t)
    $t = $objetivo
    $k++
    $png = Join-Path $dir ('pantalla_' + $stamp + '_' + $k + '.png')
    try { W ('Captura ' + $k + ' (a los ' + $objetivo + ' s): ' + (Captura $png)) } catch { W ('Captura ' + $k + ' fallo: ' + $_.Exception.Message) }
    try { W ('   procesos de sesion: ' + ((Get-Process -Name explorer, dwm -ErrorAction SilentlyContinue | ForEach-Object { $_.ProcessName + ':' + $_.Id }) -join ', ')) } catch { }
}
W 'Fin.'
'@

# ---------------------------------------------------------------------------------------------
switch ($Accion) {

    'Instalar' {
        Say ''
        Say '=== Preparando el diagnostico de arranque ===' 'Cyan'
        New-Item -ItemType Directory -Path $dir -Force | Out-Null
        & icacls.exe $dir /grant '*S-1-5-32-545:(OI)(CI)M' | Out-Null
        [IO.File]::WriteAllText((Join-Path $dir 'Boot.ps1'), $bootScript, (New-Object System.Text.ASCIIEncoding))
        [IO.File]::WriteAllText((Join-Path $dir 'Logon.ps1'), $logonScript, (New-Object System.Text.ASCIIEncoding))
        Set-Content -Path (Join-Path $dir 'ARM_BOOT') -Value 'x' -Encoding ASCII
        Set-Content -Path (Join-Path $dir 'ARM_LOGON') -Value 'x' -Encoding ASCII

        $usuario = [Security.Principal.WindowsIdentity]::GetCurrent().Name
        try {
            $a1 = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument ('-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File "' + (Join-Path $dir 'Boot.ps1') + '"')
            $s1 = New-ScheduledTaskTrigger -AtStartup
            $p1 = New-ScheduledTaskPrincipal -UserId 'SYSTEM' -LogonType ServiceAccount -RunLevel Highest
            $c1 = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit (New-TimeSpan -Minutes 15)
            Register-ScheduledTask -TaskName $tBoot -Action $a1 -Trigger $s1 -Principal $p1 -Settings $c1 -Force | Out-Null

            $a2 = New-ScheduledTaskAction -Execute 'powershell.exe' -Argument ('-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File "' + (Join-Path $dir 'Logon.ps1') + '"')
            $s2 = New-ScheduledTaskTrigger -AtLogOn -User $usuario
            $p2 = New-ScheduledTaskPrincipal -UserId $usuario -LogonType Interactive -RunLevel Limited
            $c2 = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit (New-TimeSpan -Minutes 10)
            Register-ScheduledTask -TaskName $tLogon -Action $a2 -Trigger $s2 -Principal $p2 -Settings $c2 -Force | Out-Null
        } catch {
            Say ('No se pudieron crear las tareas: ' + $_.Exception.Message) 'Red'
            if ($Elevado) { Read-Host 'Pulsa Enter para cerrar' }
            return
        }
        Say ''
        Say 'LISTO. Las tareas quedaron preparadas (se ejecutan UNA sola vez).' 'Green'
        Say ''
        Say 'AHORA:' 'Yellow'
        Say '  1. Reinicia con el USB de ReBarLab puesto (el mismo de antes, modo aplicar) y arranca desde el USB.'
        Say '  2. Aunque la pantalla se quede congelada, ESPERA 3 MINUTOS sin tocar nada.'
        Say '  3. Pasados los 3 minutos, apaga manteniendo pulsado el boton de encendido.'
        Say '  4. Quita el USB y enciende normalmente.'
        Say '  5. Ejecuta Ejecutar_Diagnostico_Arranque.bat > opcion 2 (Leer) y guarda el .zip del Escritorio para compartirlo si pides ayuda.'
        if ($Elevado) { Say ''; Read-Host 'Pulsa Enter para cerrar' }
    }

    'Leer' {
        Say ''
        Say '=== Recogiendo resultados ===' 'Cyan'
        if (-not (Test-Path $dir)) { Say 'No hay nada que leer (el diagnostico no se preparo).' 'Yellow'; return }
        $escritorio = [Environment]::GetFolderPath('Desktop')
        if (-not $escritorio -or -not (Test-Path $escritorio)) { $escritorio = $env:USERPROFILE }
        $dest = Join-Path $escritorio 'ReBarDiag_Resultado'
        if (Test-Path $dest) { Remove-Item $dest -Recurse -Force -ErrorAction SilentlyContinue }
        New-Item -ItemType Directory -Path $dest -Force | Out-Null
        $n = 0
        foreach ($f in @(Get-ChildItem $dir -File -ErrorAction SilentlyContinue | Where-Object { $_.Extension -in '.txt', '.png' })) {
            Copy-Item $f.FullName $dest -Force
            $n++
            Say ('  ' + $f.Name + '  (' + $f.Length + ' bytes)')
        }
        if (-not $n) {
            Say 'No hay resultados todavia: las tareas no llegaron a ejecutarse (o aun no reiniciaste con el USB).' 'Yellow'
            if (Test-Path (Join-Path $dir 'ARM_BOOT')) { Say '  La tarea de arranque sigue armada: falta reiniciar.' 'Yellow' }
            return
        }
        $zip = $dest + '.zip'
        try {
            if (Test-Path $zip) { Remove-Item $zip -Force }
            Compress-Archive -Path (Join-Path $dest '*') -DestinationPath $zip -Force
            Say ''
            Say ('LISTO. Comparte este archivo si pides ayuda: ' + $zip) 'Green'
        } catch {
            Say ('No se pudo crear el .zip (' + $_.Exception.Message + '). Envia los archivos de la carpeta: ' + $dest) 'Yellow'
        }
    }

    'Quitar' {
        Say ''
        Say '=== Quitando el diagnostico de arranque ===' 'Cyan'
        foreach ($t in $tBoot, $tLogon) {
            try { Unregister-ScheduledTask -TaskName $t -Confirm:$false -ErrorAction Stop; Say ('  Tarea eliminada: ' + $t) } catch { Say ('  (la tarea ' + $t + ' no existia)') }
        }
        foreach ($f in 'Boot.ps1', 'Logon.ps1', 'ARM_BOOT', 'ARM_LOGON') {
            Remove-Item (Join-Path $dir $f) -Force -ErrorAction SilentlyContinue
        }
        Say 'LISTO. Los resultados ya recogidos (si los hay) no se tocan.' 'Green'
        if ($Elevado) { Say ''; Read-Host 'Pulsa Enter para cerrar' }
    }
}
