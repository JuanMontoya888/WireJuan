@echo off
setlocal

set "SCRIPT_DIR=%~dp0"
set "EXE_PATH=%SCRIPT_DIR%build\PacketSniffer.exe"
set "WORK_DIR=%SCRIPT_DIR%build"

if not exist "%EXE_PATH%" (
    echo [ERROR] No se encontro "%EXE_PATH%".
    echo.
    echo Compila el proyecto primero desde esta carpeta con:
    echo   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="C:/Qt/6.8.3/mingw_64"
    echo   cmake --build build --parallel
    echo   C:\Qt\6.8.3\mingw_64\bin\windeployqt.exe --release --compiler-runtime build\PacketSniffer.exe
    echo.
    pause
    exit /b 1
)

:: Comprobar si ya se ejecuta con privilegios de Administrador
net session >nul 2>&1
if %errorlevel%==0 (
    start "" /D "%WORK_DIR%" "%EXE_PATH%"
    exit /b 0
)

:: Solicitar elevacion UAC (necesaria para que Npcap detecte y capture trafico)
powershell -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -Command "Start-Process -FilePath '%EXE_PATH%' -WorkingDirectory '%WORK_DIR%' -Verb RunAs"
exit /b 0
