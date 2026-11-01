@echo off
rem Start Q_A kernel service (request claim/response loop)
cd /d "%~dp0..\x64\Release"
Service_Base.exe --daemon
