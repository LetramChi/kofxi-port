@echo off
rem Reproduce todas las repeticiones de la carpeta replays a toda velocidad y dice si alguna
rem ya no coincide con esta version del juego. El resultado queda en logs\verificacion-replays.txt.
cd /d "%~dp0"
echo Verificando las repeticiones de la carpeta replays (Esc la detiene)...
start "" /wait kofxi_boot.exe --verificar-replays
echo.
if exist logs\verificacion-replays.txt type logs\verificacion-replays.txt
echo.
pause
