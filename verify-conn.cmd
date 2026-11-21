@echo off
rem DEV TREE entry point - MANDATORY frontend<->kernel connectivity gate.
call "%~dp0tools\launch\verify-conn.cmd" %*
exit /b %ERRORLEVEL%
