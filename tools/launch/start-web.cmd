@echo off
rem Start the frontend web server in this window (KERNEL_MODE=service).
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0start-web.ps1" %*
