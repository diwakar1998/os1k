#!/bin/bash
set -xue

QEMU=qemu-system-riscv32
BUILD_DIR=build

# Compiler and flags to be used
CC=clang
CFLAGS="-std=c11 -O2 -g3 -Wall -Wextra --target=riscv32 -ffreestanding -nostdlib"

# Create build directory if it doesn't exist
mkdir -p $BUILD_DIR

# Build the kernel
$CC $CFLAGS -Wl,-Tkernel.ld -Wl,-Map=$BUILD_DIR/kernel.map -o $BUILD_DIR/kernel.elf \
    kernel.c common.c

# Start QEMU
$QEMU -machine virt -bios default -nographic -serial mon:stdio --no-reboot \
    -d unimp,guest_errors,int,cpu_reset -D $BUILD_DIR/qemu.log \
    -kernel $BUILD_DIR/kernel.elf
