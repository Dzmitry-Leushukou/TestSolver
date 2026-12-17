@echo off
rem Builds TestSolver on Windows. Just double-click this file.
rem Result: bin\TestSolver.exe, bin\HotkeyFinder.exe and bin\.env

setlocal
cd /d "%~dp0"

where cmake >nul 2>nul
if errorlevel 1 (
    echo [ERROR] CMake not found. Install it from https://cmake.org/download/
    echo         and tick "Add CMake to the system PATH" during setup.
    goto :fail
)

rem Pick a toolchain: MinGW (MSYS2) if present, otherwise let CMake find Visual Studio.
set "GENERATOR="
where g++ >nul 2>nul
if not errorlevel 1 (
    where ninja >nul 2>nul
    if not errorlevel 1 (
        set "GENERATOR=Ninja"
    ) else (
        where mingw32-make >nul 2>nul
        if not errorlevel 1 set "GENERATOR=MinGW Makefiles"
    )
)

if defined GENERATOR (
    echo Using MinGW with %GENERATOR%
    cmake -S . -B build -G "%GENERATOR%" -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
) else (
    echo Using the default CMake generator ^(Visual Studio^)
    cmake -S . -B build
)
if errorlevel 1 goto :fail

cmake --build build --config Release --parallel
if errorlevel 1 goto :fail

echo.
echo ============================================================
echo  Done!  Program:  bin\TestSolver.exe
echo  To find the text of a key combination: bin\HotkeyFinder.exe
echo  Now open bin\.env, fill in your settings, then run the program.
echo ============================================================
echo.
pause
exit /b 0

:fail
echo.
echo [ERROR] Build failed, see the messages above.
echo         No compiler? Install Visual Studio Build Tools ("Desktop development with C++")
echo         or MSYS2 with: pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-ninja
echo.
pause
exit /b 1
