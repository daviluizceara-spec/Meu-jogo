@echo off
cd /d "%~dp0"
idle.exe --fps
if errorlevel 1 pause
