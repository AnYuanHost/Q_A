@echo off
taskkill /F /IM Service_Base.exe 2>nul
echo Kernel service stopped.
