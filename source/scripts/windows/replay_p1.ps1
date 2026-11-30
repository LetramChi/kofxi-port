# Replay de una sesión P1 grabada en Windows, sin ventana.
# Uso (desde la raíz del repo):
#   powershell -ExecutionPolicy Bypass -File scripts\windows\replay_p1.ps1 -RunDir artifacts\arcade-runs\win-p1-full-XXXX
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$RunDir,
    [string]$Binary = "build\recomp-win\games\kofxi\kofxi_boot.exe",
    [string]$Python = "python"
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Set-Location $Root
if (-not (Test-Path $RunDir)) { throw "No existe $RunDir" }
& $Python scripts\run_recomp_arcade.py --binary $Binary --replay $RunDir --headless
if ($LASTEXITCODE -ne 0) { throw "el replay falló (código $LASTEXITCODE)" }
