#ifndef AHCI_H
#define AHCI_H

#include "stdint.h"
#include "stdbool.h"

typedef struct AHCIPort {
  uint32_t command_list_base_address;
  uint32_t command_list_base_address_upper;

  uint32_t fis_base_address;
  uint32_t fis_base_address_upper;

  uint32_t interrupt_status;
  uint32_t interrupt_enable;

  uint32_t command_status;
  uint32_t task_file_data;
  uint32_t signature;

  uint32_t sata_status;
  uint32_t sata_control;
  uint32_t sata_error;
  uint32_t sata_active;

  uint32_t command_issue;
  uint32_t sata_notification;

  uint32_t fis_switch_control;
  uint32_t reserved[11];
  uint32_t vendor[4];
} __attribute__((packed)) AHCIPort;

typedef struct AHCIHostBusAdapter {
  uint32_t host_capability;
  uint32_t global_host_control;

  uint32_t interrupt_status;
  uint32_t port_implemented;
  
  uint32_t version;

  uint32_t command_completion_control;
  uint32_t command_completion_ports;

  uint32_t enclosure_management_location;
  uint32_t enclosure_management_control;

  uint32_t extended_host_capabilities;
  uint32_t bios_handoff_control;

  uint8_t reserved[0xA0 - 0x2C];
  uint8_t vendor[0x100 - 0xA0];

  AHCIPort ports[32];
} __attribute__((packed)) AHCIHostBusAdapter;

typedef struct AHCICommandHeader {
  uint8_t command_fis_length : 5;
  
  uint8_t atapi : 1;
  uint8_t write : 1;
  uint8_t prefetchable : 1;
  uint8_t reset : 1;
  uint8_t bist : 1;
  uint8_t clear_busy : 1;
  uint8_t reserved0 : 1;
  
  uint8_t port_multiplier_port : 4;
  
  uint16_t physical_region_desc_table_length;
  volatile uint32_t physical_region_desc_table_byte_count;
  
  uint32_t command_table_desc_base_address;
  uint8_t command_table_desc_base_address_upper;

  uint32_t reserved1[4];
} __attribute__((packed)) AHCICommandHeader;

typedef struct AHCIPhysRegionDescTableEntry {
  uint32_t data_base_address;
  uint32_t data_base_address_upper;
  uint32_t reserved0;

  uint32_t byte_count : 22;
  uint32_t reserved1 : 9;

  uint32_t interrupt_on_complete;
} __attribute__((packed)) AHCIPhysRegionDescTableEntry;

typedef struct AHCICommandTable {
  uint8_t command_fis[64];
  uint8_t atapi_command[16];
  uint8_t reserved[48];
  AHCIPhysRegionDescTableEntry phys_region_desc_table_entry;
} __attribute__((packed)) AHCICommandTable;

typedef struct AHCIRegisterH2D {
  uint8_t fis_type;
  uint8_t port_multiplier : 4;
  uint8_t reserved0 : 3;
  uint8_t is_command : 1;
  uint8_t feature_low;
  uint8_t lba0;
  uint8_t lba1;
  uint8_t lba2;
  uint8_t device;
  uint8_t lba3;
  uint8_t lba4;
  uint8_t lba5;
  uint8_t feature_high;
  uint8_t count_low;
  uint8_t count_high;
  uint8_t isochronous_command_complete;
  uint8_t control;
  uint8_t reserved1[4];
} __attribute__((packed)) AHCIRegisterH2D;

typedef struct AHCIController {
  AHCIHostBusAdapter* host_bus_adapter;
  uint32_t port_count;
  bool ports_implemented[32];
} AHCIController;

bool ahci_init(uint32_t pci_base_address);
void ahci_probe_ports(AHCIController* controller);
bool ahci_port_init(AHCIController* controller, int port);
int ahci_find_command_slot(AHCIPort* port);
bool ahci_read_sectors(int port, uint64_t address, uint32_t count, void* buffer);
bool ahci_write_sectors(int port, uint64_t address, uint32_t count, void* buffer);
void ahci_stop_port(AHCIPort* port);
void ahci_start_port(AHCIPort* port);

#endif
