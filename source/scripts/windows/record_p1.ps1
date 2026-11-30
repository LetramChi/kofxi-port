# Grabación P1 en Windows (equivalente a `make recomp-arcade-record-p1` del Mac).
# Ejecutar desde la raíz del repo:
#   powershell -ExecutionPolicy Bypass -File scripts\windows\record_p1.ps1
#   powershell -ExecutionPolicy Bypass -File scripts\windows\record_p1.ps1 -Cheats "time10,cpustop"
# Requiere a una persona: insertar la moneda y jugar el primer combate hasta la pantalla de resultado.
[CmdletBinding()]
param(
    [string]$Cheats = "time10,cpustop",
    [string]$Binary = "build\recomp-win\games\kofxi\kofxi_boot.exe",
    [int]$MaxFrames = 48000,
    [int]$HashEvery = 1,
    [string]$Python = "python"
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Set-Location $Root
if (-not (Test-Path $Binary)) { throw "No existe $Binary. Ejecuta scripts\windows\build.ps1 primero." }
if ($HashEvery -lt 1) { throw "-HashEvery debe ser al menos 1." }

$Stamp = Get-Date -Format "yyyyMMddTHHmmss"
$Run = "artifacts\arcade-runs\win-p1-full-$Stamp-$([guid]::NewGuid().ToString('N').Substring(0,6))"
# run_recomp_arcade.py creates the output directory with exist_ok=False; don't
# pre-create it here. The suffix also prevents collisions between launches in
# the same second without ever reusing an old capture.
Write-Host "Grabación P1: $Run"
Write-Host "Cheats: $Cheats"
Write-Host "Hash cada $HashEvery frames"

# Mismas variables que el target del Mac.
$env:KOFXI_CHEATS = $Cheats
$env:KOFXI_STATE_HASH = "$Run\state-hash.txt"
$env:KOFXI_STATE_HASH_EVERY = "$HashEvery"
$env:KOFXI_STATE_HASH_FROM = "0"

& $Python scripts\run_recomp_arcade.py --binary $Binary --record --require-credit-events --out $Run --max-frames $MaxFrames
if ($LASTEXITCODE -ne 0) { throw "la grabación falló (código $LASTEXITCODE). Revisa $Run" }

Write-Host "Ancla de crédito:"
& $Python scripts\check_arcade_expected.py --print-credit-anchor --run $Run
Write-Host "Sesión lista en: $Run (no se commitea; ver scripts\windows\README.md)"
