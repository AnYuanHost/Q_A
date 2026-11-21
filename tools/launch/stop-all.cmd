@echo off
rem Stop EVERY Q_A web server + all kernel daemons. Exit code 0 = really gone.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0stop-all.ps1" %*
exit /b %ERRORLEVEL%
