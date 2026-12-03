# Repite SIN RED una sesion grabada (logs\red\sesion-<fecha>-j1.inputs o -j2.inputs) y calcula su huella.
# Sirve para encontrar la causa de una desincronizacion: la misma grabacion repetida en los dos PCs
# debe dar la misma huella. Usa las partidas guardadas de la ultima sesion (carpeta saves_red).
# Se ejecuta desde la raiz del juego:
#   powershell -ExecutionPolicy Bypass -File .\diagnostics\repetir_sesion.ps1 -Entradas logs\red\sesion-AAAAMMDD-HHMMSS-j1.inputs
# (cambia AAAAMMDD-HHMMSS por la fecha y hora del nombre real; "dir logs\red\*.inputs" los lista)
# -Cuadros N: cuantos cuadros de la sesion repetir. Sin -Cuadros: hasta 600 cuadros despues de la
# desincronizacion que anota el .log de la sesion, o 4000 si no hubo.
# Tambien escribe el rastro de la repeticion (<entradas>-repeticion.trace) para compararlo con el
# rastro de la sesion en red.
param([Parameter(Mandatory = $true)][string]$Entradas, [int]$Cuadros = 0)
$ErrorActionPreference = "Stop"
Set-Location (Split-Path -Parent $PSScriptRoot)
$exe = "kofxi_boot.exe"
if (-not (Test-Path $exe)) { throw "Falta $exe en esta carpeta." }
if (-not (Test-Path $Entradas)) { throw "No existe $Entradas" }
if (-not (Test-Path "saves_red")) { throw "Falta la carpeta saves_red (se crea al jugar en red)." }
$out = "logs\red"
New-Item -ItemType Directory -Force $out | Out-Null
$nombre = [IO.Path]::GetFileNameWithoutExtension($Entradas)
if ($Cuadros -le 0) {
    $Cuadros = 4000
    $log = [IO.Path]::ChangeExtension($Entradas, ".log")
    if (Test-Path $log) {
        $m = Select-String -Path $log -Pattern "DESINCRONIZACION en el cuadro (\d+)" | Select-Object -First 1
        if ($m) { $Cuadros = [int]$m.Matches[0].Groups[1].Value + 600 }
    }
}
$cuadros = [Math]::Min($Cuadros, @(Get-Content $Entradas | Where-Object { $_ -notlike "#*" }).Count)
$max = [int](3300 + $cuadros * 1.05 + 120)
"scale=1`nfilter=sharp`ntextures=bilinear`npresent=immediate`nfps=off`nvolume=0`ngpu=auto" | Set-Content "$out\ajustes-repeticion.txt" -Encoding ASCII
$env:KOFXI_NET = "solo,prefix,replay=$Entradas"
$env:KOFXI_SAVE_DIR = "saves_red"
$env:KOFXI_IDLE_HASH = "$out\huella-$nombre-$env:COMPUTERNAME.txt"
$env:KOFXI_IDLE_HASH_EVERY = "1"
$env:KOFXI_HASH_NO_DSP_RING = "1"
$flash = @()
if (Test-Path "saves_red\console.bin") { $flash = @("--flash", "saves_red\console.bin") }
Write-Host "Repitiendo $cuadros cuadros de $Entradas sin red ..."
$p = Start-Process -FilePath ".\$exe" -PassThru -RedirectStandardError "$out\repeticion-err.log" -RedirectStandardOutput "$out\repeticion-out.log" `
    -ArgumentList (@("--unthrottled", "--present-mode", "immediate", "--no-audio", "--settings", "$out\ajustes-repeticion.txt", "--max-frames", "$max") + $flash + @("--report", "$out\repeticion.log"))
$p.WaitForExit()
foreach ($v in "KOFXI_NET", "KOFXI_SAVE_DIR", "KOFXI_IDLE_HASH", "KOFXI_IDLE_HASH_EVERY", "KOFXI_HASH_NO_DSP_RING") { Remove-Item "Env:$v" -ErrorAction SilentlyContinue }
$h = "$out\huella-$nombre-$env:COMPUTERNAME.txt"
if (Test-Path $h) {
    $l = @(Get-Content $h)
    $sha = (Get-FileHash $h -Algorithm SHA256).Hash.Substring(0, 16)
    Write-Host "Huella de la repeticion: $($l.Count) lineas, ultima: $($l[$l.Count - 1]) | sha $sha" -ForegroundColor Yellow
    $t = [IO.Path]::ChangeExtension($Entradas, $null).TrimEnd('.') + "-repeticion.trace"
    Write-Host "Envia $h y $t"
} else { Write-Warning "No se genero la huella (ver $out\repeticion-err.log)" }
