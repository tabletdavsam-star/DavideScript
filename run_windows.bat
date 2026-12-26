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
rem Keep the console open after script completion without a pause prompt.
cmd.exe /D /K ""%~dp0DavideScript.exe" "%~1" & if errorlevel 86 if not errorlevel 87 exit"
