#include "ata.h"
#include "../interrupts/irq.h"
#include "../io.h"
#include "device.h"
#include "pci.h"
#include "stdio.h"
#include "string.h"

ATADrive drives[ATA_MAX_DRIVES_COUNT];
uint8_t drives_last_index;

void ata_primary_interrupt_handler(Registers* registers) {
  return;
}

void ata_secondary_interrupt_handler(Registers* registers) {
  return;
}

uint8_t ata_read_register_byte(ATADrive* drive, uint8_t reg) {
  return inb(drive->base_register + reg);
}

uint16_t ata_read_register_word(ATADrive* drive, uint8_t reg) {
  return inw(drive->base_register + reg);
}

void ata_write_register_byte(ATADrive* drive, uint8_t reg, uint8_t value) {
  outb(drive->base_register + reg, value);
}

void ata_write_register_word(ATADrive* drive, uint8_t reg, uint16_t value) {
  outw(drive->base_register + reg, value);
}

uint8_t ata_read_control(ATADrive* drive, uint8_t control) {
  return inb(drive->base_control + control);
}

bool ata_wait_ready(ATADrive* drive, uint32_t timeout) {
  ATAStatus status;

  while (timeout--) {
    status = ata_read_register_byte(drive, ATA_REGISTER_STATUS);

    if ((status & ATA_STATUS_READY) && !(status & ATA_STATUS_BUSY) && !(status & ATA_STATUS_DATA_REQUEST)) {
      return true;
    }

    if (status & (ATA_STATUS_ERROR | ATA_STATUS_DRIVE_FAULT)) {
      uint8_t error_code = ata_read_register_byte(drive, ATA_REGISTER_ERROR);
      printf("[ERROR]: ATA Error while waiting the disk, code: 0x%x\n", error_code);
      return false;
    }

    io_wait();
  }

  printf("[ERROR]: ATA Error while waiting the disk, no response\n");
  return false;
}

bool ata_wait_data_request(ATADrive* drive, uint32_t timeout) {
  ATAStatus status;

  while (timeout--) {
    status = ata_read_register_byte(drive, ATA_REGISTER_STATUS);

    if (!(status & ATA_STATUS_BUSY) && (status & ATA_STATUS_DATA_REQUEST)) {
      return true;
    }

    if (status & (ATA_STATUS_ERROR | ATA_STATUS_DRIVE_FAULT)) {
      uint8_t error_code = ata_read_register_byte(drive, ATA_REGISTER_ERROR);
      printf("[ERROR]: ATA Error while waiting for data, code: 0x%x\n", error_code);
      return false;
    }

    io_wait();
  }

  printf("[ERROR]: ATA Error while waiting for data, no response\n");
  return false;
}

void ata_select_drive(ATADrive* drive) {
  ata_write_register_byte(drive, ATA_REGISTER_DRIVE, drive->is_slave ? 0xB0 : 0xA0);
  io_wait();
}

bool ata_identify(ATADrive* drive) {
  uint16_t identify_data[256];
  ata_select_drive(drive);

  ata_write_register_byte(drive, ATA_REGISTER_SECTOR_COUNT, 0);
  ata_write_register_byte(drive, ATA_REGISTER_BLOCK_ADDRESS_LOW, 0);
  ata_write_register_byte(drive, ATA_REGISTER_BLOCK_ADDRESS_MID, 0);
  ata_write_register_byte(drive, ATA_REGISTER_BLOCK_ADDRESS_HIGH, 0);

  ata_write_register_byte(drive, ATA_REGISTER_COMMAND, ATA_COMMAND_IDENTIFY);
  io_wait();


  if (ata_read_register_byte(drive, ATA_REGISTER_STATUS) == ATA_STATUS_NO_DRIVE) {
    return false;
  }

  uint16_t ready_timeout = 10000;
  do {
    ATAStatus status = ata_read_register_byte(drive, ATA_REGISTER_STATUS);
    if (!(status & ATA_STATUS_BUSY)) {
      break;
    }
    io_wait();
  } while (ready_timeout--);

  if (!ready_timeout) {
    printf("[ERROR]: ATA Error failed to identify drive, too busy.\n");
    return false;
  }

  if (!ata_wait_data_request(drive, 10000)) {
    return false;
  }

  for (uint16_t i = 0; i < 256; i++) {
    identify_data[i] = ata_read_register_word(drive, ATA_REGISTER_DATA);
  }

  drive->sector_count = identify_data[60] | ((uint32_t)identify_data[61] << 16);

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
  ata_write_register_byte(drive, ATA_REGISTER_DRIVE, (drive->is_slave ? 0xF0 : 0xE0) | ((block_address >> 24) & 0x0F));
  io_wait();
  ata_write_register_byte(drive, ATA_REGISTER_BLOCK_ADDRESS_HIGH, (block_address >> 16) & 0xFF);
  ata_write_register_byte(drive, ATA_REGISTER_BLOCK_ADDRESS_MID, (block_address >> 8) & 0xFF);
  ata_write_register_byte(drive, ATA_REGISTER_BLOCK_ADDRESS_LOW, block_address & 0xFF);
}

uint8_t ata_get_drive_count() {
  return drives_last_index;
}

bool ata_add_drive(ATADrive* drive) {
  if (drives_last_index >= ATA_MAX_DRIVES_COUNT) {
    printf("[ERROR]: ATA Error too much drives in the computer.\n");
    return false;
  }
  if (ata_identify(drive)) {
    drives[drives_last_index] = *drive;
    Device device;
    device.uinque_id = 0;
    device.additional_data = &drives[drives_last_index];
    device.name = "ATA Drive";
    device.read = ata_read;
    device.write = ata_write;
    device.type = DEVICE_TYPE_BLOCK;
    device_manager_add(&device);
    drives_last_index++;
    return true;
  }
  return false;
}

ATADrive* ata_get_drive(uint8_t id) {
  if (id >= drives_last_index) {
    return nullptr;
  }
  return &drives[id];
}

bool ata_probe() {
  drives_last_index = 0;
  IRQ_register_handler(14, ata_primary_interrupt_handler);
  IRQ_register_handler(15, ata_secondary_interrupt_handler);

  IRQ_register_handler(5, ata_primary_interrupt_handler);

  for (uint8_t id = 0; id < pci_get_device_count(); id++) {
    PCIDevice* device = pci_get_device(id);
    for (uint8_t function = 0; function < device->functions_count; function++) {
      PCIHeader header = device->headers[function];
      if (header.class_code == 0x1 && (header.subclass_code == 0x05 || header.subclass_code == 0x01) && header.header_type == PCI_HEADER_TYPE_GENERAL) {
        PCIGeneralHeader info = header.header_extension.general_header;

        uint16_t primary_register = pci_get_io_port(info.base_addresses[0]);
        uint16_t primary_control = pci_get_io_port(info.base_addresses[1]);
        
        uint16_t secondary_register = pci_get_io_port(info.base_addresses[2]);
        uint16_t secondary_control = pci_get_io_port(info.base_addresses[3]);

        if (primary_register == 0) {
          primary_register = ATA_PRIMARY_BASE_REGISTER_PORT;
        }
        if (primary_control == 0) {
          primary_control = ATA_PRIMARY_BASE_CONTROL_PORT;
        }
        if (secondary_register == 0) {
          secondary_register = ATA_SECONDARY_BASE_REGISTER_PORT;
        }
        if (secondary_control == 0) {
          secondary_control = ATA_SECONDARY_BASE_CONTROL_PORT;
        }

        ATADrive drive1 = (ATADrive){primary_register, primary_control, false, false, 0, ""};
        ATADrive drive2 = (ATADrive){primary_register, primary_control, true, false, 0, ""};
        ATADrive drive3 = (ATADrive){secondary_register, secondary_control, false, false, 0, ""};
        ATADrive drive4 = (ATADrive){secondary_register, secondary_control, true, false, 0, ""};

        ata_add_drive(&drive1);
        ata_add_drive(&drive2);
        ata_add_drive(&drive3);
        ata_add_drive(&drive4);
      }
    }
  }

  return drives_last_index > 0;
}

bool ata_read(Device* device, uint32_t block_address, uint8_t* buffer, uint32_t sector_count) {
  ATADrive* drive = (ATADrive*)device->additional_data;

  if (!drive->present) {
    return false;
  }

  uint16_t* buf = (uint16_t*)buffer;

  ata_select_drive(drive);

  for (uint32_t sector = 0; sector < sector_count; sector++) {
    ata_set_block_address_28bit(drive, block_address + sector);
    ata_write_register_byte(drive, ATA_REGISTER_SECTOR_COUNT, 1);
    ata_write_register_byte(drive, ATA_REGISTER_COMMAND, ATA_COMMAND_READ_PIO);

    if (!ata_wait_data_request(drive, 10000)) {
      return false;
    }

    for (uint16_t i = 0; i < 256; i++) {
      buf[sector * 256 + i] = ata_read_register_word(drive, ATA_REGISTER_DATA);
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

  for (uint32_t sector = 0; sector < sector_count; sector++) {
    ata_set_block_address_28bit(drive, block_address + sector);
    ata_write_register_byte(drive, ATA_REGISTER_SECTOR_COUNT, 1);
    ata_write_register_byte(drive, ATA_REGISTER_COMMAND, ATA_COMMAND_WRITE_PIO);

    if (!ata_wait_data_request(drive, 10000)) {
      return false;
    }

    for (uint16_t i = 0; i < 256; i++) {
      ata_write_register_word(drive, ATA_REGISTER_DATA, buf[sector * 256 + i]);
    }

    if (!ata_wait_ready(drive, 10000)) {
      return false;
    }
  }

  ata_write_register_byte(drive, ATA_REGISTER_COMMAND, ATA_COMMAND_CACHE_FLUSH);
  return ata_wait_ready(drive, 10000);
}
