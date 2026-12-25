@echo off
setlocal
pushd "%~dp0" || exit /b 1
g++ @build.rsp
if errorlevel 1 (
    echo Compilation failed. Close Yizhi.exe before rebuilding.
    popd
    exit /b 1
)
Yizhi.exe
popd
