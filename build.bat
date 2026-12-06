@echo off
REM Build script for project_pg
REM Usage: build.bat [clean]

set PATH=C:\msys64\ucrt64\bin;C:\msys64\usr\bin;%PATH%

if "%1"=="clean" (
    echo Cleaning build directory...
    if exist build rmdir /s /q build
)

if not exist build mkdir build
cd build

cmake .. -G "MinGW Makefiles" -DCMAKE_MAKE_PROGRAM="C:/msys64/ucrt64/bin/mingw32-make.exe"
if %ERRORLEVEL% neq 0 (
    echo CMake configuration failed!
    pause
    exit /b 1
)

mingw32-make -j4
if %ERRORLEVEL% neq 0 (
    echo Build failed!
    pause
    exit /b 1
)

echo.
echo Build successful! Executable: build\OpenGL_Project_PG.exe
echo Run with: build\OpenGL_Project_PG.exe
pause
