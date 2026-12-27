@echo off
cd /d "%~dp0"
cmake -B build-win -A x64 || goto :err
cmake --build build-win --config Release --target GluBus_VST3 GluBus_Standalone || goto :err
echo.
echo Done: build-win\GluBus_artefacts\Release
pause
exit /b 0
:err
echo Build failed, see messages above.
pause
exit /b 1
