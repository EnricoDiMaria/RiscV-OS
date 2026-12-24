CROSS_COMPILE ?= riscv64-elf-
CC = $(CROSS_COMPILE)gcc
OBJCOPY = $(CROSS_COMPILE)objcopy
HOST_CC ?= gcc

QEMU ?= qemu-system-riscv64
QEMU_CPU ?= rv64,zbb=true

RISCV_ARCH ?= rv64gc_zbb
RISCV_ABI ?= lp64d
RISCV_CODE_MODEL ?= medany

CFLAGS += -march=$(RISCV_ARCH) -mabi=$(RISCV_ABI) -mcmodel=$(RISCV_CODE_MODEL) -ffreestanding -nostdlib -fno-builtin -mstrict-align -g -Wall -Wextra -I.
LDFLAGS = -T linker/linker.ld -nostdlib -nostartfiles
HOST_CFLAGS = -std=c11 -Wall -Wextra -Werror -Wno-endif-labels -fno-builtin -I.

OBJ_DIR = build/obj
TEST_BIN = build/tests/test_common

KERNEL_OBJS = \
	$(OBJ_DIR)/arch/riscv/boot.o \
	$(OBJ_DIR)/arch/riscv/trap.o \
	$(OBJ_DIR)/kernel/kernel.o \
	$(OBJ_DIR)/kernel/kfunctions.o \
	$(OBJ_DIR)/drivers/plic.o \
	$(OBJ_DIR)/drivers/UART.o \
	$(OBJ_DIR)/lib/common.o \
	$(OBJ_DIR)/arch/riscv/switch.o \
	$(OBJ_DIR)/kernel/process.o \
	$(OBJ_DIR)/mm/virtual.o \
	$(OBJ_DIR)/lib/math.o \
	$(OBJ_DIR)/mm/allocator.o \
	$(OBJ_DIR)/mm/buddy.o

USER_OBJS = \
	$(OBJ_DIR)/user/shell.o \
	$(OBJ_DIR)/user/user.o \
	$(OBJ_DIR)/user/user_s.o

COMMON_OBJ = $(OBJ_DIR)/lib/common.o

all: kernel.elf

# Kernel
kernel.elf: $(KERNEL_OBJS) shell.bin.o
	$(CC) $(LDFLAGS) $(KERNEL_OBJS) shell.bin.o -lgcc -o kernel.elf

# User
shell.elf: $(USER_OBJS) $(COMMON_OBJ)
	$(CC) $(CFLAGS) -Wl,-Tlinker/user.ld -Wl,-Map=shell.map -o shell.elf $(USER_OBJS) $(COMMON_OBJ)

shell.bin: shell.elf
	$(OBJCOPY) --set-section-flags .bss=alloc,contents -O binary shell.elf shell.bin

shell.bin.o: shell.bin
	$(OBJCOPY) -I binary -O elf64-littleriscv shell.bin shell.bin.o

# C and assembly compilation
$(OBJ_DIR)/%.o: %.c
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: %.s
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c $< -o $@

# Host-side tests for code that does not depend on RISC-V hardware.
$(TEST_BIN): tests/test_common.c lib/common.c lib/math.c
	@mkdir -p $(@D)
	$(HOST_CC) $(HOST_CFLAGS) $^ -o $@

test: $(TEST_BIN)
	@$(TEST_BIN)
	@echo "All host-side tests passed."

run: kernel.elf
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -bios none -kernel kernel.elf -nographic

debug: kernel.elf
	$(QEMU) -machine virt -cpu $(QEMU_CPU) -nographic -bios none -kernel kernel.elf -s -S

clean:
	rm -rf build
	rm -f *.o *.elf *.bin *.map

.PHONY: all test run debug clean
