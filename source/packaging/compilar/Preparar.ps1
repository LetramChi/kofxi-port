# Prepara tu ROM y compila kofxi_boot.exe en este PC, solo con las herramientas de la carpeta tools.
# Uso: doble clic en Preparar.cmd, o  .\Preparar.ps1 [ruta\a\kofxi.zip]
# -SoloComprobar: sin ROM, compila lo que no depende del juego (lo usa GitHub para probar el kit).
param([string]$Rom = "", [switch]$SoloComprobar)
$ErrorActionPreference = "Stop"
if ($Rom) { $Rom = (Resolve-Path $Rom).Path }
Set-Location $PSScriptRoot
$tools = Join-Path $PSScriptRoot "tools"
$env:PATH = "$tools\llvm-mingw\bin;$tools\cmake\bin;$tools\ninja;$tools\glslc;$env:PATH"

function Ejecutar($programa, [string[]]$argumentos) {
    & $programa @argumentos
    if ($LASTEXITCODE -ne 0) { throw "Fallo $programa (codigo $LASTEXITCODE)." }
}

if (-not $SoloComprobar) {
    Write-Host "1/3  Preparando los datos desde tu ROM..." -ForegroundColor Yellow
    if ($Rom) { Ejecutar ".\kofxi_preparar.exe" @($Rom) } else { Ejecutar ".\kofxi_preparar.exe" @() }
    New-Item -ItemType Directory -Force "source\recomp\games\kofxi\extracted" | Out-Null
    Copy-Item "config\extracted\kofxi_payload.bin" "source\recomp\games\kofxi\extracted\" -Force
}

Write-Host "2/3  Compilando (tarda varios minutos)..." -ForegroundColor Yellow
$tc = $tools.Replace("\", "/")
$build = "build"
Ejecutar "cmake" @("-S", "source\recomp", "-B", $build, "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Release",
    "-DCMAKE_C_COMPILER=$tc/llvm-mingw/bin/x86_64-w64-mingw32-clang.exe",
    "-DCMAKE_CXX_COMPILER=$tc/llvm-mingw/bin/x86_64-w64-mingw32-clang++.exe",
    "-DCMAKE_RC_COMPILER=$tc/llvm-mingw/bin/x86_64-w64-mingw32-windres.exe",
    "-DDREAM_RENDERER=ON", "-DDREAM_DEV_INTERPRETER=ON", "-DDREAM_BUILD_TESTS=OFF", "-DDREAM_WERROR=OFF",
    "-DBUILD_LTO=OFF", "-DCMAKE_EXE_LINKER_FLAGS=-Wl,--stack,16777216 -ldbghelp",
    "-DPython3_EXECUTABLE=$tc/python/python.exe",
    "-DSDL3_DIR=$tc/SDL3/x86_64-w64-mingw32/lib/cmake/SDL3",
    "-DVulkan_INCLUDE_DIR=$tc/vk/include", "-DVulkan_LIBRARY=$tc/vk/lib/libvulkan-1.dll.a",
    "-DDREAM_GLSLC=$tc/glslc/glslc.exe")
if ($SoloComprobar) {
    Ejecutar "cmake" @("--build", $build, "--target", "kofxi_boot_check", "dream_render_vk")
    Write-Host "El kit compila." -ForegroundColor Green
    exit 0
}
Ejecutar "cmake" @("--build", $build, "--target", "kofxi_boot")

Write-Host "3/3  Copiando el juego..." -ForegroundColor Yellow
Copy-Item "$build\games\kofxi\kofxi_boot.exe" . -Force
Write-Host "Listo: abre kofxi_boot.exe" -ForegroundColor Green
