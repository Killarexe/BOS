#ifndef ATA_H
#define ATA_H

#include "device.h"
#include "stdint.h"

#define ATA_PRIMARY_BASE_REGISTER_PORT 0x1F0
#define ATA_PRIMARY_BASE_CONTROL_PORT 0x3F6

#define ATA_SECONDARY_BASE_REGISTER_PORT 0x170
#define ATA_SECONDARY_BASE_CONTROL_PORT 0x376

#define ATA_REGISTER_DATA               0x00
#define ATA_REGISTER_ERROR              0x01
#define ATA_REGISTER_SECTOR_COUNT       0x02
#define ATA_REGISTER_BLOCK_ADDRESS_LOW  0x03
#define ATA_REGISTER_BLOCK_ADDRESS_MID  0x04
#define ATA_REGISTER_BLOCK_ADDRESS_HIGH 0x05
#define ATA_REGISTER_DRIVE              0x06
#define ATA_REGISTER_STATUS             0x07
#define ATA_REGISTER_COMMAND            0x07

#define ATA_CONTROL_ALTERNATE_STATUS  0x00
#define ATA_CONTROL_DEVICE_CONTROL    0x00
#define ATA_CONTROL_DRIVE_ADDRESS     0x01

#define ATA_COMMAND_READ_PIO 0x20
#define ATA_COMMAND_WRITE_PIO 0x30
#define ATA_COMMAND_IDENTIFY 0xEC
#define ATA_COMMAND_CACHE_FLUSH 0xE7

#define ATA_DRIVE_MASTER 0xA0
#define ATA_DRIVE_SLAVE 0xB0

#define ATA_SECTOR_SIZE 512

#define ATA_MAX_DRIVES_COUNT 16

typedef enum ATAStatus {
  ATA_STATUS_NO_DRIVE = 0x00,
  ATA_STATUS_ERROR = 0x01,
  ATA_STATUS_INDEX = 0x02,
  ATA_STATUS_CORRECTED = 0x04,
  ATA_STATUS_DATA_REQUEST = 0x08,
  ATA_STATUS_SERVICE_REQUEST = 0x10,
  ATA_STATUS_DRIVE_FAULT = 0x20,
  ATA_STATUS_READY = 0x40,
  ATA_STATUS_BUSY = 0x80
} ATAStatus;

typedef enum ATAError {
  ATA_ERROR_ADDRESS_MARK_NOT_FOUND = 0x01,
  ATA_ERROR_TRACK_ZERO_NOT_FOUND = 0x02,
  ATA_ERROR_ABORTED = 0x04,
  ATA_ERROR_MEDIA_CHANGE_REQUEST = 0x08,
  ATA_ERROR_ID_NOT_FOUND = 0x10,
  ATA_ERROR_MEDIA_CHANGED = 0x20,
  ATA_ERROR_UNCORRECTABLE_DATA_ERROR = 0x40,
  ATA_ERROR_BAD_BLOCK = 0x80,
} ATAError;

typedef struct ATADrive {
  uint16_t base_register;
  uint16_t base_control;
  bool is_slave;
  bool present;
  uint32_t sector_count;
  char model_name[41];
} ATADrive;

uint8_t ata_get_drive_count();

bool ata_add_drive(ATADrive* drive);

ATADrive* ata_get_drive(uint8_t id);

bool ata_probe();

bool ata_read(Device* device, uint32_t block_address, uint8_t* buffer, uint32_t sector_count);

bool ata_write(Device* device, uint32_t block_address, uint8_t* buffer, uint32_t sector_count);

#endif
