#ifndef AHCI_H
#define AHCI_H

#include "stdint.h"
#include "stdbool.h"
#include "device.h"

typedef enum AHCIRegister {
  AHCI_REGISTER_HOST_CAPABILITIES = 0x00,
  AHCI_REGISTER_GLOBAL_HOST_CONTROL = 0x04,
  AHCI_REGISTER_INTERRUPT_STATUS = 0x08,
  AHCI_REGISTER_PORTS_IMPLEMENTED = 0x0C,
  AHCI_REGISTER_VERSION = 0x10,
  AHCI_REGISTER_COMMAND_COMPLETION_CONTROL = 0x14,
  AHCI_REGISTER_COMMAND_COMPLETION_PORTS = 0x18,
  AHCI_REGISTER_ENCLOSURE_MANAGEMENT_LOCATION = 0x1C,
  AHCI_REGISTER_ENCLOSURE_MANAGEMENT_CONTROL = 0x20,
  AHCI_REGISTER_EXTENDED_HOST_CAPABILITIES = 0x24,
  AHCI_REGISTER_BIOS_HANDOFF_CONTROL = 0x28
} AHCIRegister;

typedef enum AHCIPortRegister {
  AHCI_PORT_REGISTER_COMMAND_LIST_BASE_ADDRESS = 0x00,
  AHCI_PORT_REGISTER_COMMAND_LIST_BASE_ADDRESS_UPPER = 0x04,
  AHCI_PORT_REGISTER_FIS_BASE_ADDRESS = 0x08,
  AHCI_PORT_REGISTER_FIS_BASE_ADDRESS_UPPER = 0x0C,
  AHCI_PORT_REGISTER_INTERRUPT_STATUS = 0x10,
  AHCI_PORT_REGISTER_INTERRUPT_ENABLE = 0x14,
  AHCI_PORT_REGISTER_COMMAND_STATUS = 0x18,
  AHCI_PORT_REGISTER_TASK_FILE_DATA = 0x20,
  AHCI_PORT_REGISTER_SIGNATURE = 0x24,
  AHCI_PORT_REGISTER_SATA_STATUS = 0x28,
  AHCI_PORT_REGISTER_SATA_CONTROL = 0x2C,
  AHCI_PORT_REGISTER_SATA_ERROR = 0x30,
  AHCI_PORT_REGISTER_SATA_ACTIVE = 0x34,
  AHCI_PORT_REGISTER_COMMAND_ISSUE = 0x38,
} AHCIPortRegister;

typedef enum AHCIGlobalHostControl {
  AHCI_GLOBAL_HOST_CONTROL_AHCI_ENABLE = (1 << 31),
  AHCI_GLOBAL_HOST_CONTROL_MRSM = (1 << 2),
  AHCI_GLOBAL_HOST_CONTROL_INTERRUPT_ENABLE = (1 << 1),
  AHCI_GLOBAL_HOST_CONTROL_RESET = (1 << 0)
} AHCIGlobalHostControl;

typedef enum AHCICommandRegister {
  AHCI_COMMAND_REGISTER_START = (1 << 0),
  AHCI_COMMAND_REGISTER_SUD = (1 << 1),
  AHCI_COMMAND_REGISTER_POD = (1 << 2),
  AHCI_COMMAND_REGISTER_CLO = (1 << 3),
  AHCI_COMMAND_REGISTER_FRE = (1 << 4),
  AHCI_COMMAND_REGISTER_CCS_MASK = (0x1F << 8),
  AHCI_COMMAND_REGISTER_MPSS = (1 << 13),
  AHCI_COMMAND_REGISTER_FR = (1 << 14),
  AHCI_COMMAND_REGISTER_CR = (1 << 15),
  AHCI_COMMAND_REGISTER_CPS = (1 << 16),
  AHCI_COMMAND_REGISTER_PMA = (1 << 17),
  AHCI_COMMAND_REGISTER_HPCP = (1 << 18),
  AHCI_COMMAND_REGISTER_MPSP = (1 << 19),
  AHCI_COMMAND_REGISTER_CPD = (1 << 20),
  AHCI_COMMAND_REGISTER_ESP = (1 << 21),
  AHCI_COMMAND_REGISTER_FBSCP = (1 << 22),
  AHCI_COMMAND_REGISTER_APSTE = (1 << 23),
  AHCI_COMMAND_REGISTER_ATAPI = (1 << 24),
  AHCI_COMMAND_REGISTER_DLAE = (1 << 25),
  AHCI_COMMAND_REGISTER_ALPE = (1 << 26),
  AHCI_COMMAND_REGISTER_ASP = (1 << 27),
  AHCI_COMMAND_REGISTER_MASK = (0x0F << 28)
} AHCICommandRegister;

typedef enum AHCIStatusRegister {
  AHCI_STATUS_REGISTER_MASK = 0x0F,
  AHCI_STATUS_REGISTER_PRESENT = 0x03,
} AHCIStatusRegister;

typedef enum AHCIFISTypes {
  AHCI_FIS_TYPE_REGISTER_H2D = 0x27,
  AHCI_FIS_TYPE_REGISTER_D2H = 0x34,
  AHCI_FIS_TYPE_DMA_ACT = 0x39,
  AHCI_FIS_TYPE_DMA_SETUP = 0x41,
  AHCI_FIS_TYPE_DATA = 0x46,
  AHCI_FIS_TYPE_BIST = 0x58,
  AHCI_FIS_TYPE_PIO_SETUP = 0x5F,
  AHCI_FIS_TYPE_DEV_BITS = 0xA1
} AHCIFISTypes;

typedef enum ATACommands {
  ATA_COMMAND_READ_DMA_EX = 0x25,
  ATA_COMMAND_WRITE_DMA_EX = 0x35,
} ATACommands;

typedef struct AHCIPort {
  uint32_t command_list_base_address;
  uint32_t command_list_base_address_upper;

  uint32_t fis_base_address;
  uint32_t fis_base_address_upper;

  uint32_t interrupt_status;
  uint32_t interrupt_enable;

  uint32_t command_status;
  uint32_t reserved1;
  uint32_t task_file_data;
  uint32_t signature;

  uint32_t sata_status;
  uint32_t sata_control;
  uint32_t sata_error;
  uint32_t sata_active;

  uint32_t command_issue;
  uint32_t sata_notification;

  uint32_t fis_switch_control;
  uint32_t reserved2[11];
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
  uint8_t command;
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

void ahci_probe();
bool ahci_init(uint32_t pci_base_address);
void ahci_probe_ports(AHCIController* controller);
bool ahci_port_init(AHCIController* controller, int port);
int ahci_find_command_slot(AHCIPort* port);
void ahci_stop_port(AHCIPort* port);
void ahci_start_port(AHCIPort* port);

bool ahci_read_sectors(int port, uint64_t address, uint32_t count, void* buffer);
bool ahci_write_sectors(int port, uint64_t address, uint32_t count, void* buffer);

bool ahci_read(Device* device, uint32_t address, uint8_t* buffer, uint32_t size);
bool ahci_write(Device* device, uint32_t address, uint8_t* buffer, uint32_t size);

#endif
