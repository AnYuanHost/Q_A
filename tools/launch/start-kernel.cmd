@echo off
rem Start the Q_A kernel service in this window (foreground).
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0start-kernel.ps1" %*
