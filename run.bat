@echo off
REM ========================================
REM YouziniOS run script
REM ========================================

chcp 65001 >nul
setlocal EnableExtensions

set "MODE=%~1"
if /i "%MODE%"=="" set "MODE=stage2"

REM Find QEMU (prefer i386, fallback x86_64, PATH or common install location)
set "QEMU_EXE="
for /f "delims=" %%I in ('where qemu-system-i386 2^>nul') do if not defined QEMU_EXE set "QEMU_EXE=%%I"
if not defined QEMU_EXE for /f "delims=" %%I in ('where qemu-system-x86_64 2^>nul') do if not defined QEMU_EXE set "QEMU_EXE=%%I"
if not defined QEMU_EXE if exist "%ProgramFiles%\qemu\qemu-system-i386.exe" set "QEMU_EXE=%ProgramFiles%\qemu\qemu-system-i386.exe"
if not defined QEMU_EXE if exist "%ProgramFiles%\qemu\qemu-system-x86_64.exe" set "QEMU_EXE=%ProgramFiles%\qemu\qemu-system-x86_64.exe"

if not defined QEMU_EXE goto :qemu_not_found

if /i "%MODE%"=="stage1" goto :stage1
if /i "%MODE%"=="stage2" goto :stage2
if /i "%MODE%"=="stage3a" goto :stage3a
if /i "%MODE%"=="stage3b" goto :stage3b
if /i "%MODE%"=="stage3c" goto :stage3c
if /i "%MODE%"=="stage4a" goto :stage4a
if /i "%MODE%"=="stage4b" goto :stage4b
if /i "%MODE%"=="stage4c" goto :stage4c
goto :usage

:stage1
if not exist build\boot.bin goto :missing_stage1

echo Starting YouziniOS (stage1)...
echo Close the QEMU window to exit.
echo.

"%QEMU_EXE%" -drive file=build\boot.bin,format=raw,if=floppy -no-reboot -no-shutdown
echo.
echo QEMU exited
pause
endlocal
exit /b 0

:stage2
if not exist build\youzini_stage2.img goto :missing_stage2

echo Starting YouziniOS (stage2)...
echo Close the QEMU window to exit.
echo.

REM 指定 format=raw 以避免 QEMU 对镜像格式的安全警告
"%QEMU_EXE%" -drive file=build\youzini_stage2.img,format=raw,if=floppy -no-reboot -no-shutdown
echo.
echo QEMU exited
pause
endlocal
exit /b 0

:stage3a
if not exist build\youzini_stage3a.img goto :missing_stage3a

echo Starting YouziniOS (stage3a)...
echo Close the QEMU window to exit.
echo.

REM VBE 建议使用 -vga std
"%QEMU_EXE%" -vga std -drive file=build\youzini_stage3a.img,format=raw,if=floppy -no-reboot -no-shutdown
echo.
echo QEMU exited
pause
endlocal
exit /b 0

:stage3b
if not exist build\youzini_stage3b.img goto :missing_stage3b

echo Starting YouziniOS (stage3b)...
echo Close the QEMU window to exit.
echo.

"%QEMU_EXE%" -vga std -drive file=build\youzini_stage3b.img,format=raw,if=floppy -no-reboot -no-shutdown
echo.
echo QEMU exited
pause
endlocal
exit /b 0

:stage3c
if not exist build\youzini_stage3c.img goto :missing_stage3c

echo Starting YouziniOS (stage3c)...
echo Close the QEMU window to exit.
echo.

"%QEMU_EXE%" -vga std -drive file=build\youzini_stage3c.img,format=raw,if=floppy -no-reboot -no-shutdown
echo.
echo QEMU exited
pause
endlocal
exit /b 0

:stage4a
if not exist build\youzini_stage4a.img goto :missing_stage4a

echo Starting YouziniOS (stage4a)...
echo Close the QEMU window to exit.
echo.

"%QEMU_EXE%" -vga std -drive file=build\youzini_stage4a.img,format=raw,if=floppy -no-reboot -no-shutdown
echo.
echo QEMU exited
pause
endlocal
exit /b 0

:stage4b
if not exist build\youzini_stage4b.img goto :missing_stage4b

echo Starting YouziniOS (stage4b)...
echo Close the QEMU window to exit.
echo.

"%QEMU_EXE%" -m 256 -vga std -drive file=build\youzini_stage4b.img,format=raw,if=floppy -no-reboot -no-shutdown
echo.
echo QEMU exited
pause
endlocal
exit /b 0

:stage4c
if not exist build\youzini_stage4c.img goto :missing_stage4c

echo Starting YouziniOS (stage4c)...
echo Close the QEMU window to exit.
echo.

REM Debug:
REM - QEMU debugcon (port 0xE9) prints early boot markers to this console
REM - build\qemu_stage4c.log records guest_errors/cpu_reset
REM NOTE: Boot as a hard disk (DL=0x80) for more reliable INT13/EDD behavior than floppy.
"%QEMU_EXE%" -m 256 -vga std ^
 -debugcon stdio -global isa-debugcon.iobase=0xe9 ^
 -d guest_errors,cpu_reset -D build\qemu_stage4c.log ^
 -drive file=build\youzini_stage4c.img,format=raw,if=ide,media=disk ^
 -boot c -no-reboot -no-shutdown
echo.
echo QEMU exited
pause
endlocal
exit /b 0

:missing_stage1
echo [ERROR] build\boot.bin not found
echo         Run: build.bat stage1
echo.
pause
exit /b 1

:missing_stage2
echo [ERROR] build\youzini_stage2.img not found
echo         Run: build.bat stage2
echo.
pause
exit /b 1

:missing_stage3a
echo [ERROR] build\youzini_stage3a.img not found
echo         Run: build.bat stage3a
echo.
pause
exit /b 1

:missing_stage3b
echo [ERROR] build\youzini_stage3b.img not found
echo         Run: build.bat stage3b
echo.
pause
exit /b 1

:missing_stage3c
echo [ERROR] build\youzini_stage3c.img not found
echo         Run: build.bat stage3c
echo.
pause
exit /b 1

:missing_stage4a
echo [ERROR] build\youzini_stage4a.img not found
echo         Run: build.bat stage4a
echo.
pause
exit /b 1

:missing_stage4b
echo [ERROR] build\youzini_stage4b.img not found
echo         Run: build.bat stage4b
echo.
pause
exit /b 1

:missing_stage4c
echo [ERROR] build\youzini_stage4c.img not found
echo         Run: build.bat stage4c
echo.
pause
exit /b 1

:qemu_not_found
echo [ERROR] QEMU not found (qemu-system-i386/x86_64)
echo         Try one of these:
echo         - winget install SoftwareFreedomConservancy.QEMU
echo         - https://qemu.weilnetz.de/w64/
echo.
pause
exit /b 1

:usage
echo [ERROR] Unknown mode: %MODE%
echo         Usage: run.bat stage1  ^(boot only^)
echo                run.bat stage2  ^(boot + kernel^)
echo                run.bat stage3a ^(vbe graphics^)
echo                run.bat stage3b ^(graphics text^)
echo                run.bat stage3c ^(mouse + cursor^)
echo                run.bat stage4a ^(window manager^)
echo                run.bat stage4b ^(event system^)
echo                run.bat stage4c ^(ui widgets^)
echo.
pause
exit /b 1
