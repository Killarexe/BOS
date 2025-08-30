BUILD_DIR ?= build
GROUP_BUILD_DIR = $(BUILD_DIR)/kernel

ASM = i686-elf-as
CC = i686-elf-gcc

CFLAGS = -g -ffreestanding -nostdlib -fno-builtin -fno-stack-protector -I .
LINKFLAGS = -T linker.ld -nostdlib

rwildcard=$(wildcard $1$2) $(foreach d,$(wildcard $1*),$(call rwildcard,$d/,$2))

C_SOURCES = $(call rwildcard,./,*.c)
ASM_SOURCES = $(call rwildcard,./,*.asm)

OBJECTS_C=$(patsubst %.c, $(GROUP_BUILD_DIR)/c/%.o, $(C_SOURCES))
OBJECTS_ASM=$(patsubst %.asm, $(GROUP_BUILD_DIR)/asm/%.o, $(ASM_SOURCES))

.PHONY: all load clean make_dirs

all: load

load: $(GROUP_BUILD_DIR)/kernel.bin

$(GROUP_BUILD_DIR)/kernel.bin: $(OBJECTS_C) $(OBJECTS_ASM)
	@echo "Linking kernel.bin..."
	@$(CC) $(LINKFLAGS) -Wl,-Map=$(BUILD_DIR)/kernel.map -o $(GROUP_BUILD_DIR)/kernel.elf $^ -lgcc
	@i686-elf-objcopy -O binary $(GROUP_BUILD_DIR)/kernel.elf $@

$(GROUP_BUILD_DIR)/c/%.o: %.c
	@echo "Compiling $^..."
	@mkdir -p $(@D)
	@$(CC) $(CFLAGS) -c -o $@ $^

$(GROUP_BUILD_DIR)/asm/%.o: %.asm
	@echo "Compiling $^..."
	@mkdir -p $(@D)
	@$(ASM) --32 -o $@ $^ 

make_dirs:
	@mkdir -p $(GROUP_BUILD_DIR)

clean:
	@rm -rf $(GROUP_BUILD_DIR)/*
