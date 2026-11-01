@echo off
rem Q_A MCP 一键安装入口：双击运行，调用 install.ps1
chcp 65001 >nul
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1"
echo.
pause