@echo off
rem Start frontend web server (service mode via Service_Exchange file protocol)
set "PKGROOT=%~dp0.."
set "SERVICE_EXCHANGE_DIR=%PKGROOT%\KRS\Service_Exchange"
set KERNEL_MODE=service
cd /d "%PKGROOT%\webapp\app"
node server\server.js
