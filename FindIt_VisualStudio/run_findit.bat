@echo off
rem Opens FindIt in a console that is wide enough for the ASCII graph (100+ columns).
rem Works with the Dev-C++ build (FindIt.exe in this folder) and with the Visual Studio build (bin\<platform>\<configuration>).
cd /d "%~dp0"
mode con: cols=120 lines=45
set EXE=
if exist "FindIt.exe" set EXE=FindIt.exe
if not defined EXE if exist "bin\x64\Release\FindIt.exe" set EXE=bin\x64\Release\FindIt.exe
if not defined EXE if exist "bin\Win32\Release\FindIt.exe" set EXE=bin\Win32\Release\FindIt.exe
if not defined EXE if exist "bin\x64\Debug\FindIt.exe" set EXE=bin\x64\Debug\FindIt.exe
if not defined EXE if exist "bin\Win32\Debug\FindIt.exe" set EXE=bin\Win32\Debug\FindIt.exe
if not defined EXE (
  echo FindIt.exe not found. Build the project first ^(Visual Studio: Build ^> Build Solution^).
  pause
  exit /b 1
)
"%EXE%" --today 2026-11-23
pause
