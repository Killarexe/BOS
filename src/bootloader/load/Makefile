BUILD_DIR ?= build
GROUP_BUILD_DIR = $(BUILD_DIR)/bootloader/load

ASM = i686-elf-as
CC = i686-elf-gcc
LD = i686-elf-ld

CFLAGS = -std=c99 -g -ffreestanding -nostdlib -fno-builtin -fno-stack-protector
LINKFLAGS = -T linker.ld -nostdlib

C_SOURCES = $(wildcard *.c)
ASM_SOURCES = $(wildcard *.asm)
OBJECTS_C=$(patsubst %.c, $(GROUP_BUILD_DIR)/c/%.o, $(C_SOURCES))
OBJECTS_ASM=$(patsubst %.asm, $(GROUP_BUILD_DIR)/asm/%.o, $(ASM_SOURCES))

.PHONY: all load clean make_dirs

all: load

load: $(GROUP_BUILD_DIR)/load.bin

$(GROUP_BUILD_DIR)/load.bin: $(OBJECTS_C) $(OBJECTS_ASM)
	@echo "Linking load.bin..."
	@$(CC) $(LINKFLAGS) -Wl,-Map=$(BUILD_DIR)/load.map -o $(GROUP_BUILD_DIR)/load.elf $^ -lgcc
	@i686-elf-objcopy -O binary $(GROUP_BUILD_DIR)/load.elf $@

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
