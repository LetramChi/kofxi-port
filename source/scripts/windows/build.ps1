# Compila kofxi_boot para Windows x86-64 (MSVC + Ninja) con el preset del repo.
# Ejecutar desde cualquier carpeta (PowerShell):
#   powershell -ExecutionPolicy Bypass -File scripts\windows\build.ps1
# Salida: build\recomp-win\games\kofxi\kofxi_boot.exe (ruta distinta de la del Mac)
[CmdletBinding()]
param([string]$Python = "python")
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
Set-Location $Root

$Payload = "recomp\games\kofxi\extracted\kofxi_payload.bin"
if (-not (Test-Path $Payload)) {
    if (-not (Test-Path "decrypted\ax3201p01.fmem1.dec")) {
        throw "Falta decrypted\ax3201p01.fmem1.dec: el ROM local no está en el repo."
    }
    & $Python recomp\scripts\extract_payload.py
    if ($LASTEXITCODE -ne 0) { throw "extract_payload.py falló" }
}

# CMakePresets.json vive en recomp/, así que los comandos de cmake se lanzan desde ahí.
Push-Location recomp
try {
    cmake --preset windows-x86_64-msvc-release
    if ($LASTEXITCODE -ne 0) { throw "la configuración de CMake falló" }
    cmake --build --preset windows-x86_64-msvc-release --target kofxi_boot
    if ($LASTEXITCODE -ne 0) { throw "la compilación falló" }
} finally {
    Pop-Location
}

$Boot = "build\recomp-win\games\kofxi\kofxi_boot.exe"
if (Test-Path $Boot) { Write-Host "OK: $Boot" } else { throw "compiló pero no está $Boot" }
