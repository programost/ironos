AS      := nasm
CC      := gcc
LD      := ld
OBJCOPY := objcopy
QEMU    := qemu-system-i386

SRC_DIR    := core
BUILD_DIR  := build
ISO_DIR    := $(BUILD_DIR)/iso
OBJ_DIR    := $(BUILD_DIR)/obj

BOOT_BIN   := $(BUILD_DIR)/boot.bin
KERNEL_ELF := $(BUILD_DIR)/kernel.elf
KERNEL_BIN := $(BUILD_DIR)/kernel.bin
IMG        := $(BUILD_DIR)/os.img
ISO        := $(BUILD_DIR)/os.iso

LINKER     := linker.ld

BOOT_SRC := $(SRC_DIR)/boot/boot.asm

C_SOURCES := $(shell find $(SRC_DIR) -type f -name '*.c')
C_OBJECTS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(C_SOURCES))

ASM_SOURCES := $(filter-out $(BOOT_SRC),$(shell find $(SRC_DIR) -type f -name '*.asm'))
ASM_OBJECTS := $(patsubst $(SRC_DIR)/%.asm,$(OBJ_DIR)/%.o,$(ASM_SOURCES))


CFLAGS := -m32 -march=i386 -ffreestanding -fno-pie -fno-pic \
          -fno-stack-protector -fno-builtin -nostdlib -nostdinc \
          -fno-asynchronous-unwind-tables -fno-unwind-tables \
          -Wall -Wextra -O2 -I$(SRC_DIR)

ASFLAGS_ELF := -f elf32
ASFLAGS_BIN := -f bin

LDFLAGS := -m elf_i386 -T $(LINKER)

.PHONY: all disk iso run run-iso clean rebuild info help

all: $(IMG) $(ISO)

$(BOOT_BIN): $(BOOT_SRC)
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS_BIN) $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	@echo "  CC  $<"
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.asm
	@mkdir -p $(dir $@)
	@echo "  AS  $<"
	$(AS) $(ASFLAGS_ELF) $< -o $@

$(KERNEL_ELF): $(C_OBJECTS) $(ASM_OBJECTS) $(LINKER)
	@mkdir -p $(dir $@)
	@echo "  LD  $@"
	$(LD) $(LDFLAGS) $(C_OBJECTS) $(ASM_OBJECTS) -o $@

$(KERNEL_BIN): $(KERNEL_ELF)
	@echo "  OBJCOPY  $@"
	$(OBJCOPY) -O binary $< $@

$(IMG): $(BOOT_BIN) $(KERNEL_BIN)
	@mkdir -p $(dir $@)
	@dd if=/dev/zero of=$@ bs=512 count=2880 status=none
	@dd if=$(BOOT_BIN)   of=$@ bs=512 count=1 conv=notrunc status=none
	@dd if=$(KERNEL_BIN) of=$@ bs=512 seek=1  conv=notrunc status=none
	@echo "[OK] disk image: $@"

$(ISO): $(KERNEL_ELF)
	@mkdir -p $(ISO_DIR)/boot/grub
	@cp $(KERNEL_ELF) $(ISO_DIR)/boot/kernel.elf
	@printf 'set timeout=0\nset default=0\n\nmenuentry "Iron OS" {\n    multiboot /boot/kernel.elf\n    boot\n}\n' \
	    > $(ISO_DIR)/boot/grub/grub.cfg
	@grub-mkrescue -o $@ $(ISO_DIR) 2>/dev/null
	@echo "[OK] ISO: $@"

disk: $(IMG)
iso:  $(ISO)

run: $(IMG)
	$(QEMU) -drive format=raw,file=$(IMG) -no-reboot -no-shutdown

run-iso: $(ISO)
	$(QEMU) -cdrom $(ISO) -no-reboot -no-shutdown

clean:
	@rm -rf $(BUILD_DIR)
	@echo "[OK] $(BUILD_DIR)/ cleaned"

rebuild: clean all

info:
	@echo "SRC_DIR     = $(SRC_DIR)"
	@echo "BUILD_DIR   = $(BUILD_DIR)"
	@echo "C sources   = $(C_SOURCES)"
	@echo "C objects   = $(C_OBJECTS)"
	@echo "ASM sources = $(ASM_SOURCES)"
	@echo "ASM objects = $(ASM_OBJECTS)"

help:
	@echo "Iron OS build targets:"
	@echo "  all       build IMG + ISO  (default)"
	@echo "  disk      build floppy image only"
	@echo "  iso       build ISO only"
	@echo "  run       run floppy image in QEMU"
	@echo "  run-iso   run ISO in QEMU"
	@echo "  clean     remove build/"
	@echo "  rebuild   clean + all"
	@echo "  info      show discovered sources/objects"