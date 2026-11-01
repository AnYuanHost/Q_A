@echo off
rem One-click: kernel + web (two windows) + open browser
call "%~dp0stop-kernel.cmd"
start "Q_A Kernel Service" /min cmd /k "%~dp0start-kernel.cmd"
del /q "%~dp0..\webapp\app\data\server-port.txt" 2>nul
timeout /t 2 /nobreak >nul
start "Q_A Web Server" /min cmd /k "%~dp0start-web.cmd"
set "PF=%~dp0..\webapp\app\data\server-port.txt"
set PORT=
for /l %%i in (1,1,30) do (
  if exist "%PF%" set /p PORT=<"%PF%"
  if defined PORT goto :open
  timeout /t 1 /nobreak >nul
)
:open
if not defined PORT set PORT=3789
start http://localhost:%PORT%
