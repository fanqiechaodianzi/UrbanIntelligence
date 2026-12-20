@echo off
setlocal
cd /d "%~dp0"
set "EXE=build\bin\Release\WeekendExplorer.exe"
if not exist "%EXE%" set "EXE=build\bin\WeekendExplorer.exe"
if not exist "%EXE%" (
  echo Build first: cmake -S . -B build ^&^& cmake --build build --config Release
  pause
  exit /b 1
)
set "CSV=data\tianjin_poi.csv"
if /I "%~1"=="test" set "CSV=data\test_poi.csv"
echo Open http://127.0.0.1:8787/ after the server starts.
"%EXE%" "%CSV%" --serve 8787
pause
