@echo off
rem Restore WA2_UI_HD.exe to pre-patch (requires game closed)
cd /d "%~dp0"
if exist "WA2_UI_HD.exe.original" (
    copy /y "WA2_UI_HD.exe.original" "WA2_UI_HD.exe"
    echo Restored WA2_UI_HD.exe from .original
) else (
    echo WA2_UI_HD.exe.original not found - nothing to restore.
)
pause
