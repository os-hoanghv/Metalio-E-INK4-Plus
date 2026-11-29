@echo off
REM tools\home_sim\run.bat — build + run home_screen simulator (MinGW + SDL + LVGL).
REM
REM Yêu cầu: MinGW-w64 ở C:\Users\Huang\tools\mingw64 (hoặc trong PATH)
REM          cmake + ninja (IDF bundled ở C:\Users\Huang\.espressif\tools)
REM
REM Cú pháp:
REM   run.bat          build (incremental) + chạy
REM   run.bat rebuild   xóa build rồi build lại + chạy
REM   run.bat build     chỉ build, không chạy
REM   run.bat sim       chỉ chạy (đã build sẵn)

setlocal

set MINGW=C:\Users\Huang\tools\mingw64\bin
set CMAKE=C:\Users\Huang\.espressif\tools\cmake\4.0.3\bin
set NINJA=C:\Users\Huang\.espressif\tools\ninja\1.12.1
set PATH=%MINGW%;%CMAKE%;%NINJA%;%PATH%

cd /d %~dp0

if /i "%1"=="rebuild" (
  echo [run.bat] clean build
  if exist build rmdir /s /q build
)

if not exist build (
  echo [run.bat] cmake configure
  cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
  if errorlevel 1 goto :fail
)

echo [run.bat] building...
cmake --build build
if errorlevel 1 goto :fail

if /i "%1"=="build" goto :done

echo [run.bat] running home_sim.exe
build\home_sim.exe
goto :done

:fail
echo [run.bat] FAILED.
exit /b 1

:done
endlocal
