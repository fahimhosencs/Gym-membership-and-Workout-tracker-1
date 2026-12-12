@echo off
setlocal
echo =======================================================
echo   Council of Kangs - Gym Membership and Workout Tracker
echo   Building Both Console and Graphical (GUI) Apps in C
echo =======================================================

if not exist bin mkdir bin
if not exist data mkdir data

:: Add portable GCC to path if present
if exist "w64devkit\bin\gcc.exe" (
    set "PATH=%~dp0w64devkit\bin;%PATH%"
)

echo [1/2] Compiling Console Application (gym_tracker.exe)...
gcc -Wall -Wextra -std=c99 -Iinclude src\main.c src\member.c src\membership.c src\workout.c src\reports.c src\fileio.c src\auth.c src\utils.c -lbcrypt -o gym_tracker.exe
if errorlevel 1 goto build_failed
copy /Y gym_tracker.exe bin\gym_tracker.exe >nul

echo [2/2] Compiling Pure C Graphical GUI App (gym_tracker_gui.exe)...
gcc -Wall -Wextra -std=c99 -Iinclude src\gui_main.c src\member.c src\membership.c src\workout.c src\reports.c src\fileio.c src\auth.c src\utils.c -mwindows -lcomctl32 -lgdi32 -lbcrypt -o gym_tracker_gui.exe
if errorlevel 1 goto build_failed
echo [INFO] Both applications compiled successfully.
copy /Y gym_tracker_gui.exe bin\gym_tracker_gui.exe >nul

if exist bin\gym_tracker.exe (
    echo.
    echo =======================================================
    echo [SUCCESS] Both Executables Generated Successfully!
    echo   1. Console App : gym_tracker.exe
    echo   2. GUI App     : gym_tracker_gui.exe
    echo =======================================================
    echo.
    echo Launching Console Application (navigation options enabled)...
    bin\gym_tracker.exe
) else (
    echo.
    echo [ERROR] Build failed! Please inspect compilation output.
)
goto end

:build_failed
echo.
echo [ERROR] Build failed. Fix the compiler errors shown above.

:end
pause
