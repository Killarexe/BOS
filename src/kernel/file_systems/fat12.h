#ifndef FAT12_H
#define FAT12_H

#include "stdint.h"
#include "stdbool.h"
#include "../drivers/device.h"

#define SECTOR_SIZE 512
#define MAX_PATH_SIZE 256
#define MAX_FILE_HANDLES 10
#define ROOT_DIRECTORY_HANDLE -1

typedef enum fat12_attribues_s {
  FAT_ATTRIBUTE_READ_ONLY = 0x01,
  FAT_ATTRIBUTE_HIDDEN = 0x02,
  FAT_ATTRIBUTE_SYSTEM = 0x04,
  FAT_ATTRIBUTE_VOLUME_ID = 0x08,
  FAT_ATTRIBUTE_DIRECTORY = 0x10,
  FAT_ATTRIBUTE_ARCHIVE = 0x20,
  FAT_ATTRIBUTE_LFN = FAT_ATTRIBUTE_READ_ONLY | FAT_ATTRIBUTE_HIDDEN | FAT_ATTRIBUTE_SYSTEM | FAT_ATTRIBUTE_VOLUME_ID,
} fat12_attribues_t;

typedef struct fat12_boot_sector_s {
  uint8_t boot_jump_instruction[3];
  uint8_t oem_identifier[8];
  uint16_t bytes_per_sector;
  uint8_t sectors_per_cluster;
  uint16_t reserved_sectors;
  uint8_t fat_count;
  uint16_t directory_entry_count;
  uint16_t total_sectors;
  uint8_t media_descriptor_type;
  uint16_t sectors_per_fat;
  uint16_t sectors_per_track;
  uint16_t heads;
  uint32_t hidden_sectors;
  uint32_t large_sector_count;

  uint8_t drive_number;
  uint8_t _reserved;
  uint8_t signature;
  uint32_t volume_id;
  uint8_t volume_label[11];
  uint8_t system_id[8];
} __attribute__((packed)) fat12_boot_sector_t;

typedef struct fat12_directory_entry_s {
  uint8_t name[11];
  uint8_t attributes;
  uint8_t _reserved;
  uint8_t created_time_tenths;
  uint16_t created_time;
  uint16_t created_date;
  uint16_t accessed_date;
  uint16_t first_cluster_high;
  uint16_t modified_time;
  uint16_t modified_date;
  uint16_t first_cluster_low;
  uint32_t size;
} fat12_directory_entry_t;

typedef struct fat12_file_s {
  int handle;
  bool is_directory;
  uint32_t position;
  uint32_t size;
} fat12_file_t;

typedef struct fat12_file_data_s {
  uint8_t buffer[SECTOR_SIZE];
  fat12_file_t file;
  bool opened;
  uint32_t first_cluster;
  uint32_t current_cluster;
  uint32_t current_sector_in_cluster;
} fat12_file_data_t;

typedef struct fat12_data_s {
  union {
    fat12_boot_sector_t fat;
    uint8_t boot_sector_bytes[SECTOR_SIZE];
  } boot_sector;
  fat12_file_data_t root_directory;
  fat12_file_data_t opened_files[MAX_FILE_HANDLES];
} fat12_data_t;

typedef struct fat12_s {
  fat12_data_t data;
  uint32_t data_selection_address;
  Device* device;
  uint8_t* fat;
} fat12_t;

bool fat12_init(fat12_t* fat, Device* Device);
fat12_file_t* fat12_open(fat12_t* fat, const char* path);
uint32_t fat12_read(fat12_t* fat, fat12_file_t* file, uint32_t byte_count, void* data_out);
bool fat12_read_entry(fat12_t* fat, fat12_file_t* file, fat12_directory_entry_t* directory);
void fat12_close(fat12_t* fat, fat12_file_t* file);
void fat12_deinit(fat12_t* fat);

#endif
