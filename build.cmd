@echo off
setlocal
cd /d "%~dp0"
python tools\fetch_sdk.py
if errorlevel 1 exit /b 1
cmake -S . -B build/forgedock-vs-release -G "Visual Studio 17 2022" -A x64
if errorlevel 1 exit /b 1
cmake --build build/forgedock-vs-release --config Release --parallel
if errorlevel 1 exit /b 1
exit /b 0
