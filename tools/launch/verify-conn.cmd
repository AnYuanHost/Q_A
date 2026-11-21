@echo off
rem MANDATORY connectivity gate: HTTP -> node server -> Service_Exchange -> kernel.
rem Exit code 0 = PASS. Use before/after any backend or launcher change.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0verify-conn.ps1" %*
exit /b %ERRORLEVEL%
