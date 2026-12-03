@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Preparar.ps1" %*
pause
