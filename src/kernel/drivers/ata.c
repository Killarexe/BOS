#include "ata.h"
#include "../interrupts/irq.h"
#include "../io.h"
#include "device.h"

ATADrive drives[4];

void ata_primary_interrupt_handler(Registers* registers) {
  return;
}

void ata_secondary_interrupt_handler(Registers* registers) {
  return;
}

uint8_t ata_read_register(ATADrive* drive, uint8_t reg) {
  return inb(drive->base_register + reg);
}

void ata_write_register(ATADrive* drive, uint8_t reg, uint8_t value) {
  outb(drive->base_register + reg, value);
}

uint8_t ata_read_control(ATADrive* drive, uint8_t control) {
  return inb(drive->base_control + control);
}

bool ata_wait_ready(ATADrive* drive, uint32_t timeout) {
  ATAStatus status;

  while (timeout--) {
    status = ata_read_register(drive, ATA_REGISTER_STATUS);

    if ((status & ATA_STATUS_READY) && !(status & ATA_STATUS_BUSY)) {
      return true;
    }

    if (status & ATA_STATUS_ERROR) {
      return false;
    }

    io_wait();
  }

  return false;
}

bool ata_wait_data_request(ATADrive* drive, uint32_t timeout) {
  ATAStatus status;

  while (timeout--) {
    status = ata_read_register(drive, ATA_REGISTER_STATUS);

    if (status & ATA_STATUS_DATA_REQUEST) {
      return true;
    }

    if (status & ATA_STATUS_ERROR) {
      return false;
    }

    io_wait();
  }

  return false;
}

void ata_select_drive(ATADrive* drive) {
  ata_write_register(drive, ATA_REGISTER_DRIVE, drive->is_slave ? 0xB0 : 0xA0);
  io_wait();
}

bool ata_identify(ATADrive* drive) {
  uint16_t identify_data[256];

  ata_select_drive(drive);

  ata_write_register(drive, ATA_REGISTER_SECTOR_COUNT, 0);
  ata_write_register(drive, ATA_REGISTER_BLOCK_ADDRESS_LOW, 0);
  ata_write_register(drive, ATA_REGISTER_BLOCK_ADDRESS_MID, 0);
  ata_write_register(drive, ATA_REGISTER_BLOCK_ADDRESS_HIGH, 0);

  ata_write_register(drive, ATA_REGISTER_COMMAND, ATA_COMMAND_IDENTIFY);

  if (ata_read_register(drive, ATA_REGISTER_STATUS) == ATA_STATUS_NO_DRIVE) {
    return false;
  }

  if (!ata_wait_ready(drive, 10000)) {
    return false;
  }

  if (!ata_wait_data_request(drive, 10000)) {
    return false;
  }

  for (uint16_t i = 0; i < 256; i++) {
    identify_data[i] = ata_read_register(drive, ATA_REGISTER_DATA);
  }

  drive->sector_count = *(uint32_t*)&identify_data[60];

  for (uint8_t i = 0; i < 20; i++) {
    uint16_t model_name_data = identify_data[27 + i];
    drive->model_name[i * 2] = (model_name_data >> 8) & 0xFF;
    drive->model_name[i * 2 + 1] = model_name_data & 0xFF;
  }
  drive->model_name[40] = '\0';

  for (int8_t i = 39; i >= 0 && drive->model_name[i] == ' '; i--) {
    drive->model_name[i] = '\0';
  }

  drive->present = true;
  return true;
}

void ata_set_block_address_28bit(ATADrive* drive, uint32_t block_address) {
  ata_write_register(drive, ATA_REGISTER_DRIVE, drive->is_slave ? 0xB0 : 0xA0 | (block_address >> 24) & 0x0F);
  ata_write_register(drive, ATA_REGISTER_BLOCK_ADDRESS_HIGH, (block_address >> 16) & 0xFF);
  ata_write_register(drive, ATA_REGISTER_BLOCK_ADDRESS_MID, (block_address >> 8) & 0xFF);
  ata_write_register(drive, ATA_REGISTER_BLOCK_ADDRESS_LOW, block_address & 0xFF);
}

bool ata_probe() {
  drives[0] = (ATADrive){ATA_PRIMARY_BASE_REGISTER_PORT, ATA_PRIMARY_BASE_CONTROL_PORT, false, false, 0, ""};
  drives[1] = (ATADrive){ATA_PRIMARY_BASE_REGISTER_PORT, ATA_PRIMARY_BASE_CONTROL_PORT, true, false, 0, ""};
  drives[2] = (ATADrive){ATA_SECONDARY_BASE_RESGISTER_PORT, ATA_SECONDARY_BASE_CONTROL_PORT, false, false, 0, ""};
  drives[3] = (ATADrive){ATA_SECONDARY_BASE_RESGISTER_PORT, ATA_SECONDARY_BASE_CONTROL_PORT, true, false, 0, ""};

  IRQ_register_handler(14, ata_primary_interrupt_handler);
  IRQ_register_handler(15, ata_secondary_interrupt_handler);

  uint8_t drives_count = 0;
  for (uint8_t i = 0; i < 4; i++) {
    if (ata_identify(&drives[i])) {
      drives_count++;
      Device device;
      device.uinque_id = 0;
      device.additional_data = &drives[i];
      device.name = "ATA Drive";
      device.read = ata_read;
      device.write = ata_write;
      device_manager_add(&device);
    }
  }

  return drives_count > 0;
}

bool ata_read(Device* device, uint32_t block_address, uint8_t* buffer, uint32_t sector_count) {
  ATADrive* drive = (ATADrive*)device->additional_data;

  if (!drive->present) {
    return false;
  }

  uint16_t* buf = (uint16_t*)buffer;

  ata_select_drive(drive);
  ata_set_block_address_28bit(drive, block_address);

  for (uint32_t sector = 0; sector < sector_count; sector_count++) {
    ata_write_register(drive, ATA_REGISTER_SECTOR_COUNT, 1);
    ata_write_register(drive, ATA_REGISTER_COMMAND, ATA_COMMAND_READ_PIO);

    if (!ata_wait_data_request(drive, 10000)) {
      return false;
    }

    for (uint16_t i = 0; i < 256; i++) {
      buf[sector * 256 + i] = ata_read_register(drive, ATA_REGISTER_DATA);
    }
  }

  return true;
}

bool ata_write(Device* device, uint32_t block_address, uint8_t* buffer, uint32_t sector_count) {
  ATADrive* drive = (ATADrive*)device->additional_data;

  if (!drive->present) {
    return false;
  }

  uint16_t* buf = (uint16_t*)buffer;

  ata_select_drive(drive);
  ata_set_block_address_28bit(drive, block_address);

  for (uint32_t sector = 0; sector < sector_count; sector++) {
    ata_write_register(drive, ATA_REGISTER_SECTOR_COUNT, 1);
    ata_write_register(drive, ATA_REGISTER_COMMAND, ATA_COMMAND_WRITE_PIO);

    if (!ata_wait_data_request(drive, 10000)) {
      return false;
    }

    for (uint16_t i = 0; i < 256; i++) {
      ata_write_register(drive, ATA_REGISTER_DATA, buffer[sector * 256 + i]);
    }

    if (!ata_wait_ready(drive, 10000)) {
      return false;
    }
  }

  return true;
}
