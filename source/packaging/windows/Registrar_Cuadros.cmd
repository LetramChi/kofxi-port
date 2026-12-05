@echo off
rem Abre el juego registrando los cuadros de los dos personajes (investigacion del medidor de cuadros).
rem Solo funciona sin red: en tu pelea contra la CPU o contra otra persona en el mismo PC, y al ver
rem una repeticion. Los archivos quedan en logs\cuadros (un CSV cuadro a cuadro y un resumen de golpes).
cd /d "%~dp0"
echo Registro de cuadros encendido. Juega una pelea y cierra el juego al terminar.
start "" /wait kofxi_boot.exe --registrar-cuadros
echo.
echo Archivos en la carpeta logs\cuadros:
dir /b logs\cuadros 2>nul
echo.
pause