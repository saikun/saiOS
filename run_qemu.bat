@echo off
setlocal
cd /d "%~dp0"

set "QEMU=qemu-system-arm"
where /q %QEMU% && goto run

rem Not in PATH: try the MSYS2 (UCRT64) and the standalone installer locations
set "QEMU=C:\msys64\ucrt64\bin\qemu-system-arm.exe"
if exist "%QEMU%" goto run
set "QEMU=%ProgramFiles%\qemu\qemu-system-arm.exe"
if exist "%QEMU%" goto run

echo qemu-system-arm was not found. See docs\development.md.
exit /b 1

:run

rem Without the QEMU monitor on this console, Ctrl+C quits QEMU directly
echo Press Ctrl+C to quit QEMU.
"%QEMU%" -M versatilepb -display none -monitor none -serial stdio -no-reboot -kernel build\qemu\kernel.bin
