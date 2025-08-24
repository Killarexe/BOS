#ifndef DISK_H
#define DISK_H

#include "stdint.h"
#include "stdbool.h"

typedef struct Disk {
  uint8_t id;
  uint16_t cylinders;
  uint16_t sectors;
  uint16_t heads;
} Disk;

bool disk_initialize(Disk* disk, uint8_t drive_number);
bool disk_read(Disk* disk, uint32_t lba, uint8_t sectors, void* data_out);

bool __attribute__((cdecl)) disk_get_drive_settings(
  uint8_t drive,
  uint8_t* drive_type_out,
  uint16_t* cylinders_out,
  uint16_t* sectors_out,
  uint16_t* heads_out
);
bool __attribute__((cdecl)) disk_reset(uint8_t drive);
bool __attribute__((cdecl)) disk_read_raw(
  uint8_t drive,
  uint16_t cylinder,
  uint16_t sector,
  uint16_t head,
  uint8_t count,
  void* data_out
);

#endif
