@echo off
setlocal
pwsh -NoProfile -ExecutionPolicy Bypass -File "%~dp0..\..\..\Scripts\build_stm32f411.ps1"
if errorlevel 1 exit /b %errorlevel%
if "%1" neq "-nopause" if "%1" neq "--no-pause" pause
