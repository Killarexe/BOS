#include "fat12.h"
#include "stdio.h"
#include "../memory.h"

bool fat12_init(fat12_t* fat, Device* device) {
  if (!device->read) {
    printf("[ERROR]: Tried to read FAT12 system on a non readable device.\n");
    return false;
  }

  if (!device->read(device, 0, fat->data.boot_sector.boot_sector_bytes, 1)) {
    printf("[ERROR]: Failed to read boot sector.\n");
    return false;
  }

  uint32_t fat_size = fat->data.boot_sector.fat.bytes_per_sector * fat->data.boot_sector.fat.sectors_per_fat;
  fat->fat = memory_allocate(fat_size);
  if (!fat->fat) {
    memory_free(fat->fat);
    printf("[ERROR]: Not enough memory to read FAT device.\n");
    return false;
  }
  
  uint32_t address = fat->data.boot_sector.fat.reserved_sectors;
  uint32_t size = fat_size / 512;

  if (!device->read(device, address, fat->fat, size)) {
    printf("[ERROR]: Failed to read FAT.\n");
    return false;
  }

  uint32_t root_directory_address = fat->data.boot_sector.fat.reserved_sectors + fat->data.boot_sector.fat.sectors_per_fat * fat->data.boot_sector.fat.fat_count;
  uint32_t root_directory_size = sizeof(fat12_directory_entry_t) * fat->data.boot_sector.fat.directory_entry_count;

  fat->data.root_directory.file.handle = ROOT_DIRECTORY_HANDLE;
  fat->data.root_directory.file.is_directory = true;
  fat->data.root_directory.file.position = 0;
  fat->data.root_directory.file.size = root_directory_size;
  fat->data.root_directory.opened = true;
  fat->data.root_directory.current_cluster = root_directory_address;
  fat->data.root_directory.current_cluster = 0;

  if (!device->read(device, root_directory_address, fat->data.root_directory.buffer, 1)) {
    printf("[ERROR]:  Failed to read root directory.\n");
    return false;
  }

  uint32_t root_directory_sectors = (root_directory_size + fat->data.boot_sector.fat.bytes_per_sector - 1) / fat->data.boot_sector.fat.bytes_per_sector;
  fat->data_selection_address = root_directory_address + root_directory_sectors;

  for (uint8_t i = 0; i < MAX_FILE_HANDLES; i++) {
    fat->data.opened_files[i].opened = false;
  }

  fat->device = device;
  return true;
}

fat12_file_t* fat12_open(fat12_t* fat) {

}

uint32_t fat12_read(fat12_t* fat, const char* path) {

}

bool fat12_read_entry(fat12_t* fat, fat12_file_t* file, uint32_t byte_count, void* data_out) {

}

void fat12_close(fat12_t* fat, fat12_file_t* file) {

}

void fat12_deinit(fat12_t* fat) {
  memory_free(fat->fat);
}
