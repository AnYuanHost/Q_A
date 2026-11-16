@echo off
rem ===========================================================================
rem imgui headless self-test: build + run (Phase 1 foundation check)
rem Usage: ThirdParty\imgui\build_smoke_test.bat
rem Exit code: 0 = all assertions passed
rem ===========================================================================
setlocal

set ROOT=%~dp0
set MSB="C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe"
set VCVARS="C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvars64.bat"

echo [1/3] Building ImGuiVendored.lib ...
%MSB% "%ROOT%ImGuiVendored.vcxproj" -p:Configuration=Release -p:Platform=x64 -v:minimal
if errorlevel 1 (
    echo [FAIL] static lib build failed
    exit /b 1
)

echo [2/3] Building headless self-test ...
call %VCVARS% >nul 2>&1
pushd "%ROOT%"
cl /nologo /std:c++20 /EHsc /MD /O2 /DIMGUI_DISABLE_OBSOLETE_FUNCTIONS /I. /Ibackends /Imisc\cpp imgui_smoke_test.cpp x64\Release\ImGuiVendored.lib /Fe:imgui_smoke_test.exe /link d3d11.lib dxgi.lib d3dcompiler.lib gdi32.lib dwmapi.lib user32.lib
if errorlevel 1 (
    popd
    echo [FAIL] self-test build failed
    exit /b 1
)

echo [3/3] Running headless self-test ...
imgui_smoke_test.exe
set RC=%ERRORLEVEL%
popd

if %RC% neq 0 (
    echo [FAIL] self-test had failures, exit code %RC%
) else (
    echo [PASS] self-test fully passed
)
exit /b %RC%
