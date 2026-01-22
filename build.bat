@echo off
REM ========================================
REM YouziniOS build script
REM ========================================

chcp 65001 >nul
setlocal EnableExtensions EnableDelayedExpansion

REM Load env (optional, but recommended)
call tools\env.bat

set "MODE=%~1"
if /i "%MODE%"=="" set "MODE=stage2"

REM Find NASM (PATH or common install locations)
set "NASM_EXE="
for /f "delims=" %%I in ('where nasm 2^>nul') do if not defined NASM_EXE set "NASM_EXE=%%I"
if not defined NASM_EXE if exist "%ProgramFiles%\NASM\nasm.exe" set "NASM_EXE=%ProgramFiles%\NASM\nasm.exe"
if not defined NASM_EXE if defined ProgramFiles(x86) if exist "%ProgramFiles(x86)%\NASM\nasm.exe" set "NASM_EXE=%ProgramFiles(x86)%\NASM\nasm.exe"
if not defined NASM_EXE if exist "%LOCALAPPDATA%\bin\NASM\nasm.exe" set "NASM_EXE=%LOCALAPPDATA%\bin\NASM\nasm.exe"

if not defined NASM_EXE (
    echo [ERROR] NASM not found ^(not in PATH and not under Program Files^)
    echo         Try one of these:
    echo         - winget install NASM.NASM
    echo         - https://www.nasm.us/
    echo.
    pause
    exit /b 1
)

REM Create build dir
if not exist build mkdir build

REM ------------------------------------------
REM Build boot sector
REM ------------------------------------------
if /i "%MODE%"=="stage1" (
    echo [1/1] Assembling boot\boot_stage1.asm ...
    "%NASM_EXE%" -f bin boot\boot_stage1.asm -o build\boot.bin
    if errorlevel 1 (
        echo.
        echo [ERROR] Build failed
        echo.
        pause
        exit /b 1
    )

    set "size="
    for %%A in (build\boot.bin) do set "size=%%~zA"
    echo [INFO] build\boot.bin size: !size! bytes
    
    if not "!size!"=="512" (
        echo [WARN] boot sector must be 512 bytes ^(check times fill and 0xAA55^)
    )

    echo.
    echo [OK] Done (stage1^)
    echo.
    pause
    endlocal
    exit /b 0
)

if /i not "%MODE%"=="stage2" (
    if /i "%MODE%"=="stage3a" (
        goto :stage3a
    )
    if /i "%MODE%"=="stage3b" (
        goto :stage3b
    )
    if /i "%MODE%"=="stage3c" (
        goto :stage3c
    )
    if /i "%MODE%"=="stage4a" (
        goto :stage4a
    )
    if /i "%MODE%"=="stage4b" (
        goto :stage4b
    )
    if /i "%MODE%"=="stage4c" (
        goto :stage4c
    )
    echo [ERROR] Unknown mode: %MODE%
    echo         Usage: build.bat ^<stage1^|stage2^|stage3a^|stage3b^|stage3c^|stage4a^|stage4b^|stage4c^>
    echo.
    pause
    exit /b 1
)

REM ------------------------------------------
REM Stage 2: build boot + kernel + disk image
REM ------------------------------------------
set "GCC_EXE="
for /f "delims=" %%I in ('where i686-elf-gcc 2^>nul') do if not defined GCC_EXE set "GCC_EXE=%%I"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc.exe" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc.exe"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc"

set "LD_EXE="
for /f "delims=" %%I in ('where i686-elf-ld 2^>nul') do if not defined LD_EXE set "LD_EXE=%%I"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld.exe" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld.exe"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld"

if not defined GCC_EXE (
    echo [ERROR] i686-elf-gcc not found
    echo         Stage 2 needs a cross compiler toolchain.
    echo         Suggested: download prebuilt i686-elf tools and unzip to:
    echo           %CD%\tools\cross\
    echo         Then try again.
    echo.
    echo         Tip: you can still build stage1 via: build.bat stage1
    echo.
    pause
    exit /b 1
)

if not defined LD_EXE (
    echo [ERROR] i686-elf-ld not found
    echo         Make sure the i686-elf toolchain is installed under tools\cross\bin
    echo.
    pause
    exit /b 1
)

echo [1/4] Assembling boot\boot_stage2.asm ...
"%NASM_EXE%" -f bin boot\boot_stage2.asm -o build\boot.bin
if errorlevel 1 (
    echo.
    echo [ERROR] Bootloader build failed
    echo.
    pause
    exit /b 1
)

for %%A in (build\boot.bin) do set boot_size=%%~zA
echo [INFO] build\boot.bin size: %boot_size% bytes
if not "%boot_size%"=="512" (
    echo [WARN] boot sector must be 512 bytes ^(check times fill and 0xAA55^)
)

echo [2/4] Assembling kernel\kernel_entry.asm ...
"%NASM_EXE%" -f elf32 kernel\kernel_entry.asm -o build\kernel_entry.o
if errorlevel 1 (
    echo.
    echo [ERROR] kernel_entry build failed
    echo.
    pause
    exit /b 1
)

echo [3/4] Building kernel objects ...

"%NASM_EXE%" -f elf32 kernel\isr_asm.asm -o build\isr_asm.o
if errorlevel 1 (
    echo.
    echo [ERROR] isr_asm build failed
    echo.
    pause
    exit /b 1
)

"%GCC_EXE%" -ffreestanding -m32 -c kernel\terminal.c -o build\terminal.o
if errorlevel 1 (
    echo.
    echo [ERROR] terminal.c build failed
    echo.
    pause
    exit /b 1
)

"%GCC_EXE%" -ffreestanding -m32 -c kernel\pic.c -o build\pic.o
if errorlevel 1 (
    echo.
    echo [ERROR] pic.c build failed
    echo.
    pause
    exit /b 1
)

"%GCC_EXE%" -ffreestanding -m32 -c kernel\idt.c -o build\idt.o
if errorlevel 1 (
    echo.
    echo [ERROR] idt.c build failed
    echo.
    pause
    exit /b 1
)

"%GCC_EXE%" -ffreestanding -m32 -c kernel\isr.c -o build\isr.o
if errorlevel 1 (
    echo.
    echo [ERROR] isr.c build failed
    echo.
    pause
    exit /b 1
)

"%GCC_EXE%" -ffreestanding -m32 -c drivers\keyboard.c -o build\keyboard.o
if errorlevel 1 (
    echo.
    echo [ERROR] keyboard.c build failed
    echo.
    pause
    exit /b 1
)

"%GCC_EXE%" -ffreestanding -m32 -c lib\string.c -o build\string.o
if errorlevel 1 (
    echo.
    echo [ERROR] string.c build failed
    echo.
    pause
    exit /b 1
)

"%GCC_EXE%" -ffreestanding -m32 -c apps\shell.c -o build\shell.o
if errorlevel 1 (
    echo.
    echo [ERROR] shell.c build failed
    echo.
    pause
    exit /b 1
)

"%GCC_EXE%" -ffreestanding -m32 -c kernel\kernel.c -o build\kernel.o
if errorlevel 1 (
    echo.
    echo [ERROR] kernel.c build failed
    echo.
    pause
    exit /b 1
)

echo [4/4] Linking kernel ...
"%LD_EXE%" -T boot\linker.ld -o build\kernel.bin --oformat binary ^
 build\kernel_entry.o ^
 build\isr_asm.o ^
 build\terminal.o ^
 build\pic.o ^
 build\idt.o ^
 build\isr.o ^
 build\keyboard.o ^
 build\string.o ^
 build\shell.o ^
 build\kernel.o
if errorlevel 1 (
    echo.
    echo [ERROR] Link failed
    echo.
    pause
    exit /b 1
)

for %%A in (build\kernel.bin) do set kernel_size=%%~zA
echo [INFO] build\kernel.bin size: %kernel_size% bytes

set /a kernel_max=32*512
if %kernel_size% GTR %kernel_max% (
    echo [WARN] kernel.bin is larger than 16KB ^(32 sectors^). Bootloader may not load it fully.
)

set "IMG=build\youzini_stage2.img"
echo [MERGE] Creating disk image %IMG% ...
if exist "%IMG%" (
    del /f /q "%IMG%" >nul 2>nul
    if exist "%IMG%" (
        echo [ERROR] %IMG% is locked by another process.
        echo         Close any running QEMU instances and retry.
        echo.
        pause
        exit /b 1
    )
)

copy /b build\boot.bin "%IMG%" >nul
copy /b "%IMG%" + build\kernel.bin "%IMG%" >nul

powershell -NoProfile -Command "try { $path='%IMG%'; $size=(Get-Item $path).Length; $target=65536; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($path,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } } } catch { Write-Host '[ERROR] Failed to pad image:' $_.Exception.Message; exit 1 }"
if errorlevel 1 (
    echo.
    echo [ERROR] Disk image create failed
    echo.
    pause
    exit /b 1
)

echo.
echo [OK] Done (stage2)
echo   Outputs:
echo   - build\boot.bin
echo   - build\kernel.bin
echo   - %IMG%
echo.
pause
endlocal
exit /b 0

:stage3a
REM ------------------------------------------
REM Stage 3A: boot + loader + graphics kernel
REM ------------------------------------------

REM reuse GCC_EXE/LD_EXE checks from stage2
set "GCC_EXE="
for /f "delims=" %%I in ('where i686-elf-gcc 2^>nul') do if not defined GCC_EXE set "GCC_EXE=%%I"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc.exe" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc.exe"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc"

set "LD_EXE="
for /f "delims=" %%I in ('where i686-elf-ld 2^>nul') do if not defined LD_EXE set "LD_EXE=%%I"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld.exe" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld.exe"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld"

if not defined GCC_EXE (
    echo [ERROR] i686-elf-gcc not found
    pause
    exit /b 1
)
if not defined LD_EXE (
    echo [ERROR] i686-elf-ld not found
    pause
    exit /b 1
)

echo [1/5] Assembling boot\boot.asm ...
"%NASM_EXE%" -f bin boot\boot.asm -o build\boot.bin
if errorlevel 1 (
    echo [ERROR] boot.asm build failed
    pause
    exit /b 1
)

echo [2/5] Assembling boot\loader.asm ...
"%NASM_EXE%" -f bin boot\loader.asm -o build\loader.bin
if errorlevel 1 (
    echo [ERROR] loader.asm build failed
    pause
    exit /b 1
)

REM Pad loader to 16 sectors (8192 bytes) for simple boot-sector read
powershell -NoProfile -Command "$p='build\\loader.bin'; $target=8192; $size=(Get-Item $p).Length; if($size -gt $target){ Write-Host '[ERROR] loader.bin too large:' $size '>' $target; exit 1 }; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($p,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } }"
if errorlevel 1 (
    pause
    exit /b 1
)

echo [3/5] Assembling kernel\kernel_entry.asm ...
"%NASM_EXE%" -f elf32 kernel\kernel_entry.asm -o build\kernel_entry.o
if errorlevel 1 (
    echo [ERROR] kernel_entry build failed
    pause
    exit /b 1
)

echo [4/5] Building kernel objects ...
"%NASM_EXE%" -f elf32 kernel\isr_asm.asm -o build\isr_asm.o
if errorlevel 1 (
    echo [ERROR] isr_asm build failed
    pause
    exit /b 1
)

"%GCC_EXE%" -ffreestanding -m32 -c kernel\terminal.c -o build\terminal.o
if errorlevel 1 ( echo [ERROR] terminal.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\pic.c -o build\pic.o
if errorlevel 1 ( echo [ERROR] pic.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\idt.c -o build\idt.o
if errorlevel 1 ( echo [ERROR] idt.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\isr.c -o build\isr.o
if errorlevel 1 ( echo [ERROR] isr.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\keyboard.c -o build\keyboard.o
if errorlevel 1 ( echo [ERROR] keyboard.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c lib\string.c -o build\string.o
if errorlevel 1 ( echo [ERROR] string.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c apps\shell.c -o build\shell.o
if errorlevel 1 ( echo [ERROR] shell.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\graphics.c -o build\graphics.o
if errorlevel 1 ( echo [ERROR] graphics.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -DYOUZINI_STAGE3A -c kernel\kernel.c -o build\kernel.o
if errorlevel 1 ( echo [ERROR] kernel.c build failed & pause & exit /b 1 )

echo [5/5] Linking kernel ...
"%LD_EXE%" -T boot\linker.ld -o build\kernel.bin --oformat binary ^
 build\kernel_entry.o ^
 build\isr_asm.o ^
 build\terminal.o ^
 build\pic.o ^
 build\idt.o ^
 build\isr.o ^
 build\keyboard.o ^
 build\string.o ^
 build\shell.o ^
 build\graphics.o ^
 build\kernel.o
if errorlevel 1 (
    echo [ERROR] Link failed
    pause
    exit /b 1
)

set "IMG3=build\youzini_stage3a.img"
echo [MERGE] Creating disk image %IMG3% ...
if exist "%IMG3%" del /f /q "%IMG3%" >nul 2>nul
copy /b build\boot.bin "%IMG3%" >nul
copy /b "%IMG3%" + build\loader.bin "%IMG3%" >nul
copy /b "%IMG3%" + build\kernel.bin "%IMG3%" >nul

REM Pad to 1.44MB so loader's LBA->CHS math matches floppy geometry
powershell -NoProfile -Command "try { $path='%IMG3%'; $size=(Get-Item $path).Length; $target=1474560; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($path,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } } } catch { Write-Host '[ERROR] Failed to pad image:' $_.Exception.Message; exit 1 }"
if errorlevel 1 ( pause & exit /b 1 )

echo.
echo [OK] Done (stage3a)
echo   Outputs:
echo   - build\boot.bin
echo   - build\loader.bin
echo   - build\kernel.bin
echo   - %IMG3%
echo.
pause
endlocal
exit /b 0

:stage4a
REM ------------------------------------------
REM Stage 4A: window manager (basic)
REM ------------------------------------------

set "GCC_EXE="
for /f "delims=" %%I in ('where i686-elf-gcc 2^>nul') do if not defined GCC_EXE set "GCC_EXE=%%I"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc.exe" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc.exe"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc"

set "LD_EXE="
for /f "delims=" %%I in ('where i686-elf-ld 2^>nul') do if not defined LD_EXE set "LD_EXE=%%I"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld.exe" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld.exe"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld"

if not defined GCC_EXE ( echo [ERROR] i686-elf-gcc not found & pause & exit /b 1 )
if not defined LD_EXE ( echo [ERROR] i686-elf-ld not found & pause & exit /b 1 )

echo [1/5] Assembling boot\boot.asm ...
"%NASM_EXE%" -f bin boot\boot.asm -o build\boot.bin
if errorlevel 1 ( echo [ERROR] boot.asm build failed & pause & exit /b 1 )

echo [2/5] Assembling boot\loader.asm ...
"%NASM_EXE%" -f bin boot\loader.asm -o build\loader.bin
if errorlevel 1 ( echo [ERROR] loader.asm build failed & pause & exit /b 1 )

powershell -NoProfile -Command "$p='build\\loader.bin'; $target=8192; $size=(Get-Item $p).Length; if($size -gt $target){ Write-Host '[ERROR] loader.bin too large:' $size '>' $target; exit 1 }; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($p,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } }"
if errorlevel 1 ( pause & exit /b 1 )

echo [3/5] Assembling kernel\kernel_entry.asm ...
"%NASM_EXE%" -f elf32 kernel\kernel_entry.asm -o build\kernel_entry.o
if errorlevel 1 ( echo [ERROR] kernel_entry build failed & pause & exit /b 1 )

echo [4/5] Building kernel objects ...
"%NASM_EXE%" -f elf32 kernel\isr_asm.asm -o build\isr_asm.o
if errorlevel 1 ( echo [ERROR] isr_asm build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c kernel\terminal.c -o build\terminal.o
if errorlevel 1 ( echo [ERROR] terminal.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\pic.c -o build\pic.o
if errorlevel 1 ( echo [ERROR] pic.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\idt.c -o build\idt.o
if errorlevel 1 ( echo [ERROR] idt.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\isr.c -o build\isr.o
if errorlevel 1 ( echo [ERROR] isr.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\keyboard.c -o build\keyboard.o
if errorlevel 1 ( echo [ERROR] keyboard.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\mouse.c -o build\mouse.o
if errorlevel 1 ( echo [ERROR] mouse.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\timer.c -o build\timer.o
if errorlevel 1 ( echo [ERROR] timer.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c gui\graphics.c -o build\graphics.o
if errorlevel 1 ( echo [ERROR] graphics.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\font.c -o build\font.o
if errorlevel 1 ( echo [ERROR] font.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\cursor.c -o build\cursor.o
if errorlevel 1 ( echo [ERROR] cursor.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\theme.c -o build\theme.o
if errorlevel 1 ( echo [ERROR] theme.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\window.c -o build\window.o
if errorlevel 1 ( echo [ERROR] window.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\wm.c -o build\wm.o
if errorlevel 1 ( echo [ERROR] wm.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\widget.c -o build\widget.o
if errorlevel 1 ( echo [ERROR] widget.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -DYOUZINI_STAGE4A -c kernel\kernel.c -o build\kernel.o
if errorlevel 1 ( echo [ERROR] kernel.c build failed & pause & exit /b 1 )

echo [5/5] Linking kernel ...
"%LD_EXE%" -T boot\linker.ld -o build\kernel.bin --oformat binary ^
 build\kernel_entry.o ^
 build\isr_asm.o ^
 build\terminal.o ^
 build\pic.o ^
 build\idt.o ^
 build\isr.o ^
 build\keyboard.o ^
 build\mouse.o ^
 build\timer.o ^
 build\graphics.o ^
 build\font.o ^
 build\cursor.o ^
 build\theme.o ^
 build\window.o ^
 build\wm.o ^
 build\widget.o ^
 build\kernel.o
if errorlevel 1 ( echo [ERROR] Link failed & pause & exit /b 1 )

set "IMG4A=build\youzini_stage4a.img"
echo [MERGE] Creating disk image %IMG4A% ...
if exist "%IMG4A%" del /f /q "%IMG4A%" >nul 2>nul
copy /b build\boot.bin "%IMG4A%" >nul
copy /b "%IMG4A%" + build\loader.bin "%IMG4A%" >nul
copy /b "%IMG4A%" + build\kernel.bin "%IMG4A%" >nul

powershell -NoProfile -Command "try { $path='%IMG4A%'; $size=(Get-Item $path).Length; $target=1474560; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($path,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } } } catch { Write-Host '[ERROR] Failed to pad image:' $_.Exception.Message; exit 1 }"
if errorlevel 1 ( pause & exit /b 1 )

echo.
echo [OK] Done (stage4a)
echo   Outputs:
echo   - build\boot.bin
echo   - build\loader.bin
echo   - build\kernel.bin
echo   - %IMG4A%
echo.
pause
endlocal
exit /b 0

:stage4b
REM ------------------------------------------
REM Stage 4B: event system
REM ------------------------------------------

set "GCC_EXE="
for /f "delims=" %%I in ('where i686-elf-gcc 2^>nul') do if not defined GCC_EXE set "GCC_EXE=%%I"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc.exe" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc.exe"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc"

set "LD_EXE="
for /f "delims=" %%I in ('where i686-elf-ld 2^>nul') do if not defined LD_EXE set "LD_EXE=%%I"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld.exe" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld.exe"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld"

if not defined GCC_EXE ( echo [ERROR] i686-elf-gcc not found & pause & exit /b 1 )
if not defined LD_EXE ( echo [ERROR] i686-elf-ld not found & pause & exit /b 1 )

echo [1/5] Assembling boot\boot.asm ...
"%NASM_EXE%" -f bin boot\boot.asm -o build\boot.bin
if errorlevel 1 ( echo [ERROR] boot.asm build failed & pause & exit /b 1 )

echo [2/5] Assembling boot\loader.asm ...
"%NASM_EXE%" -f bin boot\loader.asm -o build\loader.bin
if errorlevel 1 ( echo [ERROR] loader.asm build failed & pause & exit /b 1 )

powershell -NoProfile -Command "$p='build\\loader.bin'; $target=8192; $size=(Get-Item $p).Length; if($size -gt $target){ Write-Host '[ERROR] loader.bin too large:' $size '>' $target; exit 1 }; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($p,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } }"
if errorlevel 1 ( pause & exit /b 1 )

echo [3/5] Assembling kernel\kernel_entry.asm ...
"%NASM_EXE%" -f elf32 kernel\kernel_entry.asm -o build\kernel_entry.o
if errorlevel 1 ( echo [ERROR] kernel_entry build failed & pause & exit /b 1 )

echo [4/5] Building kernel objects ...
"%NASM_EXE%" -f elf32 kernel\isr_asm.asm -o build\isr_asm.o
if errorlevel 1 ( echo [ERROR] isr_asm build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c kernel\terminal.c -o build\terminal.o
if errorlevel 1 ( echo [ERROR] terminal.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\pic.c -o build\pic.o
if errorlevel 1 ( echo [ERROR] pic.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\idt.c -o build\idt.o
if errorlevel 1 ( echo [ERROR] idt.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\isr.c -o build\isr.o
if errorlevel 1 ( echo [ERROR] isr.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\keyboard.c -o build\keyboard.o
if errorlevel 1 ( echo [ERROR] keyboard.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\mouse.c -o build\mouse.o
if errorlevel 1 ( echo [ERROR] mouse.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\timer.c -o build\timer.o
if errorlevel 1 ( echo [ERROR] timer.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c gui\graphics.c -o build\graphics.o
if errorlevel 1 ( echo [ERROR] graphics.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\font.c -o build\font.o
if errorlevel 1 ( echo [ERROR] font.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\cursor.c -o build\cursor.o
if errorlevel 1 ( echo [ERROR] cursor.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\theme.c -o build\theme.o
if errorlevel 1 ( echo [ERROR] theme.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\window.c -o build\window.o
if errorlevel 1 ( echo [ERROR] window.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\wm.c -o build\wm.o
if errorlevel 1 ( echo [ERROR] wm.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\event.c -o build\event.o
if errorlevel 1 ( echo [ERROR] event.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\event_handler.c -o build\event_handler.o
if errorlevel 1 ( echo [ERROR] event_handler.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c gui\widget.c -o build\widget.o
if errorlevel 1 ( echo [ERROR] widget.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -DYOUZINI_STAGE4B -c kernel\kernel.c -o build\kernel.o
if errorlevel 1 ( echo [ERROR] kernel.c build failed & pause & exit /b 1 )

echo [5/5] Linking kernel ...
"%LD_EXE%" -T boot\linker.ld -o build\kernel.bin --oformat binary ^
 build\kernel_entry.o ^
 build\isr_asm.o ^
 build\terminal.o ^
 build\pic.o ^
 build\idt.o ^
 build\isr.o ^
 build\keyboard.o ^
 build\mouse.o ^
 build\timer.o ^
 build\graphics.o ^
 build\font.o ^
 build\cursor.o ^
 build\theme.o ^
 build\window.o ^
 build\wm.o ^
 build\event.o ^
 build\event_handler.o ^
 build\widget.o ^
 build\kernel.o
if errorlevel 1 ( echo [ERROR] Link failed & pause & exit /b 1 )

set "IMG4B=build\youzini_stage4b.img"
echo [MERGE] Creating disk image %IMG4B% ...
if exist "%IMG4B%" del /f /q "%IMG4B%" >nul 2>nul
copy /b build\boot.bin "%IMG4B%" >nul
copy /b "%IMG4B%" + build\loader.bin "%IMG4B%" >nul
copy /b "%IMG4B%" + build\kernel.bin "%IMG4B%" >nul

powershell -NoProfile -Command "try { $path='%IMG4B%'; $size=(Get-Item $path).Length; $target=1474560; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($path,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } } } catch { Write-Host '[ERROR] Failed to pad image:' $_.Exception.Message; exit 1 }"
if errorlevel 1 ( pause & exit /b 1 )

echo.
echo [OK] Done (stage4b)
echo   Outputs:
echo   - build\boot.bin
echo   - build\loader.bin
echo   - build\kernel.bin
echo   - %IMG4B%
echo.
pause
endlocal
exit /b 0

:stage4c
REM ------------------------------------------
REM Stage 4C: UI widgets
REM ------------------------------------------

set "GCC_EXE="
for /f "delims=" %%I in ('where i686-elf-gcc 2^>nul') do if not defined GCC_EXE set "GCC_EXE=%%I"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc.exe" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc.exe"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc"

set "LD_EXE="
for /f "delims=" %%I in ('where i686-elf-ld 2^>nul') do if not defined LD_EXE set "LD_EXE=%%I"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld.exe" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld.exe"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld"

if not defined GCC_EXE ( echo [ERROR] i686-elf-gcc not found & pause & exit /b 1 )
if not defined LD_EXE ( echo [ERROR] i686-elf-ld not found & pause & exit /b 1 )

echo [1/5] Assembling boot\boot.asm ...
"%NASM_EXE%" -f bin boot\boot.asm -o build\boot.bin
if errorlevel 1 ( echo [ERROR] boot.asm build failed & pause & exit /b 1 )

echo [2/5] Assembling boot\loader.asm ...
"%NASM_EXE%" -f bin boot\loader.asm -o build\loader.bin
if errorlevel 1 ( echo [ERROR] loader.asm build failed & pause & exit /b 1 )

powershell -NoProfile -Command "$p='build\\loader.bin'; $target=8192; $size=(Get-Item $p).Length; if($size -gt $target){ Write-Host '[ERROR] loader.bin too large:' $size '>' $target; exit 1 }; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($p,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } }"
if errorlevel 1 ( pause & exit /b 1 )

echo [3/5] Assembling kernel\kernel_entry.asm ...
"%NASM_EXE%" -f elf32 kernel\kernel_entry.asm -o build\kernel_entry.o
if errorlevel 1 ( echo [ERROR] kernel_entry build failed & pause & exit /b 1 )

echo [4/5] Building kernel objects ...
"%NASM_EXE%" -f elf32 kernel\isr_asm.asm -o build\isr_asm.o
if errorlevel 1 ( echo [ERROR] isr_asm build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c kernel\terminal.c -o build\terminal.o
if errorlevel 1 ( echo [ERROR] terminal.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\pic.c -o build\pic.o
if errorlevel 1 ( echo [ERROR] pic.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\idt.c -o build\idt.o
if errorlevel 1 ( echo [ERROR] idt.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\isr.c -o build\isr.o
if errorlevel 1 ( echo [ERROR] isr.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\keyboard.c -o build\keyboard.o
if errorlevel 1 ( echo [ERROR] keyboard.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\mouse.c -o build\mouse.o
if errorlevel 1 ( echo [ERROR] mouse.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\timer.c -o build\timer.o
if errorlevel 1 ( echo [ERROR] timer.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c gui\graphics.c -o build\graphics.o
if errorlevel 1 ( echo [ERROR] graphics.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\font.c -o build\font.o
if errorlevel 1 ( echo [ERROR] font.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\cursor.c -o build\cursor.o
if errorlevel 1 ( echo [ERROR] cursor.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\theme.c -o build\theme.o
if errorlevel 1 ( echo [ERROR] theme.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\window.c -o build\window.o
if errorlevel 1 ( echo [ERROR] window.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\wm.c -o build\wm.o
if errorlevel 1 ( echo [ERROR] wm.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\event.c -o build\event.o
if errorlevel 1 ( echo [ERROR] event.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\event_handler.c -o build\event_handler.o
if errorlevel 1 ( echo [ERROR] event_handler.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c gui\widget.c -o build\widget.o
if errorlevel 1 ( echo [ERROR] widget.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\button.c -o build\button.o
if errorlevel 1 ( echo [ERROR] button.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\label.c -o build\label.o
if errorlevel 1 ( echo [ERROR] label.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\textbox.c -o build\textbox.o
if errorlevel 1 ( echo [ERROR] textbox.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\checkbox.c -o build\checkbox.o
if errorlevel 1 ( echo [ERROR] checkbox.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -DYOUZINI_STAGE4C -c kernel\kernel.c -o build\kernel.o
if errorlevel 1 ( echo [ERROR] kernel.c build failed & pause & exit /b 1 )

echo [5/5] Linking kernel ...
"%LD_EXE%" -T boot\linker.ld -o build\kernel.bin --oformat binary ^
 build\kernel_entry.o ^
 build\isr_asm.o ^
 build\terminal.o ^
 build\pic.o ^
 build\idt.o ^
 build\isr.o ^
 build\keyboard.o ^
 build\mouse.o ^
 build\timer.o ^
 build\graphics.o ^
 build\font.o ^
 build\cursor.o ^
 build\theme.o ^
 build\window.o ^
 build\wm.o ^
 build\event.o ^
 build\event_handler.o ^
 build\widget.o ^
 build\button.o ^
 build\label.o ^
 build\textbox.o ^
 build\checkbox.o ^
 build\kernel.o
if errorlevel 1 ( echo [ERROR] Link failed & pause & exit /b 1 )

set "IMG4C=build\youzini_stage4c.img"
echo [MERGE] Creating disk image %IMG4C% ...
if exist "%IMG4C%" del /f /q "%IMG4C%" >nul 2>nul
copy /b build\boot.bin "%IMG4C%" >nul
copy /b "%IMG4C%" + build\loader.bin "%IMG4C%" >nul
copy /b "%IMG4C%" + build\kernel.bin "%IMG4C%" >nul

powershell -NoProfile -Command "try { $path='%IMG4C%'; $size=(Get-Item $path).Length; $target=1474560; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($path,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } } } catch { Write-Host '[ERROR] Failed to pad image:' $_.Exception.Message; exit 1 }"
if errorlevel 1 ( pause & exit /b 1 )

echo.
echo [OK] Done (stage4c)
echo   Outputs:
echo   - build\boot.bin
echo   - build\loader.bin
echo   - build\kernel.bin
echo   - %IMG4C%
echo.
pause
endlocal
exit /b 0

:stage3c
REM ------------------------------------------
REM Stage 3C: mouse driver + cursor
REM ------------------------------------------

set "GCC_EXE="
for /f "delims=" %%I in ('where i686-elf-gcc 2^>nul') do if not defined GCC_EXE set "GCC_EXE=%%I"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc.exe" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc.exe"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc"

set "LD_EXE="
for /f "delims=" %%I in ('where i686-elf-ld 2^>nul') do if not defined LD_EXE set "LD_EXE=%%I"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld.exe" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld.exe"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld"

if not defined GCC_EXE ( echo [ERROR] i686-elf-gcc not found & pause & exit /b 1 )
if not defined LD_EXE ( echo [ERROR] i686-elf-ld not found & pause & exit /b 1 )

echo [1/5] Assembling boot\boot.asm ...
"%NASM_EXE%" -f bin boot\boot.asm -o build\boot.bin
if errorlevel 1 ( echo [ERROR] boot.asm build failed & pause & exit /b 1 )

echo [2/5] Assembling boot\loader.asm ...
"%NASM_EXE%" -f bin boot\loader.asm -o build\loader.bin
if errorlevel 1 ( echo [ERROR] loader.asm build failed & pause & exit /b 1 )

powershell -NoProfile -Command "$p='build\\loader.bin'; $target=8192; $size=(Get-Item $p).Length; if($size -gt $target){ Write-Host '[ERROR] loader.bin too large:' $size '>' $target; exit 1 }; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($p,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } }"
if errorlevel 1 ( pause & exit /b 1 )

echo [3/5] Assembling kernel\kernel_entry.asm ...
"%NASM_EXE%" -f elf32 kernel\kernel_entry.asm -o build\kernel_entry.o
if errorlevel 1 ( echo [ERROR] kernel_entry build failed & pause & exit /b 1 )

echo [4/5] Building kernel objects ...
"%NASM_EXE%" -f elf32 kernel\isr_asm.asm -o build\isr_asm.o
if errorlevel 1 ( echo [ERROR] isr_asm build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c kernel\terminal.c -o build\terminal.o
if errorlevel 1 ( echo [ERROR] terminal.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\pic.c -o build\pic.o
if errorlevel 1 ( echo [ERROR] pic.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\idt.c -o build\idt.o
if errorlevel 1 ( echo [ERROR] idt.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\isr.c -o build\isr.o
if errorlevel 1 ( echo [ERROR] isr.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\keyboard.c -o build\keyboard.o
if errorlevel 1 ( echo [ERROR] keyboard.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\mouse.c -o build\mouse.o
if errorlevel 1 ( echo [ERROR] mouse.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c gui\graphics.c -o build\graphics.o
if errorlevel 1 ( echo [ERROR] graphics.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\font.c -o build\font.o
if errorlevel 1 ( echo [ERROR] font.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\text.c -o build\text.o
if errorlevel 1 ( echo [ERROR] text.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\cursor.c -o build\cursor.o
if errorlevel 1 ( echo [ERROR] cursor.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -DYOUZINI_STAGE3C -c kernel\kernel.c -o build\kernel.o
if errorlevel 1 ( echo [ERROR] kernel.c build failed & pause & exit /b 1 )

echo [5/5] Linking kernel ...
"%LD_EXE%" -T boot\linker.ld -o build\kernel.bin --oformat binary ^
 build\kernel_entry.o ^
 build\isr_asm.o ^
 build\terminal.o ^
 build\pic.o ^
 build\idt.o ^
 build\isr.o ^
 build\keyboard.o ^
 build\mouse.o ^
 build\graphics.o ^
 build\font.o ^
 build\text.o ^
 build\cursor.o ^
 build\kernel.o
if errorlevel 1 ( echo [ERROR] Link failed & pause & exit /b 1 )

set "IMG3C=build\youzini_stage3c.img"
echo [MERGE] Creating disk image %IMG3C% ...
if exist "%IMG3C%" del /f /q "%IMG3C%" >nul 2>nul
copy /b build\boot.bin "%IMG3C%" >nul
copy /b "%IMG3C%" + build\loader.bin "%IMG3C%" >nul
copy /b "%IMG3C%" + build\kernel.bin "%IMG3C%" >nul

powershell -NoProfile -Command "try { $path='%IMG3C%'; $size=(Get-Item $path).Length; $target=1474560; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($path,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } } } catch { Write-Host '[ERROR] Failed to pad image:' $_.Exception.Message; exit 1 }"
if errorlevel 1 ( pause & exit /b 1 )

echo.
echo [OK] Done (stage3c)
echo   Outputs:
echo   - build\boot.bin
echo   - build\loader.bin
echo   - build\kernel.bin
echo   - %IMG3C%
echo.
pause
endlocal
exit /b 0
exit /b 0

:stage3b
REM ------------------------------------------
REM Stage 3B: graphics + font/text rendering
REM ------------------------------------------

set "GCC_EXE="
for /f "delims=" %%I in ('where i686-elf-gcc 2^>nul') do if not defined GCC_EXE set "GCC_EXE=%%I"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc.exe" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc.exe"
if not defined GCC_EXE if exist "tools\cross\bin\i686-elf-gcc" set "GCC_EXE=%CD%\tools\cross\bin\i686-elf-gcc"

set "LD_EXE="
for /f "delims=" %%I in ('where i686-elf-ld 2^>nul') do if not defined LD_EXE set "LD_EXE=%%I"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld.exe" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld.exe"
if not defined LD_EXE if exist "tools\cross\bin\i686-elf-ld" set "LD_EXE=%CD%\tools\cross\bin\i686-elf-ld"

if not defined GCC_EXE ( echo [ERROR] i686-elf-gcc not found & pause & exit /b 1 )
if not defined LD_EXE ( echo [ERROR] i686-elf-ld not found & pause & exit /b 1 )

echo [1/5] Assembling boot\boot.asm ...
"%NASM_EXE%" -f bin boot\boot.asm -o build\boot.bin
if errorlevel 1 ( echo [ERROR] boot.asm build failed & pause & exit /b 1 )

echo [2/5] Assembling boot\loader.asm ...
"%NASM_EXE%" -f bin boot\loader.asm -o build\loader.bin
if errorlevel 1 ( echo [ERROR] loader.asm build failed & pause & exit /b 1 )

powershell -NoProfile -Command "$p='build\\loader.bin'; $target=8192; $size=(Get-Item $p).Length; if($size -gt $target){ Write-Host '[ERROR] loader.bin too large:' $size '>' $target; exit 1 }; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($p,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } }"
if errorlevel 1 ( pause & exit /b 1 )

echo [3/5] Assembling kernel\kernel_entry.asm ...
"%NASM_EXE%" -f elf32 kernel\kernel_entry.asm -o build\kernel_entry.o
if errorlevel 1 ( echo [ERROR] kernel_entry build failed & pause & exit /b 1 )

echo [4/5] Building kernel objects ...
"%NASM_EXE%" -f elf32 kernel\isr_asm.asm -o build\isr_asm.o
if errorlevel 1 ( echo [ERROR] isr_asm build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c kernel\terminal.c -o build\terminal.o
if errorlevel 1 ( echo [ERROR] terminal.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\pic.c -o build\pic.o
if errorlevel 1 ( echo [ERROR] pic.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\idt.c -o build\idt.o
if errorlevel 1 ( echo [ERROR] idt.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c kernel\isr.c -o build\isr.o
if errorlevel 1 ( echo [ERROR] isr.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c drivers\keyboard.c -o build\keyboard.o
if errorlevel 1 ( echo [ERROR] keyboard.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -c gui\graphics.c -o build\graphics.o
if errorlevel 1 ( echo [ERROR] graphics.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\font.c -o build\font.o
if errorlevel 1 ( echo [ERROR] font.c build failed & pause & exit /b 1 )
"%GCC_EXE%" -ffreestanding -m32 -c gui\text.c -o build\text.o
if errorlevel 1 ( echo [ERROR] text.c build failed & pause & exit /b 1 )

"%GCC_EXE%" -ffreestanding -m32 -DYOUZINI_STAGE3B -c kernel\kernel.c -o build\kernel.o
if errorlevel 1 ( echo [ERROR] kernel.c build failed & pause & exit /b 1 )

echo [5/5] Linking kernel ...
"%LD_EXE%" -T boot\linker.ld -o build\kernel.bin --oformat binary ^
 build\kernel_entry.o ^
 build\isr_asm.o ^
 build\terminal.o ^
 build\pic.o ^
 build\idt.o ^
 build\isr.o ^
 build\keyboard.o ^
 build\graphics.o ^
 build\font.o ^
 build\text.o ^
 build\kernel.o
if errorlevel 1 ( echo [ERROR] Link failed & pause & exit /b 1 )

set "IMG3B=build\youzini_stage3b.img"
echo [MERGE] Creating disk image %IMG3B% ...
if exist "%IMG3B%" del /f /q "%IMG3B%" >nul 2>nul
copy /b build\boot.bin "%IMG3B%" >nul
copy /b "%IMG3B%" + build\loader.bin "%IMG3B%" >nul
copy /b "%IMG3B%" + build\kernel.bin "%IMG3B%" >nul

powershell -NoProfile -Command "try { $path='%IMG3B%'; $size=(Get-Item $path).Length; $target=1474560; if($size -lt $target){ $pad=$target-$size; $fs=[IO.File]::Open($path,[IO.FileMode]::Append,[IO.FileAccess]::Write,[IO.FileShare]::Read); try{ $zeros = New-Object byte[] $pad; $fs.Write($zeros,0,$zeros.Length) } finally { $fs.Dispose() } } } catch { Write-Host '[ERROR] Failed to pad image:' $_.Exception.Message; exit 1 }"
if errorlevel 1 ( pause & exit /b 1 )

echo.
echo [OK] Done (stage3b)
echo   Outputs:
echo   - build\boot.bin
echo   - build\loader.bin
echo   - build\kernel.bin
echo   - %IMG3B%
echo.
pause
endlocal
