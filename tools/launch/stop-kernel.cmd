@echo off
rem Stop all kernel daemons (keeps web servers running; use stop-all for both).
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0stop-kernel.ps1" %*
exit /b %ERRORLEVEL%
