@echo off
setlocal
cd /d "%~dp0"
if "%~1"=="" (
  echo Trascina un file .ScriptD su questo file oppure usa:
  echo run_windows.bat percorso\programma.ScriptD
  pause
  exit /b 1
)
if not exist DavideScript.exe (
  echo DavideScript.exe non trovato. Prima compila con build_windows.bat.
  pause
  exit /b 1
)
DavideScript.exe "%~1"
if errorlevel 1 pause
