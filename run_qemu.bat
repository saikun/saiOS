@echo off
setlocal
cd /d "%~dp0"

set "QEMU=qemu-system-arm"
where /q %QEMU% || set "QEMU=%ProgramFiles%\qemu\qemu-system-arm.exe"

echo Press Ctrl+A, then X to quit QEMU.
"%QEMU%" -M versatilepb -nographic -no-reboot -kernel build\qemu\kernel.bin
