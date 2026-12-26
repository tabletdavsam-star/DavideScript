@echo off
setlocal
"%~dp0DavideScript.exe" "%~1"
set "DS_EXIT=%ERRORLEVEL%"
if "%DS_EXIT%"=="86" exit
exit /b %DS_EXIT%
