BUILD_DIR ?= build

LD = i686-elf-ld
ASM = i686-elf-as

GROUP_BUILD_DIR = $(BUILD_DIR)/bootloader/boot

.PHONY: all clean make_dirs

all: make_dirs boot

boot: $(GROUP_BUILD_DIR)/boot.bin

$(GROUP_BUILD_DIR)/boot.bin: boot.asm
	@echo "Compiling boot..."
	@$(ASM) $< -o $(GROUP_BUILD_DIR)/boot.o
	@$(LD) -Ttext=0x7C00 --oformat binary -o $@ $(GROUP_BUILD_DIR)/boot.o

make_dirs:
	@mkdir -p $(GROUP_BUILD_DIR)

clean:
	@echo "Removing boot..."
	@rm -rf $(GROUP_BUILD_DIR)/*
