@echo off
rem DEV TREE entry point - same launcher as the package scripts\start-all.cmd.
rem Delegates to tools\launch (single source of truth, copied into dist packages).
call "%~dp0tools\launch\start-all.cmd" %*
