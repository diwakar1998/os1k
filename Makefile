QEMU     = qemu-system-riscv32

# Optional flag sets ram size to linker script's RAM boundaries
QEMU_COMMON = -machine virt \
			  -cpu max	\
              -bios none \
              -m 128M \
              -smp 1 \
              -nographic \
              -serial mon:stdio \
              --no-reboot

QEMU_DEBUG = -d unimp,guest_errors,int,cpu_reset \
             -D $(BUILD)/qemu.log

CC       = clang
OBJCOPY  = /usr/bin/llvm-objcopy
BUILD    = build
INC_DIR  = include

CFLAGS   = -std=c11 -O2 -g3 -Wall -Wextra --target=riscv32 -ffreestanding -nostdlib -I$(INC_DIR)

KERNEL_SRCS = kernel/boot.c \
              kernel/kernel.c \
              kernel/mm.c \
              kernel/proc.c \
              kernel/timer.c \
              kernel/trap.c \
              kernel/uart.c \
              lib/common.c

USER_SRCS   = user/shell.c \
              user/user.c \
              lib/common.c

KERNEL_HDRS = $(INC_DIR)/kernel.h $(INC_DIR)/common.h
USER_HDRS   = $(INC_DIR)/user.h $(INC_DIR)/common.h

.PHONY: all run debug clean

all: $(BUILD)/kernel.elf

# 1. Build user shell ELF -> raw binary -> linkable object
$(BUILD)/shell.elf: $(USER_SRCS) $(USER_HDRS) user.ld | $(BUILD)
	$(CC) $(CFLAGS) -Wl,-Tuser.ld -Wl,-Map=$(BUILD)/shell.map -o $@ $(USER_SRCS)

$(BUILD)/shell.bin: $(BUILD)/shell.elf
	$(OBJCOPY) --set-section-flags .bss=alloc,contents -O binary $< $@

$(BUILD)/shell.bin.o: $(BUILD)/shell.bin
	cd $(BUILD) && $(OBJCOPY) -Ibinary -Oelf32-littleriscv shell.bin shell.bin.o

# 2. Build kernel ELF with embedded shell binary
$(BUILD)/kernel.elf: $(KERNEL_SRCS) $(KERNEL_HDRS) $(BUILD)/shell.bin.o kernel.ld | $(BUILD)
	$(CC) $(CFLAGS) -Wl,-Tkernel.ld -Wl,-Map=$(BUILD)/kernel.map -o $@ $(KERNEL_SRCS) $(BUILD)/shell.bin.o

$(BUILD):
	mkdir -p $(BUILD)

# 3. Run in QEMU
run: $(BUILD)/kernel.elf
	$(QEMU) $(QEMU_COMMON) $(QEMU_DEBUG) -kernel $<

debug: $(BUILD)/kernel.elf
	$(QEMU) $(QEMU_COMMON) $(QEMU_DEBUG) \
		-s -S -kernel $<

clean:
	rm -rf $(BUILD)
