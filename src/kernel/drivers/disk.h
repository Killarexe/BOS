#ifndef DISK_H
#define DISK_H

#include "stdint.h"

#define DISK_MANAGER_MAX_DISKS 64

typedef enum DiskType {
  DISK_TYPE_UNKNOWN = 0,
  DISK_TYPE_BYTE = 1,
  DISK_TYPE_BLOCK = 2,
} DiskType;

typedef struct Disk {
  char* name;
  uint32_t uid;
  DiskType type;
  bool (*read)(uint32_t address, uint8_t* buffer, uint32_t size, Disk* disk);
  bool (*write)(uint32_t address, uint8_t* buffer, uint32_t size, Disk* disk);
  void* file_system;
  void* disk_data;
} Disk;

void disk_manager_init();

bool disk_manager_add(Disk* disk);

Disk* disk_manager_get(uint16_t id);

Disk* disk_manager_get_by_uid(uint32_t uid);

uint16_t disk_manager_get_disk_count();

#endif
