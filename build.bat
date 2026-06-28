@echo off
REM MSYS2 UCRT64 araclarini PATH'e ekle
set "PATH=C:\msys64\ucrt64\bin;%PATH%"

echo [1/2] CMake konfigurasyonu...
cmake --preset msys2-debug
if %ERRORLEVEL% neq 0 (
    echo HATA: CMake konfigurasyonu basarisiz!
    pause & exit /b 1
)

echo [2/2] Derleme...
cmake --build build
if %ERRORLEVEL% neq 0 (
    echo HATA: Derleme basarisiz!
    pause & exit /b 1
)

echo.
echo Basarili! Calistirmak icin:
echo   build\SanalMuze.exe
pause
