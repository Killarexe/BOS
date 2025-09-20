#include "ahci.h"
#include "pit.h"
#include "device.h"
#include "../memory.h"
#include "../string.h"
#include "pci.h"
#include "../stdio.h"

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
      //printf("Init ACHI on device 0x%x:0x%x...\n", device->slot, function);
      ahci_init(info.base_addresses[5] & 0xFFFFFFF0);
    }
  }
}

bool ahci_init(uint32_t pci_base_address) {
  ahci_controller.host_bus_adapter = (AHCIHostBusAdapter*)(pci_base_address);

  //printf("AHCI BIOS handoff...\n");
  uint32_t bios_handoff = ahci_controller.host_bus_adapter->bios_handoff_control;
  if (bios_handoff & 0x01) {
    ahci_controller.host_bus_adapter->bios_handoff_control |= 0x02;

    while ((ahci_controller.host_bus_adapter->bios_handoff_control & 0x01) && !(ahci_controller.host_bus_adapter->bios_handoff_control & 0x10)) {
      pit_sleep(25);
    }
  }

  //printf("AHCI reset...\n");
  ahci_controller.host_bus_adapter->global_host_control |= AHCI_GLOBAL_HOST_CONTROL_RESET;
  while (ahci_controller.host_bus_adapter->global_host_control & AHCI_GLOBAL_HOST_CONTROL_RESET) {
    pit_sleep(1);
  }

  ahci_controller.host_bus_adapter->global_host_control |= AHCI_GLOBAL_HOST_CONTROL_AHCI_ENABLE;
  ahci_controller.host_bus_adapter->global_host_control |= AHCI_GLOBAL_HOST_CONTROL_INTERRUPT_ENABLE;
  ahci_controller.port_count = (ahci_controller.host_bus_adapter->host_capability & 0x1F) + 1;

  //printf("AHCI probe ports... 0x%x\n", ahci_controller.host_bus_adapter->port_implemented);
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

      //printf("ACHI port found: %u...\n", i);
      if ((status & AHCI_STATUS_REGISTER_MASK) == AHCI_STATUS_REGISTER_PRESENT) {
        //printf("Init ACHI on port %u...\n", i);
        if (ahci_port_init(controller, i)) {
          //printf("AHCI initialized on port %u\n", i);
        } else {
          //printf("AHCI failed to initialize on port %u\n", i);
        }
      }
    }
  }
}

bool ahci_port_init(AHCIController* controller, int port) {
  AHCIPort* ahci_port = &controller->host_bus_adapter->ports[port];

  ahci_stop_port(ahci_port);

  void* command_list_base = memory_allocate_aligned(1024, 1024);
  if (!command_list_base) {
    //printf("Failed to init AHCI on port %u: Can't allocate command_list_base\n", port);
    return false;
  }
  memset(command_list_base, 0, 1024);

  void* fis_base = memory_allocate_aligned(256, 256);
  if (!fis_base) {
    memory_free(command_list_base);
    //printf("Failed to init AHCI on port %u: Can't allocate fis_base\n", port);
    return false;
  }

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
      //printf("Failed to init AHCI on port %u: Can't allocate command_table\n", port);
      return false;
    }
    memset(command_table, 0, command_size);

    command_header[i].command_table_desc_base_address = (uint32_t)command_table;
    command_header[i].command_table_desc_base_address_upper = 0;
  }

  ahci_port->sata_error = 0xFFFFFFFF;
  ahci_port->interrupt_status = 0xFFFFFFFF;

  ahci_start_port(ahci_port);

  Device device;
  device.name = "AHCI/SATA Disk";
  device.type = DEVICE_TYPE_BLOCK;
  device.uinque_id = port;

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
  uint32_t slots = (port->sata_control | port->command_issue);
  for (uint8_t i = 0; i < 32; i++) {
    if (!(slots & (1 << i))) {
      return i;
    }
  }
  return -1;
}

bool ahci_read_sectors(int port, uint64_t address, uint32_t count, void* buffer) {
  AHCIPort* ahci_port = &ahci_controller.host_bus_adapter->ports[port];

  int slot = ahci_find_command_slot(ahci_port);
  if (slot == -1) {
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
  command_fis->control = true;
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

  return true;
}

bool ahci_write_sectors(int port, uint64_t address, uint32_t count, void* buffer) {
  AHCIPort* ahci_port = &ahci_controller.host_bus_adapter->ports[port];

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

  return true;
}

bool ahci_read(Device* device, uint32_t address, uint8_t* buffer, uint32_t size) {
  return ahci_read_sectors(device->uinque_id, address, size, buffer);
}

bool ahci_write(Device* device, uint32_t address, uint8_t* buffer, uint32_t size) {
  return ahci_write_sectors(device->uinque_id, address, size, buffer);
}
