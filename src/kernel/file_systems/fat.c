#include "fat.h"
#include "../drivers/disk.h"
#include "math.h"
#include "stdio.h"
#include "string.h"
#include "ctype.h"
#include "stdbool.h"

FATData* data;
uint8_t* fat = (void*)0;
uint32_t data_section_lba;

bool FAT_read_boot_sector(Disk* disk) {
  return disk->read(0, data->boot_sector, 512, disk);
}

bool FAT_read_fat(Disk* disk) {
  return disk_read(disk, data->boot_sector.fat.reserved_sectors, data->boot_sector.fat.sectors_per_fat, fat);
}

bool FAT_initialize(Disk* disk) {
  data = (FATData*)MEMORY_FAT_ADDRESS;

  if (!FAT_read_boot_sector(disk)) {
    printf("\tFAT Error: Failed to read boot sector.\n");
    return false;
  }

  fat = (uint8_t*)data + sizeof(FATData);
  uint32_t fat_size = data->boot_sector.fat.bytes_per_sector * data->boot_sector.fat.sectors_per_fat;
  if (sizeof(FATData) + fat_size >= MEMORY_FAT_SIZE) {
    printf("\tFAT Error: Not enough memory to read FAT!\nRequired %lu bytes, only have %u bytes.\n", sizeof(FATData) + fat_size, MEMORY_FAT_SIZE);
    return false;
  }

  if (!FAT_read_fat(disk)) {
    printf("\tFAT Error: Failed to read FAT.\n");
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
    printf("\tFAT error: Failed to read root directory.\n");
    return false;
  }

  uint32_t root_directory_sectors = (root_directory_size + data->boot_sector.fat.bytes_per_sector - 1) / data->boot_sector.fat.bytes_per_sector;
  data_section_lba = root_directory_lba + root_directory_sectors;

  for (uint8_t i = 0; i < MAX_FILE_HANDLES; i++) {
    data->opened_files[i].opened = false;
  }

  return true;
}

uint32_t FAT_cluster_to_lba(uint32_t cluster) {
  return data_section_lba + (cluster - 2) * data->boot_sector.fat.sectors_per_cluster;
}

FATFile* FAT_open_entry(Disk* disk, FATDirectoryEntry* entry) {
  int handle = -1;
  for (int i = 0; i < MAX_FILE_HANDLES && handle < 0; i++) {
    if (!data->opened_files[i].opened) {
      handle = i;
    }
  }

  if (handle < 0) {
    printf("\tFAT Error: Failed to open directory entry. Out of file handles\n");
    return nullptr;
  }

  FATFileData* file_data = &data->opened_files[handle];
  file_data->file.handle = handle;
  file_data->file.is_directory = (entry->attributes & FAT_ATTRIBUTE_DIRECTORY) != 0;
  file_data->file.position = 0;
  file_data->file.size = entry->size;
  file_data->first_cluster = entry->first_cluster_low + ((uint32_t)entry->first_cluster_high << 16);
  file_data->current_cluster = file_data->first_cluster;
  file_data->current_sector_in_cluster = 0;

  uint32_t file_lba = FAT_cluster_to_lba(file_data->current_cluster);
  if (!disk_read(disk, file_lba, 1, file_data->buffer)) {
    printf(
      "\tFAT Error: Failed to open directory entry.\nRead error at cluster %u & lba %u for file \"%s\".\n",
      file_data->current_cluster,
      file_lba,
      entry->name
    );
    return nullptr;
  }

  file_data->opened = true;
  return &file_data->file;
}

uint32_t FAT_get_next_cluster(uint32_t current_cluster) {
  uint32_t fat_index = current_cluster * 3 / 2;
  
  if (current_cluster % 2 == 0) {
    return (*(uint16_t*)(fat + fat_index)) & 0x0FFF;
  } 

  return (*(uint16_t*)(fat + fat_index)) >> 4;
}


uint32_t FAT_read(Disk *disk, FATFile *file, unsigned int byte_count, void *data_out) {
  FATFileData* file_data = (file->handle == ROOT_DIRECTORY_HANDLE) ? &data->root_directory : &data->opened_files[file->handle];
  uint8_t* result = (uint8_t*)data_out;

  if (!file_data->file.is_directory || (file_data->file.is_directory && file_data->file.size != 0)) {
    byte_count = min(byte_count, file_data->file.size - file_data->file.position);
  }

  while (byte_count > 0) {
    uint32_t left_in_buffer = SECTOR_SIZE - (file_data->file.position % SECTOR_SIZE);
    uint32_t take = min(byte_count, left_in_buffer);

    memcpy(result, file_data->buffer + file_data->file.position % SECTOR_SIZE, take);
    result += take;
    file_data->file.position += take;
    byte_count -= take;

    if (left_in_buffer == take) {
      if (file_data->file.handle == ROOT_DIRECTORY_HANDLE) {
        file_data->current_cluster++;
        
        if (!disk_read(disk, file_data->current_cluster, 1, file_data->buffer)) {
          printf("\tFAT Error: Failed to read root directory.\n");
          break;
        }
      } else {
        if (++file_data->current_sector_in_cluster >= data->boot_sector.fat.sectors_per_cluster) {
          file_data->current_sector_in_cluster = 0;
          file_data->current_cluster = FAT_get_next_cluster(file_data->current_cluster);
        }

        if (file_data->current_cluster >= 0xFF8) {
          file_data->file.size = file_data->file.position;
          break;
        }

        if (!disk_read(disk, FAT_cluster_to_lba(file_data->current_cluster) + file_data->current_sector_in_cluster, 1, file_data->buffer)) {
          printf("\tFAT Error: Failed to read file.\n");
          break;
        }
      }
    }
  }

  return result - (uint8_t*)data_out;
}

bool FAT_read_entry(Disk *disk, FATFile *file, FATDirectoryEntry *directory_entry) {
  return FAT_read(disk, file, sizeof(FATDirectoryEntry), directory_entry) == sizeof(FATDirectoryEntry);
}

void FAT_close(FATFile *file) {
  if (file->handle == ROOT_DIRECTORY_HANDLE) {
    file->position = 0;
    data->root_directory.current_cluster = data->root_directory.first_cluster;
  } else {
    data->opened_files[file->handle].opened = false;
  }
}

bool FAT_find_file(Disk* disk, FATFile* file, const char* name, FATDirectoryEntry* directory_entry_out) {
  char file_name[12];
  FATDirectoryEntry entry;

  memset(file_name, ' ', sizeof(file_name));
  file_name[11] = '\0';

  const char* extension = strchr(name, '.');
  if (extension == nullptr) {
    extension = name + 11;
  }

  for (uint8_t i = 0; i < 8 && name[i] && name + i < extension; i++) {
    file_name[i] = toupper(name[i]);
  }

  if (extension != name + 11) {
    for (uint8_t i = 0; i < 3 && extension[i + 1]; i++) {
      file_name[i + 8] = toupper(extension[i + 1]);
    }
  }

  while (FAT_read_entry(disk, file, &entry)) {
    if (!memcmp(file_name, entry.name, 11)) {
      *directory_entry_out = entry;
      return true;
    }
  }

  return false;
}

FATFile* FAT_open(Disk* disk, const char* path) {
  char file_path[MAX_PATH_SIZE];
  
  if (path[0] == '/') {
    path++;
  }

  FATFile* result = &data->root_directory.file;

  while (*path) {
    bool is_last = false;

    const char* delimiter = strchr(path, '/');
    if (delimiter != nullptr) {
      memcpy(file_path, path, delimiter - path);
      file_path[delimiter - path + 1] = '\0';
      path = delimiter + 1;
    } else {
      unsigned length = strlen(path);
      memcpy(file_path, path, length);
      file_path[length + 1] = '\0';
      path += length;
      is_last = true;
    }

    FATDirectoryEntry entry;
    if (FAT_find_file(disk, result, file_path, &entry)) {
      FAT_close(result);

      if (!is_last && (entry.attributes & FAT_ATTRIBUTE_DIRECTORY) == 0) {
        printf("\tFAT Error: \"%s\" is not a directory.\n", file_path);
        return nullptr;
      }

      result = FAT_open_entry(disk, &entry);
    } else {
      FAT_close(result);
      printf("\tFAT Error: \"%s\" not found.\n", file_path);
      return nullptr;
    }
  }

  return result;
}
