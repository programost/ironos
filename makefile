BUILD_DIR  := build
OBJ_DIR    := $(BUILD_DIR)/obj
ISO_DIR    := $(BUILD_DIR)/iso
KERNEL_ELF := $(BUILD_DIR)/kernel.elf
ISO        := $(BUILD_DIR)/os.iso

CC      := gcc
NASM    := nasm
QEMU    := qemu-system-i386
GRUB    := grub-mkrescue

CFLAGS := -m32 -march=i386 -ffreestanding -fno-pie -fno-pic \
          -fno-stack-protector -fno-builtin -nostdlib -nostdinc \
          -fno-asynchronous-unwind-tables -fno-unwind-tables \
          -Wall -Wextra -O2 -Icore -MMD -MP

NASM_ELF_FLAG := -f elf32

C_SOURCES    := $(shell find core -name '*.c')
ASM_ELF_SRCS := $(shell find core -name '*.asm')

C_OBJS   := $(patsubst core/%.c,$(OBJ_DIR)/%.o,$(C_SOURCES))
ASM_OBJS := $(patsubst core/%.asm,$(OBJ_DIR)/%.o,$(ASM_ELF_SRCS))
OBJS     := $(C_OBJS) $(ASM_OBJS)

.PHONY: all run clean

all: $(ISO)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(OBJ_DIR):
	@mkdir -p $(OBJ_DIR)

$(KERNEL_ELF): $(OBJS) linker.ld | $(BUILD_DIR)
	@echo "  LD  $@"
	@gcc -m32 -nostdlib -no-pie -ffreestanding -T linker.ld $(OBJS) -lgcc -o $@

$(ISO_DIR)/boot/kernel.elf: $(KERNEL_ELF) | $(BUILD_DIR)
	@mkdir -p $(ISO_DIR)/boot
	@cp $< $@

$(ISO_DIR)/boot/grub/grub.cfg: | $(BUILD_DIR)
	@mkdir -p $(ISO_DIR)/boot/grub
	@printf 'set timeout=5\nset default=0\n\nmenuentry "Iron OS" {\n    multiboot /boot/kernel.elf\n    boot\n}\n' > $@

$(ISO): $(ISO_DIR)/boot/kernel.elf $(ISO_DIR)/boot/grub/grub.cfg
	@echo "  ISO  $@"
	@$(GRUB) -o $@ $(ISO_DIR) || (rm -f $@ && exit 1)

$(OBJ_DIR)/%.o: core/%.c | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	@echo "  CC  $<"
	@$(CC) $(CFLAGS) -c $< -o $@

-include $(C_OBJS:.o=.d)

$(OBJ_DIR)/%.o: core/%.asm | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	@echo "  NASM(elf32) $<"
	@$(NASM) $(NASM_ELF_FLAG) $< -o $@

DISK ?= 

run: $(ISO)
	$(QEMU) -boot d -cdrom $(ISO) $(DISK)

clean:
	@rm -rf $(BUILD_DIR)
	@echo "[OK] build/ cleaned"