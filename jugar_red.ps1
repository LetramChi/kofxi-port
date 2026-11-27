# Jugar en red entre dos PCs de la misma red de casa (beta). Es lo mismo que F2 -> NETPLAY, pero
# muestra en la consola los mensajes de conexion. Cada sesion deja su registro en logs\red\ con fecha
# y hora, que no se borra al volver a abrir el juego (sirve para revisar desincronizaciones).
#   Anfitrion (jugador 1):  powershell -ExecutionPolicy Bypass -File .\jugar_red.ps1 -Anfitrion
#   Invitado  (jugador 2):  powershell -ExecutionPolicy Bypass -File .\jugar_red.ps1 -Invitado 192.168.1.20
# Opcional: -Retraso 2 (cuadros de retraso de entrada), -Ventana 6 (rollback maximo, lo decide el
# anfitrion), -Puerto 7000.
# Los dos juegos se saludan, el invitado recibe las partidas guardadas del anfitrion (las suyas no se
# tocan), y cada lado arranca solo hasta la seleccion de personajes en modo versus. Cada jugador usa
# los controles de jugador 1 de su propio PC. Los trucos quedan desactivados en red.
# El menu F2 no pausa en red: el juego sigue y tus controles quedan sueltos mientras esta abierto.
param([switch]$Anfitrion, [string]$Invitado = "", [int]$Puerto = 7000, [int]$Retraso = 2, [int]$Ventana = 6)
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot
$exe = "kofxi_boot.exe"
if (-not $Anfitrion -and -not $Invitado) { throw "Indica -Anfitrion o -Invitado <IP del anfitrion>." }
if (-not (Test-Path $exe)) { throw "Falta $exe en esta carpeta." }
$out = "logs\red"
New-Item -ItemType Directory -Force $out | Out-Null
if ($Anfitrion) {
    $ips = Get-NetIPAddress -AddressFamily IPv4 -ErrorAction SilentlyContinue | Where-Object { $_.IPAddress -notlike "127.*" -and $_.IPAddress -notlike "169.254.*" } | ForEach-Object { $_.IPAddress }
    Write-Host ""
    Write-Host ("ANFITRION. IP de este PC: " + ($ips -join "  o  ")) -ForegroundColor Yellow
    Write-Host "En el otro PC:  .\jugar_red.ps1 -Invitado <IP>" -ForegroundColor Yellow
    Write-Host ""
    $env:KOFXI_NET = "host,port=$Puerto,delay=$Retraso,window=$Ventana"
} else {
    $env:KOFXI_NET = "join=$($Invitado):$Puerto,port=$Puerto,delay=$Retraso"
}
Remove-Item Env:KOFXI_NET_SIM -ErrorAction SilentlyContinue
$stamp = Get-Date -Format "yyyyMMdd-HHmmss"
$err = "$out\sesion-$stamp-err.log"
$p = Start-Process -FilePath ".\$exe" -PassThru -RedirectStandardError $err -RedirectStandardOutput "$out\sesion-$stamp-out.log" -ArgumentList @("--report", "$out\sesion-$stamp.log")
$visto = 0
while (-not $p.HasExited) {
    Start-Sleep -Milliseconds 500
    $lineas = @(Get-Content $err -ErrorAction SilentlyContinue | Where-Object { $_ -like "kofxi sala*" -or $_ -like "kofxi red:*" })
    for ($i = $visto; $i -lt $lineas.Count; $i++) { Write-Host ("  " + $lineas[$i]) }
    $visto = $lineas.Count
}
$lineas = @(Get-Content $err -ErrorAction SilentlyContinue | Where-Object { $_ -like "kofxi sala*" -or $_ -like "kofxi red:*" })
for ($i = $visto; $i -lt $lineas.Count; $i++) { Write-Host ("  " + $lineas[$i]) }
Remove-Item Env:KOFXI_NET -ErrorAction SilentlyContinue
$des = @(Get-Content $err -ErrorAction SilentlyContinue | Where-Object { $_ -like "*DESINCRONIZACION*" })
if ($des.Count -gt 0) { Write-Host "ATENCION: hubo desincronizacion:" -ForegroundColor Red; $des | ForEach-Object { Write-Host "  $_" -ForegroundColor Red } }
Write-Host "Sesion terminada (codigo $($p.ExitCode)). Registro: $err"
