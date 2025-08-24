#include "fat.h"
#include "disk.h"
#include "stdio.h"

FATData* data;
uint8_t* fat = (void*)0;
uint32_t data_section_lba;

bool FAT_read_boot_sector(Disk* disk) {
  return disk_read(disk, 0, 1, data->boot_sector.boot_sector_bytes);
}

bool FAT_read_fat(Disk* disk) {
  return disk_read(disk, data->boot_sector.fat.reserved_sectors, data->boot_sector.fat.sectors_per_fat, fat);
}

bool FAT_initialize(Disk* disk) {
  data = (FATData*)MEMORY_FAT_ADDRESS;

  if (!FAT_read_boot_sector(disk)) {
    printf("FAT Error: Failed to read boot sector.\n");
    return false;
  }

  fat = (uint8_t*)data + sizeof(FATData);
  uint32_t fat_size = data->boot_sector.fat.bytes_per_sector * data->boot_sector.fat.sectors_per_fat;
  if (sizeof(FATData) + fat_size >= MEMORY_FAT_SIZE) {
    printf("FAT Error: Not enough memory to read FAT!\nRequired %lu bytes, only have %u bytes.\n", sizeof(FATData) + fat_size, MEMORY_FAT_SIZE);
    return false;
  }

  if (!FAT_read_fat(disk)) {
    printf("FAT Error: Failed to read FAT.\n");
    return false;
  }

  uint32_t root_directory_lba = data->boot_sector.fat.reserved_sectors + data->boot_sector.fat.sectors_per_fat * data->boot_sector.fat.fat_count;
  uint32_t root_directory_size = sizeof(FATDirectoryEntry) * data->boot_sector.fat.directory_entry_count;

  data->root_directory.file.handle = ROOT_DIRECTORY_HANDLE;
  data->root_directory.file.is_directory = true;
  data->root_directory.file.position = 0;
  data->root_directory.file.size = root_directory_size;
  data->root_directory.opened = true;
  data->root_directory.first_cluster = root_directory_lba;
  data->root_directory.current_cluster = root_directory_lba;
  data->root_directory.current_sector_in_cluster = 0;

  if (!disk_read(disk, root_directory_lba, 1, data->root_directory.buffer)) {
    printf("FAT error: Failed to read root directory.\n");
    return false;
  }

  uint32_t root_directory_sectors = (root_directory_size + data->boot_sector.fat.bytes_per_sector - 1) / data->boot_sector.fat.bytes_per_sector;
  data_section_lba = root_directory_lba + root_directory_sectors;

  for (uint8_t i = 0; i < MAX_FILE_HANDLES; i++) {
    data->opened_files[i].opened = false;
  }

  return true;
}
