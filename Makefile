QEMU     = qemu-system-riscv32

QEMU_COMMON = -machine virt \
              -bios none \
              -m 128M \ # Optional flag sets ram size to linker script's RAM boundaries
              -smp 1 \
              -nographic \
              -serial mon:stdio \
              --no-reboot

QEMU_DEBUG = -d unimp,guest_errors,int,cpu_reset \
             -D $(BUILD)/qemu.log

CC       = clang
OBJCOPY  = /usr/bin/llvm-objcopy
BUILD    = build

CFLAGS   = -std=c11 -O2 -g3 -Wall -Wextra --target=riscv32 -ffreestanding -nostdlib

KERNEL_SRCS = kernel.c common.c
USER_SRCS   = shell.c user.c common.c

.PHONY: all run clean

all: $(BUILD)/kernel.elf

# 1. Build user shell ELF -> raw binary -> linkable object
$(BUILD)/shell.elf: $(USER_SRCS) user.h common.h user.ld | $(BUILD)
	$(CC) $(CFLAGS) -Wl,-Tuser.ld -Wl,-Map=$(BUILD)/shell.map -o $@ $(USER_SRCS)

$(BUILD)/shell.bin: $(BUILD)/shell.elf
	$(OBJCOPY) --set-section-flags .bss=alloc,contents -O binary $< $@

$(BUILD)/shell.bin.o: $(BUILD)/shell.bin
	cd $(BUILD) && $(OBJCOPY) -Ibinary -Oelf32-littleriscv shell.bin shell.bin.o

# 2. Build kernel ELF with embedded shell binary
$(BUILD)/kernel.elf: $(KERNEL_SRCS) kernel.h common.h $(BUILD)/shell.bin.o kernel.ld | $(BUILD)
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
