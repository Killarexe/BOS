#include "disk.h"
#include "fat.h"
#include "stdio.h"
#include "string.h"

#define MEMORY_LOAD_KERNEL  ((void*)0x00030000)
#define MEMORY_LOAD_SIZE    0x00010000
#define MEMORY_KERNEL_ADDR  ((void*)0x00100000)

typedef void (*KernelStart)(uint16_t boot_drive);

void end() {
  printf("Please reboot your computer...\n");
  while (1);
}

void __attribute__((cdecl)) start(unsigned int boot_drive) {
  clrscr();

  printf("BOS Bootloader\n");

  printf("\tInitializing disk...\n");

  Disk disk;
  if (!disk_initialize(&disk, boot_drive)) {
    printf("\tFailed to init disk.\n");
    end();
  }

  printf("\tInitializing FAT system...\n");
  if (!FAT_initialize(&disk)) {
    printf("\tFailed to init FAT system.\n");
    end();
  }

  printf("\tOpening KERNEL.BIN...\n");
  uint8_t* kernel_load_buffer = (uint8_t*)MEMORY_LOAD_KERNEL;
  uint8_t* kernel = (uint8_t*)MEMORY_KERNEL_ADDR;

  FATFile* file = FAT_open(&disk, "/kernel.bin");
  uint32_t read;
  uint8_t* kernel_buffer = kernel;

  if (file == nullptr) {
    end();
  }

  printf("\tReading KERNEL.BIN...\n");

  while ((read = FAT_read(&disk, file, MEMORY_LOAD_SIZE, kernel_load_buffer))) {
    memcpy(kernel_buffer, kernel_load_buffer, read);
    kernel_buffer += read;
  }

  FAT_close(file);

  printf("\tStarting kernel...\n");

  KernelStart kernel_start = (KernelStart)kernel;
  kernel_start(boot_drive);
  
  end();
}
