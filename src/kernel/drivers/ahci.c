#include "ahci.h"
#include "pit.h"
#include "device.h"
#include "../memory.h"
#include "string.h"
#include "pci.h"
#include "stdio.h"
#include "vga.h"
#include "stdint.h"

AHCIController ahci_controller;

void ahci_probe() {
  for (uint8_t id = 0; id < pci_get_device_count(); id++) {
    PCIDevice* device = pci_get_device(id);
    for (uint8_t function = 0; function < device->functions_count; function++) {
      PCIHeader header = device->headers[function];
      if (header.class_code != 0x01) {
        continue;
      }
      if (header.subclass_code != 0x06 && header.subclass_code != 0x4) {
        continue;
      }
      if (header.header_type != PCI_HEADER_TYPE_GENERAL) {
        continue;
      }

      PCIGeneralHeader info = header.header_extension.general_header;
      uint16_t command = pci_read_register_word(device->bus, device->slot, function, 0x04);
      pci_write_register_word(device->bus, device->slot, function, 0x04, command | 0x06);
      ahci_init(info.base_addresses[5] & 0xFFFFFFF0);
    }
  }
}

void ahci_recover_port(volatile AHCIPort* port) {
  port->command_status &= ~AHCI_COMMAND_REGISTER_START;
  uint16_t timeout = 500;
  while ((port->command_status & AHCI_COMMAND_REGISTER_CR) && timeout--) {
    pit_sleep(1);
  }

  port->sata_error = 0xFFFFFFFF;
  port->interrupt_status = 0xFFFFFFFF;

  if (port->task_file_data & 0x88) {
    port->command_status |= AHCI_COMMAND_REGISTER_CLO;
    timeout = 500;
    while ((port->command_status & AHCI_COMMAND_REGISTER_CLO) & timeout--) {
      pit_sleep(1);
    }
  }

  port->command_status |= AHCI_COMMAND_REGISTER_START;
}

bool ahci_init(uint32_t pci_base_address) {
  ahci_controller.host_bus_adapter = (volatile AHCIHostBusAdapter*)(pci_base_address);

  uint32_t bios_handoff = ahci_controller.host_bus_adapter->bios_handoff_control;
  if (bios_handoff & 0x01) {
    ahci_controller.host_bus_adapter->bios_handoff_control |= 0x02;

    uint16_t timeout = 10000;
    while ((ahci_controller.host_bus_adapter->bios_handoff_control & 0x01) && !(ahci_controller.host_bus_adapter->bios_handoff_control & 0x10)) {
      pit_sleep(25);
      if (--timeout == 0) {
        printf("[ERROR]: AHCI Error, failed to handoff drive from BIOS.\n");
        return false;
      }
    }
  }

  ahci_controller.host_bus_adapter->global_host_control |= AHCI_GLOBAL_HOST_CONTROL_RESET;

  uint16_t timeout = 10000;
  while (ahci_controller.host_bus_adapter->global_host_control & AHCI_GLOBAL_HOST_CONTROL_RESET) {
    pit_sleep(1);
    if (timeout--) {
      printf("[ERROR]: AHCI Error, failed to reset drive.");
      return false;
    }
  }

  ahci_controller.host_bus_adapter->global_host_control |= AHCI_GLOBAL_HOST_CONTROL_AHCI_ENABLE;
  ahci_controller.host_bus_adapter->global_host_control |= AHCI_GLOBAL_HOST_CONTROL_INTERRUPT_ENABLE;
  ahci_controller.port_count = (ahci_controller.host_bus_adapter->host_capability & 0x1F) + 1;

  ahci_probe_ports(&ahci_controller);

  return true;
}

void ahci_probe_ports(AHCIController* controller) {
  uint32_t ports_implemented = controller->host_bus_adapter->port_implemented;
  
  for (uint8_t i = 0; i < 32; i++) {
    if (ports_implemented & (1 << i)) {
      controller->ports_implemented[i] = true;

      AHCIPort* port = &controller->host_bus_adapter->ports[i];
      uint32_t status = port->sata_status;

      if ((status & AHCI_STATUS_REGISTER_MASK) == AHCI_STATUS_REGISTER_PRESENT) {
        ahci_port_init(controller, i);
      }
    }
  }
}

bool ahci_port_comreset(volatile AHCIPort* port) {
  port->command_status &= ~AHCI_COMMAND_REGISTER_START;
  uint32_t timeout = 500;
  while ((port->command_status & AHCI_COMMAND_REGISTER_CR) && timeout--) {
    pit_sleep(1);
  }

  port->sata_control = (port->sata_control & ~0xF) | 1;
  pit_sleep(2);
  port->sata_control &= ~0xF;

  timeout = 1000;
  while (((port->sata_status & 0xF) != 3) && timeout--) {
    pit_sleep(1);
  }

  port->sata_error = 0xFFFFFFFF;

  timeout = 10000;
  while (((port->task_file_data & 0xC8) != 0x40) && timeout--) {
    pit_sleep(1);
  }

  return (port->task_file_data & 0xC8) == 0x40;
}

bool ahci_port_init(AHCIController* controller, int port) {
  AHCIPort* ahci_port = &controller->host_bus_adapter->ports[port];

  ahci_stop_port(ahci_port);

  void* command_list_base = memory_allocate_aligned(1024, 1024);
  if (!command_list_base) {
    printf("[ERROR]: Failed to init AHCI on port %u: Can't allocate command_list_base\n", port);
    return false;
  }
  memset(command_list_base, 0, 1024);

  void* fis_base = memory_allocate_aligned(256, 256);
  if (!fis_base) {
    memory_free(command_list_base);
    printf("[ERROR]: Failed to init AHCI on port %u: Can't allocate fis_abse\n", port);
    return false;
  }
  memset(fis_base, 0, 256);

  ahci_port->command_list_base_address = (uint32_t)command_list_base;
  ahci_port->command_list_base_address_upper = 0;

  ahci_port->fis_base_address = (uint32_t)fis_base;
  ahci_port->fis_base_address_upper = 0;

  AHCICommandHeader* command_header = (AHCICommandHeader*)command_list_base;
  for (uint8_t i = 0; i < 32; i++) {
    command_header[i].physical_region_desc_table_length = 8;

    uint32_t command_size = sizeof(AHCICommandTable) + (command_header[i].physical_region_desc_table_length - 1) * sizeof(AHCIPhysRegionDescTableEntry);

    void* command_table = memory_allocate_aligned(command_size, 128);

    if (!command_table) {
      memory_free(command_list_base);
      memory_free(fis_base);
      printf("Failed to init AHCI on port %u: Can't allocate command_table\n");
      return false;
    }
    memset(command_table, 0, command_size);

    command_header[i].command_table_desc_base_address = (uint32_t)command_table;
    command_header[i].command_table_desc_base_address_upper = 0;
  }

  ahci_port->command_status |= AHCI_COMMAND_REGISTER_FRE;

  uint16_t timeout = 2000;
  while ((ahci_port->task_file_data & 0x88) && timeout--) {
    pit_sleep(1);
  }
  if (ahci_port->task_file_data & 0x88) {
    memory_free(command_list_base);
    memory_free(fis_base);
    printf("[ERROR]: AHCI port %u still busy after reset (TFD=0x%x)\n", port, ahci_port->task_file_data);
    return false;
  }

  ahci_port->sata_error = 0xFFFFFFFF;
  ahci_port->interrupt_status = 0xFFFFFFFF;

  /*timeout = 10000;
  while (((ahci_port->task_file_data & 0xC8) != 0x40) && timeout--) {
    pit_sleep(1);
  }
  if ((ahci_port->task_file_data & 0xC8) != 0x40) {
    uint16_t pos = vga_get_print_position();
    printf("[..]");
    vga_set_print_position(pos);
    if (!ahci_port_comreset(ahci_port)) {
      return false;
    }
  }*/

  ahci_start_port(ahci_port);

  Device device;
  device.name = "AHCI/SATA Disk";
  device.type = DEVICE_TYPE_BLOCK;
  device.uinque_id = port;
  device.read = ahci_read;
  device.write = ahci_write;

  device_manager_add(&device);

  return true;
}

void ahci_stop_port(AHCIPort* port) {
  port->command_status &= ~AHCI_COMMAND_REGISTER_START;
  port->command_status &= ~AHCI_COMMAND_REGISTER_FRE;

  while (1) {
    if (!(port->command_status & AHCI_COMMAND_REGISTER_FR) && !(port->command_status & AHCI_COMMAND_REGISTER_CR)) {
      break;
    }
    pit_sleep(1);
  }
}

void ahci_start_port(AHCIPort* port) {
  while (port->command_status & AHCI_COMMAND_REGISTER_CR) {
    pit_sleep(1);
  }

  port->command_status |= AHCI_COMMAND_REGISTER_FRE;
  port->command_status |= AHCI_COMMAND_REGISTER_START;
}

int ahci_find_command_slot(AHCIPort* port) {
  uint32_t slots = (port->sata_active | port->command_issue);
  for (uint8_t i = 0; i < 32; i++) {
    if (!(slots & (1 << i))) {
      return i;
    }
  }
  return -1;
}

bool ahci_transfer(int port, uint64_t address, uint32_t count, void* buffer, bool write) {
  if (count == 0 || count > 8192) {
    return false;
  }

  volatile AHCIPort* ahci_port = &ahci_controller.host_bus_adapter->ports[port];
  ahci_port->interrupt_status = 0xFFFFFFFF;

  int slot = ahci_find_command_slot((AHCIPort*)ahci_port);
  if (slot == -1) {
    return false;
  }

  AHCICommandHeader* header = (AHCICommandHeader*)ahci_port->command_list_base_address;
  header += slot;
  header->command_fis_length = sizeof(AHCIRegisterH2D) / sizeof(uint32_t);
  header->write = write ? 1 : 0;
  header->physical_region_desc_table_length = 1;
  header->physical_region_desc_table_byte_count = 0;

  AHCICommandTable* table = (AHCICommandTable*)header->command_table_desc_base_address;
  memset(table, 0, sizeof(AHCICommandTable));
  table->phys_region_desc_table_entry.data_base_address = (uint32_t)buffer;
  table->phys_region_desc_table_entry.data_base_address_upper = 0;
  table->phys_region_desc_table_entry.byte_count = (count * 512) - 1;
  table->phys_region_desc_table_entry.interrupt_on_complete = 1;

  AHCIRegisterH2D* fis = (AHCIRegisterH2D*)table->command_fis;
  fis->fis_type = AHCI_FIS_TYPE_REGISTER_H2D;
  fis->is_command = 1;
  fis->command = write ? ATA_COMMAND_WRITE_DMA_EX : ATA_COMMAND_READ_DMA_EX;
  fis->device = 1 << 6;
  fis->lba0 = address & 0xFF;
  fis->lba1 = (address >> 8) & 0xFF;
  fis->lba2 = (address >> 16) & 0xFF;
  fis->lba3 = (address >> 24) & 0xFF;
  fis->lba4 = (address >> 32) & 0xFF;
  fis->lba5 = (address >> 40) & 0xFF;
  fis->count_low = count & 0xFF;
  fis->count_high = (count >> 8) & 0xFF;

  printf("Waiting for device...\t");
  uint16_t timeout = 1000;
  while ((ahci_port->task_file_data & 0x88) && timeout--) {
    pit_sleep(1);
  }
  if (timeout == 0) {
    printf("[FAILED]\n");
    ahci_recover_port(ahci_port);
    return false;
  }
  printf("[OK]\n");
  printf("Waiting for completion...\t");
  printf("SSTS=%x TFD=%x SIG=%x CMD=%x\n",
       ahci_port->sata_status, ahci_port->task_file_data, ahci_port->signature, ahci_port->command_status);

  ahci_port->command_issue = 1 << slot;

  timeout = 5000;
  while (ahci_port->command_issue & (1 << slot)) {
    if (ahci_port->interrupt_status & (1 << 30)) {
      printf("[ERROR]\n");
      printf("TFD: 0x%x, SE: 0x%x, IS: 0x%x, CS: 0x%x\n", ahci_port->task_file_data, ahci_port->sata_error, ahci_port->interrupt_status, ahci_port->command_status);
      ahci_recover_port(ahci_port);
      return false;
    }
    if (timeout-- == 0) {
      printf("[FAILED]\n");
      printf("TFD: 0x%x, SE: 0x%x, IS: 0x%x, CS: 0x%x\n", ahci_port->task_file_data, ahci_port->sata_error, ahci_port->interrupt_status, ahci_port->command_status);
      ahci_recover_port(ahci_port);
      return false;
    }
    pit_sleep(1);
  }
  if (ahci_port->interrupt_status & (1 << 30)) {
    printf("[ERROR]\n");
    ahci_recover_port(ahci_port);
    return false;
  }
  printf("[OK]\n");

  ahci_port->interrupt_status = 0xFFFFFFFF;
  return true;
}

bool ahci_read_sectors(int port, uint64_t address, uint32_t count, void* buffer) {
  return ahci_transfer(port, address, count, buffer, false);
  /*volatile AHCIPort* ahci_port = &ahci_controller.host_bus_adapter->ports[port];

  int slot = ahci_find_command_slot(ahci_port);
  if (slot == -1) {
    printf("[ERROR]: AHCI Error, invalid command slot.");
    return false;
  }

  AHCICommandHeader* command_header = (AHCICommandHeader*)(ahci_port->command_list_base_address);
  command_header += slot;

  command_header->command_fis_length = sizeof(AHCIRegisterH2D) / sizeof(uint32_t);
  command_header->write = 0;
  command_header->physical_region_desc_table_length = 1;

  AHCICommandTable* command_table = (AHCICommandTable*)(command_header->command_table_desc_base_address);
  memset(command_table, 0, sizeof(AHCICommandTable));

  command_table->phys_region_desc_table_entry.data_base_address = (uint32_t)buffer;
  command_table->phys_region_desc_table_entry.data_base_address_upper = 0;
  command_table->phys_region_desc_table_entry.byte_count = (count * 512) - 1;
  command_table->phys_region_desc_table_entry.interrupt_on_complete = true;

  AHCIRegisterH2D* command_fis = (AHCIRegisterH2D*)(command_table->command_fis);
  command_fis->fis_type = AHCI_FIS_TYPE_REGISTER_H2D;
  command_fis->is_command = true;
  command_fis->command = ATA_COMMAND_READ_DMA_EX;
  
  command_fis->lba0 = address & 0xFF;
  command_fis->lba1 = (address >> 8) & 0xFF;
  command_fis->lba2 = (address >> 16) & 0xFF;
  command_fis->lba3 = (address >> 24) & 0xFF;
  command_fis->lba4 = (address >> 32) & 0xFF;
  command_fis->lba5 = (address >> 40) & 0xFF;

  command_fis->device = 1 << 6;
  command_fis->count_low = count & 0xFF;
  command_fis->count_high = (count >> 8) & 0xFF;

  printf("Waiting port...\t");
  uint16_t timeout = 10000;
  while ((ahci_port->task_file_data & 0x88) && --timeout) {
    pit_sleep(1);
  }
  if (timeout == 0) {
    printf("[FAILED]\n");
    return false;
  }
  printf("[OK]\nWating for completion...\t");

  ahci_port->command_issue = 1 << slot;

  while (ahci_port->command_issue & (1 << slot)) {
    if (ahci_port->interrupt_status & (1 << 30)) {
      printf("[FAILED]\n");
      return false;
    }
    pit_sleep(1);
    uint16_t pos = vga_get_print_position();
    printf("0x%x", ahci_port->interrupt_status);
    vga_set_print_position(pos);
  }
  printf("[OK]\n");

  ahci_port->interrupt_status = 0xFFFFFFFF;

  return true;*/
}

bool ahci_write_sectors(int port, uint64_t address, uint32_t count, void* buffer) {
  return ahci_transfer(port, address, count, buffer, true);
  /*volatile AHCIPort* ahci_port = &ahci_controller.host_bus_adapter->ports[port];

  int slot = ahci_find_command_slot(ahci_port);
  if (slot == -1) {
    return false;
  }

  AHCICommandHeader* command_header = (AHCICommandHeader*)(ahci_port->command_list_base_address);
  command_header += slot;

  command_header->command_fis_length = sizeof(AHCIRegisterH2D) / sizeof(uint32_t);
  command_header->write = 1;
  command_header->physical_region_desc_table_length = 1;

  AHCICommandTable* command_table = (AHCICommandTable*)(command_header->command_table_desc_base_address);
  memset(command_table, 0, sizeof(AHCICommandTable));

  command_table->phys_region_desc_table_entry.data_base_address = (uint32_t)buffer;
  command_table->phys_region_desc_table_entry.data_base_address_upper = 0;
  command_table->phys_region_desc_table_entry.byte_count = (count * 512) - 1;
  command_table->phys_region_desc_table_entry.interrupt_on_complete = true;

  AHCIRegisterH2D* command_fis = (AHCIRegisterH2D*)(command_table->command_fis);
  command_fis->fis_type = AHCI_FIS_TYPE_REGISTER_H2D;
  command_fis->control = true;
  command_fis->command = ATA_COMMAND_WRITE_DMA_EX;
  
  command_fis->lba0 = address & 0xFF;
  command_fis->lba1 = (address >> 8) & 0xFF;
  command_fis->lba2 = (address >> 16) & 0xFF;
  command_fis->lba3 = (address >> 24) & 0xFF;
  command_fis->lba4 = (address >> 32) & 0xFF;
  command_fis->lba5 = (address >> 40) & 0xFF;

  command_fis->device = 1 << 6;
  command_fis->count_low = count & 0xFF;
  command_fis->count_high = (count >> 8) & 0xFF;

  while ((ahci_port->task_file_data & 0x88) && --count) {
    pit_sleep(1);
  }
  if (count == 0) {
    return false;
  }

  ahci_port->command_issue = 1 << slot;

  while (ahci_port->command_issue & (1 << slot)) {
    if (ahci_port->interrupt_status & (1 << 30)) {
      return false;
    }
    pit_sleep(1);
  }

  ahci_port->interrupt_status = 0xFFFFFFFF;

  return true;*/
}

bool ahci_read(Device* device, uint32_t address, uint8_t* buffer, uint32_t size) {
  return ahci_read_sectors(device->uinque_id, address, size, buffer);
}

bool ahci_write(Device* device, uint32_t address, uint8_t* buffer, uint32_t size) {
  return ahci_write_sectors(device->uinque_id, address, size, buffer);
}
