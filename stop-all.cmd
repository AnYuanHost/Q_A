@echo off
rem DEV TREE entry point - kills every Q_A web server + kernel daemon.
call "%~dp0tools\launch\stop-all.cmd" %*
exit /b %ERRORLEVEL%
