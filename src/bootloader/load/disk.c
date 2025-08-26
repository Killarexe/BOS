#include "disk.h"

bool disk_initialize(Disk* disk, uint8_t drive_number) {
  uint8_t drive_type;
  uint16_t cylinders, sectors, heads;

  if (!disk_get_drive_settings(drive_number, &drive_type, &cylinders, &sectors, &heads)) {
    return false;
  }

  disk->id = drive_number;
  disk->heads = heads;
  disk->sectors = sectors;
  disk->cylinders = cylinders;

  return true;
}

void disk_lba_to_chs(Disk* disk, uint32_t lba, uint16_t* cylinder_out, uint16_t* sector_out, uint16_t* head_out) {
  *sector_out = lba % disk->sectors + 1;
  *cylinder_out = (lba / disk->sectors) / disk->heads;
  *head_out = (lba / disk->sectors) % disk->heads;
}

bool disk_read(Disk* disk, uint32_t lba, uint8_t sectors, void* data_out) {
  uint16_t cylinder, sector, head;
  
  disk_lba_to_chs(disk, lba, &cylinder, &sector, &head);

  for (uint8_t i = 0; i < 3; i++) {
    if (disk_read_raw(disk->id, cylinder, sector, head, sectors, data_out)) {
      return true;
    }
  
    disk_reset(disk->id);
  }

  return false;
}
