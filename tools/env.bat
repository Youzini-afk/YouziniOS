@echo off
REM ========================================
REM YouziniOS dev environment
REM ========================================

REM 计算项目根目录（tools\ 的上一级）
set "YOUZINI_ROOT=%~dp0.."
for %%I in ("%YOUZINI_ROOT%") do set "YOUZINI_ROOT=%%~fI"

REM 交叉编译器路径（如已安装/解压）
set "CROSS_PATH=%YOUZINI_ROOT%\tools\cross\bin"
set "PATH=%CROSS_PATH%;%PATH%"

REM NASM（winget 可能安装到 LOCALAPPDATA\bin\NASM）
if exist "%LOCALAPPDATA%\bin\NASM\nasm.exe" (
    set "PATH=%LOCALAPPDATA%\bin\NASM;%PATH%"
)

REM QEMU（常见安装目录）
if exist "%ProgramFiles%\qemu" (
    set "PATH=%ProgramFiles%\qemu;%PATH%"
)

echo.
echo [YouziniOS] environment loaded
echo   YOUZINI_ROOT=%YOUZINI_ROOT%
echo   CROSS_PATH=%CROSS_PATH%
echo.

