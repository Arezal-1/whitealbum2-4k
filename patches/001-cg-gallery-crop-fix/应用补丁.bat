@echo off
rem Apply WHITE ALBUM2 4K CG-gallery crop fix (WHITE ALBUM2 4K)
cd /d "%~dp0"
if not exist "WA2_UI_HD.exe.original" (
    copy "WA2_UI_HD.exe" "WA2_UI_HD.exe.original"
    echo Backed up original to WA2_UI_HD.exe.original
)
copy /y "WA2_UI_HD_patch.exe" "WA2_UI_HD.exe"
echo Patch applied. Launch the game normally (Qidong Youxi.exe).
pause
