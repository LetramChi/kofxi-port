@echo off
setlocal
cd /d "%~dp0"
title Publicar kofxi-match en Cloudflare

rem Node.js portable (zip): se busca una carpeta node-*-win-x64 aqui o en la carpeta de arriba.
where node >nul 2>nul
if errorlevel 1 (
  for /d %%D in ("%~dp0node-*-win-x64" "%~dp0..\node-*-win-x64") do if exist "%%~fD\node.exe" set "PATH=%%~fD;%PATH%"
)
where node >nul 2>nul
if errorlevel 1 (
  echo No se encontro Node.js. Instala Node.js o pon la carpeta node-...-win-x64 junto a este archivo.
  pause
  exit /b 1
)

echo [1/3] Instalando herramientas de Cloudflare (solo la primera vez tarda)...
call npm install --no-fund --no-audit
if errorlevel 1 goto fail

echo.
echo [2/3] Iniciando sesion en Cloudflare. Se abrira el navegador: entra con tu cuenta y pulsa "Allow".
call npx wrangler whoami | find /i "You are logged in" >nul
if errorlevel 1 (
  call npx wrangler login
  if errorlevel 1 goto fail
)

echo.
echo [3/3] Publicando el servidor...
echo Si pregunta por un subdominio de workers.dev, escribe un nombre corto (por ejemplo letramchi).
call npx wrangler deploy
if errorlevel 1 goto fail

echo.
echo Listo. Copia la direccion https://kofxi-match....workers.dev que aparece arriba y enviala.
pause
exit /b 0

:fail
echo.
echo Algo fallo. Copia el texto de esta ventana y envialo.
pause
exit /b 1
