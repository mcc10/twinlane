@echo off
rem Needs Visual Studio 2022 or newer with "Desktop development with C++", plus Git.
rem Run this from the "x64 Native Tools Command Prompt for VS".
cd /d "%~dp0"
cmake -B build -DCMAKE_BUILD_TYPE=Release || goto :fail
cmake --build build --config Release --parallel || goto :fail
echo.
echo Standalone: build\Twinlane_artefacts\Release\Standalone\Twinlane.exe
echo VST3:       build\Twinlane_artefacts\Release\VST3\Twinlane.vst3
echo Copy the VST3 folder to C:\Program Files\Common Files\VST3
pause
exit /b 0
:fail
echo Build failed. The first line containing "error" above says why.
pause
exit /b 1
