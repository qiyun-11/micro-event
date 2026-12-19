@echo off
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc || exit /b 1
cmake --build build || exit /b 1
