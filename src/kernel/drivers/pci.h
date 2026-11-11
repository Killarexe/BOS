#ifndef PCI_H
#define PCI_H

#include "stdint.h"

#define PCI_MAX_DEVICES 32

#define PCI_CONFIG_ADDRESS 0xCF8
#define PCI_CONFIG_DATA 0xCFC

#define PCI_REGISTER_VENDOR_ID                  0x00
#define PCI_REGISTER_DEVICE_ID                  0x02
#define PCI_REGISTER_COMMAND                    0x04
#define PCI_REGISTER_STATUS                     0x06
#define PCI_REGISTER_REVISION_ID                0x08
#define PCI_REGISTER_PROGRAMING_INTERFACE       0x09
#define PCI_REGISTER_SUBCLASS_CODE              0x0A
#define PCI_REGISTER_CLASS_CODE                 0x0B
#define PCI_REGISTER_CACHE_LINE_SIZE            0x0C
#define PCI_REGISTER_LATENCY_TIMER              0x0D
#define PCI_REGISTER_HEADER_TYPE                0x0E
#define PCI_REGISTER_BUILT_IN_SELF_TEST         0x0F

#define PCI_REGISTER_BASE_ADDRESS0              0x10
#define PCI_REGISTER_BASE_ADDRESS1              0x14
#define PCI_REGISTER_BASE_ADDRESS2              0x18
#define PCI_REGISTER_BASE_ADDRESS3              0x1C
#define PCI_REGISTER_BASE_ADDRESS4              0x20
#define PCI_REGISTER_BASE_ADDRESS5              0x24
#define PCI_REGISTER_CARDBUS_CIS_POINTER        0x28
#define PCI_REGISTER_SUBSYSTEM_VENDOR_ID        0x2C
#define PCI_REGISTER_SUBSYSTEM_ID               0x2E
#define PCI_REGISTER_EXPANSION_ROM_BASE_ADDRESS 0x30
#define PCI_REGISTER_CAPABILITES_POINTER        0x34
#define PCI_REGISTER_INTERRUPT_LINE             0x3C
#define PCI_REGISTER_INTERRUPT_PIN              0x3D
#define PCI_REGISTER_MIN_GRANT                  0x3E
#define PCI_REGISTER_MAX_LATENCY                0x3F

typedef enum PCIStatus {
  PCI_STATUS_INTERRUPT = 0x0008,
  PCI_STATUS_CAPABILITIES_LIST = 0x0010,
  PCI_STATUS_33MHZ = 0x0000,
  PCI_STATUS_66MHZ = 0x0020,
  PCI_STATUS_FAST_BACK_TO_BACK = 0x0080,
  PCI_STATUS_MASTER_DATA_PARITY_ERROR = 0x0100,
  PCI_STATUS_TIMING_FAST = 0x0000,
  PCI_STATUS_TIMING_MEDIUM = 0x0200,
  PCI_STATUS_TIMING_SLOW = 0x0400,
  PCI_STATUS_SIGNALED_TARGET_ABORT = 0x0800,
  PCI_STATUS_RECEVED_TARGET_ABORT = 0x1000,
  PCI_STATUS_RECEVED_MATSER_ABORT = 0x2000,
  PCI_STATUS_SIGNALED_SYSTEM_ERROR = 0x4000,
  PCI_STATUS_DETECTED_PARITY_ERROR = 0x8000,
} PCIStatus;

typedef enum PCICommand {
  PCI_COMMAND_IO_SPACE = 0x0001,
  PCI_COMMAND_MEMORY_SPACE = 0x0002,
  PCI_COMMAND_BUS_MASTER = 0x0004,
  PCI_COMMAND_SPECIAL_CYCLES = 0x0008,
  PCI_COMMAND_MEMORY_WRITE_AND_INVALID_ENABLE = 0x0010,
  PCI_COMMAND_VGA_PALETTE_SNOOP = 0x0020,
  PCI_COMMAND_PARITY_ERROR_RESPONSE = 0x0040,
  PCI_COMMAND_SERRS_ENABLE = 0x0100,
  PCI_COMMAND_FAST_BACK_TO_BACK_ENABLE = 0x0200,
  PCI_COMMAND_INTERRUPT_DISABLE = 0x0400,
} PCICommand;

typedef enum PCIHeaderType {
  PCI_HEADER_TYPE_GENERAL = 0x00,
  PCI_HEADER_TYPE_PCI_TO_PCI = 0x01,
  PCI_HEADER_TYPE_PCI_TO_CARDBUS = 0x02
} PCIHeaderType;

typedef enum PCIInterruptPin {
  PCI_INTERRUPT_PIN_NONE = 0x00,
  PCI_INTERRUPT_PIN_A = 0x01,
  PCI_INTERRUPT_PIN_B = 0x02,
  PCI_INTERRUPT_PIN_C = 0x03,
  PCI_INTERRUPT_PIN_D = 0x04,
} PCIInterruptPin;

typedef struct PCIGeneralHeader {
  uint32_t base_addresses[6];
  uint32_t cardbus_cis_pointer;
  uint16_t subsystem_vendor_id;
  uint16_t subsystem_id;
  uint32_t expansion_rom_base_address;
  uint8_t capabilities_pointer;
  uint8_t _reserved_byte;
  uint16_t _reserved_word;
  uint32_t _reserved_long;
  uint8_t interrupt_line;
  PCIInterruptPin interrupt_pin;
  uint8_t min_grant;
  uint8_t max_latency;
} PCIGeneralHeader;

typedef struct PCIToPCIHeader {
  // TODO
} PCIToPCIHeader;

typedef struct PCIToCardBusHeader {
  // TODO
} PCIToCardBusHeader;

typedef struct PCIHeader {
  uint16_t vendor_id;
  uint16_t device_id;
  PCICommand command;
  PCIStatus status;
  uint8_t revision_id;
  uint8_t programming_interface;
  uint8_t subclass_code;
  uint8_t class_code;
  uint8_t cache_line_size;
  uint8_t latency_timer;
  PCIHeaderType header_type;
  uint8_t built_in_self_test;
  union {
    PCIGeneralHeader general_header;
    PCIToPCIHeader pci_to_pci_header;
    PCIToCardBusHeader pci_to_cardbus_header;
  } header_extension;
} PCIHeader;

typedef struct PCIDevice {
  uint8_t bus;
  uint8_t slot;
  uint8_t functions_count;
  PCIHeader headers[8];
} PCIDevice;

uint32_t pci_read_register_long(uint8_t bus, uint8_t slot, uint8_t function, uint8_t reg);

uint16_t pci_read_register_word(uint8_t bus, uint8_t slot, uint8_t function, uint8_t reg);

uint8_t pci_read_register_byte(uint8_t bus, uint8_t slot, uint8_t function, uint8_t reg);

void pci_write_register_word(uint8_t bus, uint8_t slot, uint8_t function, uint8_t reg, uint16_t value);

void pci_probe();

PCIDevice* pci_get_device(uint8_t id);

uint8_t pci_get_device_count();

uint16_t pci_get_io_port(uint32_t base_address);

#endif
