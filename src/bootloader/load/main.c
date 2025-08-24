#include "disk.h"
#include "fat.h"
#include "stdio.h"

void end() {
  printf("Please reboot your computer...\n");
  while (1);
}

void __attribute__((cdecl)) start(unsigned int boot_drive) {
  clrscr();

  printf("Initializing disk n%i...\n", boot_drive);

  Disk disk;
  if (!disk_initialize(&disk, boot_drive)) {
    printf("Failed to init disk.\n");
    end();
  }

  printf("Initializing FAT system...");
  if (!FAT_initialize(&disk)) {
    printf("Failed to init FAT system.\n");
    end();
  }

  while (1);
}
