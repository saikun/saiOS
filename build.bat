@echo off
setlocal

echo ====================================
echo Building for QEMU (VersatilePB)
echo ====================================
if not exist build\qemu mkdir build\qemu

arm-none-eabi-gcc -c -x assembler-with-cpp -mcpu=arm926ej-s -D TARGET_QEMU -g src/boot.s -o build/qemu/boot.o
arm-none-eabi-gcc -c -x assembler-with-cpp -mcpu=arm926ej-s -D TARGET_QEMU -g src/vectors.s -o build/qemu/vectors.o
arm-none-eabi-gcc -c -x assembler-with-cpp -mcpu=arm926ej-s -D TARGET_QEMU -g src/switch.s -o build/qemu/switch.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/uart.c -o build/qemu/uart.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/console.c -o build/qemu/console.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/intc_pl190.c -o build/qemu/intc_pl190.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/irq.c -o build/qemu/irq.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/timer_sp804.c -o build/qemu/timer_sp804.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/task.c -o build/qemu/task.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/lock.c -o build/qemu/lock.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/page.c -o build/qemu/page.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/str.c -o build/qemu/str.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/fs.c -o build/qemu/fs.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/mmu.c -o build/qemu/mmu.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/memdemo.c -o build/qemu/memdemo.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/demo.c -o build/qemu/demo.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/shell.c -o build/qemu/shell.o
arm-none-eabi-gcc -c -mcpu=arm926ej-s -D TARGET_QEMU -fno-builtin -g src/main.c -o build/qemu/main.o
arm-none-eabi-ld -T linker/qemu.ld build/qemu/boot.o build/qemu/vectors.o build/qemu/switch.o build/qemu/uart.o build/qemu/console.o build/qemu/intc_pl190.o build/qemu/irq.o build/qemu/timer_sp804.o build/qemu/task.o build/qemu/lock.o build/qemu/page.o build/qemu/str.o build/qemu/fs.o build/qemu/mmu.o build/qemu/memdemo.o build/qemu/demo.o build/qemu/shell.o build/qemu/main.o -o build/qemu/kernel.elf
arm-none-eabi-objcopy -O binary build/qemu/kernel.elf build/qemu/kernel.bin

echo ====================================
echo Building for Raspberry Pi 3 Model B+
echo ====================================
if not exist build\rpi3 mkdir build\rpi3

arm-none-eabi-gcc -c -x assembler-with-cpp -mcpu=cortex-a7 -D TARGET_RPI3 -g src/boot.s -o build/rpi3/boot.o
arm-none-eabi-gcc -c -x assembler-with-cpp -mcpu=cortex-a7 -D TARGET_RPI3 -g src/vectors.s -o build/rpi3/vectors.o
arm-none-eabi-gcc -c -x assembler-with-cpp -mcpu=cortex-a7 -D TARGET_RPI3 -g src/switch.s -o build/rpi3/switch.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/uart.c -o build/rpi3/uart.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/console.c -o build/rpi3/console.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/intc_bcm2837.c -o build/rpi3/intc_bcm2837.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/irq.c -o build/rpi3/irq.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/timer_bcm2837.c -o build/rpi3/timer_bcm2837.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/task.c -o build/rpi3/task.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/lock.c -o build/rpi3/lock.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/page.c -o build/rpi3/page.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/str.c -o build/rpi3/str.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/fs.c -o build/rpi3/fs.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/mmu.c -o build/rpi3/mmu.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/memdemo.c -o build/rpi3/memdemo.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/demo.c -o build/rpi3/demo.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/shell.c -o build/rpi3/shell.o
arm-none-eabi-gcc -c -mcpu=cortex-a7 -D TARGET_RPI3 -fno-builtin -g src/main.c -o build/rpi3/main.o
arm-none-eabi-ld -T linker/rpi3.ld build/rpi3/boot.o build/rpi3/vectors.o build/rpi3/switch.o build/rpi3/uart.o build/rpi3/console.o build/rpi3/intc_bcm2837.o build/rpi3/irq.o build/rpi3/timer_bcm2837.o build/rpi3/task.o build/rpi3/lock.o build/rpi3/page.o build/rpi3/str.o build/rpi3/fs.o build/rpi3/mmu.o build/rpi3/memdemo.o build/rpi3/demo.o build/rpi3/shell.o build/rpi3/main.o -o build/rpi3/kernel7.elf
arm-none-eabi-objcopy -O binary build/rpi3/kernel7.elf build/rpi3/kernel7.img

echo.
echo ====================================
echo Build completed successfully!
echo QEMU Binary: build\qemu\kernel.bin
echo RPi3 Binary: build\rpi3\kernel7.img
echo ====================================
echo [Note for Raspberry Pi 3]
echo Please copy the following files to the boot partition of your SD card:
echo 1. build\rpi3\kernel7.img
echo 2. All files in rpi3_sd (firmware and config.txt)
