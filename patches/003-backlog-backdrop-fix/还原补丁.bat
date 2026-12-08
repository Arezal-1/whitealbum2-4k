@echo off
cd /d "%~dp0"
taskkill /f /im WA2_UI_HD.exe 2>nul
timeout /t 1 >nul
del /f /q "d3d9.dll" 2>nul
echo [OK] Reverted. d3d9.dll removed.
pause
