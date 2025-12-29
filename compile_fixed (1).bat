@echo off
echo ========================================
echo  YOLOv8 Hand Sign Recognition - FIXED
echo ========================================
echo.

REM Compile the FIXED version
echo Compiling FIXED version...
gcc -o HandSignDemo.exe windows_gui_demo_fixed.c -lgdi32 -luser32 -lkernel32

REM Check compilation result
if %ERRORLEVEL% EQU 0 (
    echo.
    echo *** COMPILATION SUCCESSFUL! ***
    echo.
    echo The executable 'HandSignDemo.exe' is ready.
    echo Double-click to run or press any key to launch now...
    pause >nul
    start HandSignDemo.exe
) else (
    echo.
    echo *** COMPILATION FAILED! ***
    echo Please check error messages above.
    pause
)

echo.
echo Done.
pause

