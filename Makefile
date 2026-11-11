NAME = BOS

ASM = i686-elf-as
CC = i686-elf-gcc
VM_EXEC = qemu-system-x86_64

SRC_DIR = src
BUILD_DIR = build

.PHONY: all floppy_image kernel bootloader clean make_dirs run

all: make_dirs floppy_image

floppy_image: $(BUILD_DIR)/$(NAME).img

$(BUILD_DIR)/$(NAME).img: bootloader kernel
	@echo "Creating floppy image..."
	@dd if=/dev/zero of=$@ bs=512 count=2880
	@mkfs.fat -F 12 -n "BOS" $@
	@dd if=$(BUILD_DIR)/bootloader/boot/boot.bin of=$@ conv=notrunc
	@mcopy -i $@ $(BUILD_DIR)/bootloader/load/load.bin "::load.bin"
	@mcopy -i $@ $(BUILD_DIR)/kernel/kernel.bin "::kernel.bin"
	@mcopy -i $@ test.txt "::test.txt"
	@echo "Compiling done!"


bootloader: boot load

boot: $(BUILD_DIR)/bootloader/boot/boot.bin

$(BUILD_DIR)/bootloader/boot/boot.bin: make_dirs
	@$(MAKE) -C $(SRC_DIR)/bootloader/boot BUILD_DIR=$(abspath $(BUILD_DIR))

load: $(BUILD_DIR)/bootloader/load/load.bin

$(BUILD_DIR)/bootloader/load/load.bin: make_dirs
	@$(MAKE) -C $(SRC_DIR)/bootloader/load BUILD_DIR=$(abspath $(BUILD_DIR))


kernel: $(BUILD_DIR)/kernel/kernel.bin

$(BUILD_DIR)/kernel/kernel.bin: make_dirs
	@$(MAKE) -C $(SRC_DIR)/kernel BUILD_DIR=$(abspath $(BUILD_DIR))

make_dirs:
	@echo "Creaiting build dirs..."
	@mkdir -p $(BUILD_DIR)

clean:
	@echo "Cleaning..."
	@$(MAKE) -C $(SRC_DIR)/bootloader/boot BUILD_DIR=$(abspath $(BUILD_DIR)) clean
	@$(MAKE) -C $(SRC_DIR)/bootloader/load BUILD_DIR=$(abspath $(BUILD_DIR)) clean
	@$(MAKE) -C $(SRC_DIR)/kernel BUILD_DIR=$(abspath $(BUILD_DIR)) clean
	@rm -rf $(BUILD_DIR)/*

run: $(BUILD_DIR)/$(NAME).img
	@echo "Executing..."
	#$(VM_EXEC) -audiodev sdl,id=pcspk -machine pcspk-audiodev=pcspk -hdd $<
	$(VM_EXEC) -audiodev sdl,id=pcspk -machine pcspk-audiodev=pcspk -drive id=disk,file=$<,if=none -device ahci,id=ahci -device ide-hd,drive=disk,bus=ahci.0
	#$(VM_EXEC) -audiodev sdl,id=pcspk -M pc -machine pcspk-audiodev=pcspk -drive id=usbstick,file=$<,if=none -usb -device usb-ehci,id=ehci -device usb-storage,drive=usbstick,bus=ehci.0 -device usb-tablet,bus=usb-bus.0
