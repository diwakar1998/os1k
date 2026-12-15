#!/bin/bash
set -xue

QEMU=qemu-system-riscv32
BUILD_DIR=build
OBJCOPY=/usr/bin/llvm-objcopy

# Compiler and flags to be used
CC=clang
CFLAGS="-std=c11 -O2 -g3 -Wall -Wextra --target=riscv32 -ffreestanding -nostdlib"

# Create build directory if it doesn't exist
mkdir -p $BUILD_DIR

# Build the shell (application)
$CC $CFLAGS -Wl,-Tuser.ld -Wl,-Map=shell.map -o $BUILD_DIR/shell.elf shell.c user.c common.c
$OBJCOPY --set-section-flags .bss=alloc,contents -O binary $BUILD_DIR/shell.elf $BUILD_DIR/shell.bin
$OBJCOPY -Ibinary -Oelf32-littleriscv $BUILD_DIR/shell.bin $BUILD_DIR/shell.bin.o

# Build the kernel
$CC $CFLAGS -Wl,-Tkernel.ld -Wl,-Map=$BUILD_DIR/kernel.map -o $BUILD_DIR/kernel.elf \
    kernel.c common.c $BUILD_DIR/shell.bin.o

# Start QEMU
$QEMU -machine virt -bios default -nographic -serial mon:stdio --no-reboot \
    -d unimp,guest_errors,int,cpu_reset -D $BUILD_DIR/qemu.log \
    -kernel $BUILD_DIR/kernel.elf
