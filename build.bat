@echo off
echo ========================================
echo   战棋 RPG - Build Script (MSVC)
echo ========================================

REM Set MSVC environment
call "D:\vs2022\VC\Auxiliary\Build\vcvarsall.bat" x64
if errorlevel 1 (
    echo ERROR: Failed to set up MSVC environment.
    echo Please check that VS 2022 is installed at D:\vs2022
    pause
    exit /b 1
)

REM Set SFML paths
set SFML_DIR=D:\libs\SFML-2.6.1
set INCLUDE_PATH=%SFML_DIR%\include
set LIB_PATH=%SFML_DIR%\lib

echo Compiling...
cl /EHsc /std:c++17 /O2 /utf-8 ^
    /I"%INCLUDE_PATH%" ^
    src\main.cpp src\Game.cpp src\Map.cpp src\Unit.cpp ^
    /Fe:build\tactics_rpg.exe ^
    /link /LIBPATH:"%LIB_PATH%" ^
    sfml-graphics.lib sfml-window.lib sfml-system.lib ^
    /SUBSYSTEM:CONSOLE

if errorlevel 1 (
    echo.
    echo Build FAILED!
    pause
    exit /b 1
)

echo.
echo Build SUCCESS!
echo Running...

REM Copy SFML DLLs
copy "%SFML_DIR%\bin\sfml-graphics-2.dll" build\ >nul 2>&1
copy "%SFML_DIR%\bin\sfml-window-2.dll" build\ >nul 2>&1
copy "%SFML_DIR%\bin\sfml-system-2.dll" build\ >nul 2>&1

REM Copy font
if not exist "build\font.ttf" (
    copy "C:\Windows\Fonts\simhei.ttf" build\font.ttf >nul 2>&1
)

cd build
tactics_rpg.exe
pause
