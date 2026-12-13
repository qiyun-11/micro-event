@echo off
python "%~dp0generate_single_header.py" %* || exit /b 1
python "%~dp0generate_single_header.py" %* --check || exit /b 1
if "%~1"=="" pause
