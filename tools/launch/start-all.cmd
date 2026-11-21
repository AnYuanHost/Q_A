@echo off
rem One click: kill every prior Q_A instance, start kernel + web, VERIFY the
rem frontend->kernel link, then open the browser. It never opens a page it
rem could not verify - use verify-conn.cmd for the standalone gate.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0start-all.ps1" %*
if errorlevel 1 (
  echo.
  echo [start-all] aborted - see the messages above.
  pause
  exit /b 1
)
exit /b 0
