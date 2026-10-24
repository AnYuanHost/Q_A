@echo off
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1
pushd D:\AGI\Q_A\AI0001\Q_A
cl /c /nologo /std:c++20 /I. /Fo:tools\_sa.obj Solution\h.cpp\SolutionArchive.cpp 2>&1
popd
