#include "fat12.h"
#include "stdio.h"
#include "../memory.h"
#include "../string.h"
#include "../ctype.h"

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

uint32_t fat12_cluster_to_address(fat12_t* fat, uint32_t cluster) {
  return fat->data_selection_address + (cluster - 2) * fat->data.boot_sector.fat.sectors_per_cluster;
}

fat12_file_t* fat12_open_entry(fat12_t* fat, fat12_directory_entry_t* entry) {
  int handle = -1;
  for (int i = 0; i < MAX_FILE_HANDLES && handle < 0; i++) {
    if (!fat->data.opened_files[i].opened) {
      handle = i;
    }
  }

  if (handle < 0) {
    printf("[ERROR]: Failed to open directory entry, out of file handles.\n");
    return nullptr;
  }

  fat12_file_data_t* file_data = &fat->data.opened_files[handle];
  file_data->file.handle = handle;
  file_data->file.is_directory = (entry->attributes & FAT_ATTRIBUTE_DIRECTORY) != 0;
  file_data->file.position = 0;
  file_data->file.size = entry->size;
  file_data->first_cluster = entry->first_cluster_low + ((uint32_t)entry->first_cluster_high << 16);
  file_data->current_cluster = file_data->first_cluster;
  file_data->current_sector_in_cluster = 0;

  uint32_t file_address = fat12_cluster_to_address(fat, file_data->current_cluster);
  if (!fat->device->read(fat->device, file_address, file_data->buffer, 1)) {
    printf(
      "[ERROR]: Failed to open directory entry.\nRead error at cluster %u & lba %u for file \"%s\".\n",
      file_data->current_cluster,
      file_address,
      entry->name
    );
    return nullptr;
  }

  file_data->opened = true;
  return &file_data->file;
}

uint32_t fat12_get_next_cluster(fat12_t* fat, uint32_t current_cluster) {
  uint32_t fat_index = current_cluster * 3 / 2;

  if (current_cluster % 2 == 0) {
    return (*(uint16_t*)(fat->fat + fat_index)) & 0x0FFF;
  }

  return (*(uint16_t*)(fat->fat + fat_index)) >> 4;
}

uint32_t fat12_read(fat12_t* fat, fat12_file_t* file, uint32_t byte_count, void* data_out) {
  fat12_file_data_t* file_data = (file->handle == ROOT_DIRECTORY_HANDLE) ?
    &fat->data.root_directory : &fat->data.opened_files[file->handle];
  uint8_t* result = (uint8_t*)data_out;

  if (!file_data->file.is_directory || (file_data->file.is_directory && file_data->file.size != 0)) {
    uint32_t new_byte_count = file_data->file.size - file_data->file.position;
    byte_count = byte_count < new_byte_count ? byte_count : new_byte_count;
  }

  while (byte_count > 0) {
    uint32_t left_in_buffer = SECTOR_SIZE - (file_data->file.position % SECTOR_SIZE);
    uint32_t take = byte_count < left_in_buffer ? byte_count : left_in_buffer;

    memcpy(result, file_data->buffer + file_data->file.position % SECTOR_SIZE, take);
    result += take;
    file_data->file.position += take;
    byte_count -= take;

    if (left_in_buffer == take) {
      if (file_data->file.handle == ROOT_DIRECTORY_HANDLE) {
        file_data->current_cluster++;
        if (!fat->device->read(fat->device, file_data->current_cluster, file_data->buffer, 1)) {
          printf("[ERROR]: Failed to read root directory.\n");
          break;
        }
      } else {
        if (++file_data->current_sector_in_cluster >= fat->data.boot_sector.fat.sectors_per_cluster) {
          file_data->current_sector_in_cluster = 0;
          file_data->current_cluster = fat12_get_next_cluster(fat, file_data->current_cluster);
        }

        if (file_data->current_cluster >= 0xFF8) {
          file_data->file.size = file_data->file.position;
          break;
        }

        uint32_t file_address = fat12_cluster_to_address(fat, file_data->current_cluster) + file_data->current_cluster;
        if (!fat->device->read(fat->device, file_address, file_data->buffer, 1)) {
          printf("[ERROR]: Failed to read file.\n");
          break;
        }
      }
    }
  }

  return result - (uint8_t*)data_out;
}

bool fat12_read_entry(fat12_t* fat, fat12_file_t* file, fat12_directory_entry_t* directory) {
  return fat12_read(fat, file, sizeof(fat12_directory_entry_t), directory);
}

void fat12_close(fat12_t* fat, fat12_file_t* file) {
  if (file->handle == ROOT_DIRECTORY_HANDLE) {
    file->position = 0;
    fat->data.root_directory.current_cluster = fat->data.root_directory.first_cluster;
  } else {
    fat->data.opened_files[file->handle].opened = false;
  }
}

bool fat12_find_file(fat12_t* fat, fat12_file_t* file, const char* name, fat12_directory_entry_t* directory_out) {
  char file_name[12] = {};
  fat12_directory_entry_t entry;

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

  while (fat12_read_entry(fat, file, &entry)) {
    if (!memcmp(file_name, entry.name, 11)) {
      *directory_out = entry;
      return true;
    }
  }

  return false;
}

fat12_file_t* fat12_open(fat12_t* fat, const char* path) {
  char file_path[MAX_PATH_SIZE] = {};
  if (path[0] == '/') {
    path++;
  }

  fat12_file_t* result = &fat->data.root_directory.file;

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

    fat12_directory_entry_t entry;
    if (fat12_find_file(fat, result, file_path, &entry)) {
      fat12_close(fat, result);

      if (!is_last && (entry.attributes & FAT_ATTRIBUTE_DIRECTORY) == 0) {
        printf("[ERROR]: \"%s\" is not a directory.\n", file_path);
        return nullptr;
      }

      result = fat12_open_entry(fat, &entry);
    } else {
      fat12_close(fat, result);
      printf("[ERROR]: \"%s\" not found.\n", file_path);
      return nullptr;
    }
  }

  return result;
}

void fat12_deinit(fat12_t* fat) {
  memory_free(fat->fat);
}
