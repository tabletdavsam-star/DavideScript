@echo off
setlocal
cd /d "%~dp0"
echo ========================================
echo       DavideScript 3.0.0 - Native Build
echo ========================================
where cl >nul 2>nul
if %errorlevel%==0 (
    echo Compilazione con Microsoft Visual C++...
    cl /nologo /std:c++17 /EHsc /O2 /W4 /utf-8 davidescript.cpp /Fe:DavideScript.exe
    if errorlevel 1 goto :fail
    if exist davidescript.obj del davidescript.obj
    goto :ok
)
where g++ >nul 2>nul
if %errorlevel%==0 (
    echo Compilazione con g++...
    g++ -std=c++17 -O2 -Wall -Wextra -pedantic davidescript.cpp -o DavideScript.exe -lws2_32
    if errorlevel 1 goto :fail
    goto :ok
)
echo ERRORE: non trovo cl.exe o g++. Installa Visual Studio Build Tools con C++ oppure MinGW-w64.
goto :fail
:ok
echo.
echo Build completata: %CD%\DavideScript.exe
DavideScript.exe --version
echo.
echo Esempio: DavideScript.exe examples\usa_plugin.ScriptD
pause
exit /b 0
:fail
echo.
echo Build non riuscita.
pause
exit /b 1
