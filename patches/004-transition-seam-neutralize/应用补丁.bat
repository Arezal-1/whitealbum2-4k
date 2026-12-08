@echo off
cd /d "%~dp0"
if not exist "WA2_UI_HD.exe" (
  echo Please extract this patch INTO the game folder ^(where WA2_UI_HD.exe is^), then run again.
  pause & exit /b
)
if not exist "d3d9.dll" ( echo d3d9.dll not found next to this bat. & pause & exit /b )
taskkill /f /im WA2_UI_HD.exe 2>nul
timeout /t 1 >nul
echo [OK] Transition-seam NEUTRALIZE (branch build) ACTIVE. d3d9.dll loads next launch.
pause
