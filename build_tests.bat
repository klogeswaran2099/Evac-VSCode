@echo off
"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" amd64 > nul
echo Starting build at %TIME% >> build_output.txt
cmake --build build --config Release --target unit_tests >> build_output.txt 2>&1
echo Build finished at %TIME% >> build_output.txt
dir build\bin\Release\*_tests.exe /s /b >> build_output.txt 2>&1
echo Done >> build_output.txt
