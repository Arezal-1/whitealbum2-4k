@echo off
rem Restore original WA2_UI_HD.exe (remove CG-gallery crop fix)
cd /d "%~dp0"
if exist "WA2_UI_HD.exe.original" (
    copy /y "WA2_UI_HD.exe.original" "WA2_UI_HD.exe"
    echo Restored original WA2_UI_HD.exe.
) else (
    echo WA2_UI_HD.exe.original not found - nothing to restore.
)
pause
