@echo off
setlocal EnableExtensions
pushd "%~dp0" || exit /b 1
where py.exe >nul 2>&1
if errorlevel 1 goto python
set "PYEXE=py -3"
goto ejecutar
:python
where python.exe >nul 2>&1
if errorlevel 1 goto falta
set "PYEXE=python"
:ejecutar
if "%~1"=="" goto buscar
%PYEXE% "tools\prepare.py" --roms "%~f1"
goto resultado
:buscar
%PYEXE% "tools\prepare.py"
:resultado
if errorlevel 1 goto error
echo Preparacion completada. Abre kofxi_boot.exe en la raiz del juego.
echo Para jugar, conserva data y config. En saves se guarda el progreso.
popd
exit /b 0
:falta
echo Para preparar el juego hace falta Python 3.11 o posterior.
:error
pause
popd
exit /b 1
