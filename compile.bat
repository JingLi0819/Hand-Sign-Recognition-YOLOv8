@echo off
echo Compiling YOLOv8 Hand Sign Recognition GUI Demo...
echo.

REM Check if MinGW is available
where gcc >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    echo Error: GCC compiler not found!
    echo Please install MinGW or add it to your PATH.
    echo.
    echo Download MinGW from: https://www.mingw-w64.org/
    pause
    exit /b 1
)

REM Compile the program
echo Compiling with GCC...
gcc -o HandSignDemo.exe windows_gui_demo.c -lgdi32 -luser32 -lkernel32

REM Check compilation result
if %ERRORLEVEL% EQU 0 (
    echo.
    echo ========================================
    echo   Compilation Successful!
    echo ========================================
    echo.
    echo The executable 'HandSignDemo.exe' has been created.
    echo You can now run the program by double-clicking it.
    echo.
    echo Press any key to launch the demo...
    pause >nul
    start HandSignDemo.exe
) else (
    echo.
    echo ========================================
    echo   Compilation Failed!
    echo ========================================
    echo.
    echo Please check the error messages above.
    echo Make sure you have the Windows SDK installed.
    echo.
    pause
)

echo.
echo Done.
pause

