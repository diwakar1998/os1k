QEMU     = qemu-system-riscv32

QEMU_COMMON = -machine virt \
              -cpu max \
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

USER_HDRS   = $(INC_DIR)/user.h $(INC_DIR)/common.h
KERNEL_HDRS = $(INC_DIR)/kernel.h $(INC_DIR)/common.h

# Every user program: one entry per user/<name>.c
USER_NAMES = shell process_a process_b process_c process_d
USER_OBJS  = $(USER_NAMES:%=$(BUILD)/%.bin.o)

# Keep intermediate .elf and .bin files (useful for debugging)
.SECONDARY:

.PHONY: all run debug clean

all: $(BUILD)/kernel.elf

# Build any user program from user/<name>.c
$(BUILD)/%.elf: user/%.c user/user.c lib/common.c $(USER_HDRS) user.ld | $(BUILD)
	$(CC) $(CFLAGS) -Wl,-Tuser.ld -Wl,-Map=$(BUILD)/$*.map -o $@ $< user/user.c lib/common.c

# Convert user ELFs to raw binaries
$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) --set-section-flags .bss=alloc,contents -O binary $< $@

# Convert raw binaries to linkable ELF objects
$(BUILD)/%.bin.o: $(BUILD)/%.bin
	cd $(BUILD) && $(OBJCOPY) -Ibinary -Oelf32-littleriscv $*.bin $*.bin.o

# Build kernel with all embedded user binaries
$(BUILD)/kernel.elf: $(KERNEL_SRCS) $(KERNEL_HDRS) $(USER_OBJS) kernel.ld | $(BUILD)
	$(CC) $(CFLAGS) -Wl,-Tkernel.ld -Wl,-Map=$(BUILD)/kernel.map -o $@ \
		$(KERNEL_SRCS) $(USER_OBJS)

$(BUILD):
	mkdir -p $(BUILD)

# Run in QEMU
run: $(BUILD)/kernel.elf
	$(QEMU) $(QEMU_COMMON) $(QEMU_DEBUG) -kernel $<

debug: $(BUILD)/kernel.elf
	$(QEMU) $(QEMU_COMMON) $(QEMU_DEBUG) \
		-s -S -kernel $<

clean:
	rm -rf $(BUILD)