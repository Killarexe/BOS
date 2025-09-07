#include "pci.h"
#include "../io.h"
#include "stdint.h"
#include "stdbool.h"
#include "string.h"

PCIDevice pci_devices[PCI_MAX_DEVICES];
uint8_t pci_devices_last_index;

uint32_t pci_read_register_long(uint8_t bus, uint8_t slot, uint8_t function, uint8_t reg) {
  uint32_t address = 0x80000000 |
    ((uint32_t)bus << 16) |
    ((uint32_t)slot << 11) |
    ((uint32_t)function << 8) |
    (reg & 0xFC);

  outl(PCI_CONFIG_ADDRESS, address);

  return inl(PCI_CONFIG_DATA);
}

uint16_t pci_read_register_word(uint8_t bus, uint8_t slot, uint8_t function, uint8_t reg) {
  uint32_t data = pci_read_register_long(bus, slot, function, reg);
  return (data >> ((reg & 2) * 8)) & 0xFFFF;
}

uint8_t pci_read_register_byte(uint8_t bus, uint8_t slot, uint8_t function, uint8_t reg) {
  uint32_t data = pci_read_register_long(bus, slot, function, reg);
  return (data >> ((reg & 3) * 8)) & 0xFF;
}

void pci_write_register_word(uint8_t bus, uint8_t slot, uint8_t function, uint8_t reg, uint16_t value) {
  uint32_t address = 0x80000000 |
    ((uint32_t)bus << 16) |
    ((uint32_t)slot << 11) |
    ((uint32_t)function << 8) |
    (reg & 0xFC);

  outl(PCI_CONFIG_ADDRESS, address);

  uint32_t value_long = inl(PCI_CONFIG_DATA);
  uint32_t shift = (reg & 2) * 8;
  value_long = ((value_long & ~(0xFFFF << shift)) | ((uint32_t)value << shift));
  outl(PCI_CONFIG_DATA, value_long);
}

bool pci_device_exists(uint8_t bus, uint8_t slot, uint8_t function) {
  return pci_read_register_word(bus, slot, function, PCI_REGISTER_VENDOR_ID) != 0xFFFF;
}

PCIGeneralHeader pci_get_general_header(uint8_t bus, uint8_t slot, uint8_t function) {
  PCIGeneralHeader header;
  header.base_addresses[0] = pci_read_register_long(bus, slot, function, PCI_REGISTER_BASE_ADDRESS0);
  header.base_addresses[1] = pci_read_register_long(bus, slot, function, PCI_REGISTER_BASE_ADDRESS1);
  header.base_addresses[2] = pci_read_register_long(bus, slot, function, PCI_REGISTER_BASE_ADDRESS2);
  header.base_addresses[3] = pci_read_register_long(bus, slot, function, PCI_REGISTER_BASE_ADDRESS3);
  header.base_addresses[4] = pci_read_register_long(bus, slot, function, PCI_REGISTER_BASE_ADDRESS4);
  header.base_addresses[5] = pci_read_register_long(bus, slot, function, PCI_REGISTER_BASE_ADDRESS5);
  header.cardbus_cis_pointer = pci_read_register_long(bus, slot, function, PCI_REGISTER_CARDBUS_CIS_POINTER);
  header.subsystem_vendor_id = pci_read_register_word(bus, slot, function, PCI_REGISTER_SUBSYSTEM_VENDOR_ID);
  header.subsystem_id = pci_read_register_word(bus, slot, function, PCI_REGISTER_SUBSYSTEM_ID);
  header.expansion_rom_base_address = pci_read_register_long(bus, slot, function, PCI_REGISTER_EXPANSION_ROM_BASE_ADDRESS);
  header.capabilities_pointer = pci_read_register_byte(bus, slot, function, PCI_REGISTER_CAPABILITES_POINTER);
  header.interrupt_line = pci_read_register_byte(bus, slot, function, PCI_REGISTER_INTERRUPT_LINE);
  header.interrupt_pin = pci_read_register_byte(bus, slot, function, PCI_REGISTER_INTERRUPT_PIN);
  header.min_grant = pci_read_register_byte(bus, slot, function, PCI_REGISTER_MIN_GRANT);
  header.max_latency = pci_read_register_byte(bus, slot, function, PCI_REGISTER_MAX_LATENCY);
  return header;
}

PCIToPCIHeader pci_get_pci_to_pci_header(uint8_t bus, uint8_t slot, uint8_t function) {
  PCIToPCIHeader header;
  return header;
}

PCIToCardBusHeader pci_get_pci_to_cardbus_header(uint8_t bus, uint8_t slot, uint8_t function) {
  PCIToCardBusHeader header;
  return header;
}

void pci_get_header(PCIHeader* header, uint8_t bus, uint8_t slot, uint8_t function) {
  header->device_id = pci_read_register_word(bus, slot, function, PCI_REGISTER_DEVICE_ID);
  header->command = pci_read_register_word(bus, slot, function, PCI_REGISTER_COMMAND);
  header->status = pci_read_register_word(bus, slot, function, PCI_REGISTER_STATUS);
  header->vendor_id = pci_read_register_word(bus, slot, function, PCI_REGISTER_VENDOR_ID);
  header->revision_id = pci_read_register_byte(bus, slot, function, PCI_REGISTER_REVISION_ID);
  header->programming_interface = pci_read_register_byte(bus, slot, function, PCI_REGISTER_PROGRAMING_INTERFACE);
  header->subclass_code = pci_read_register_byte(bus, slot, function, PCI_REGISTER_SUBCLASS_CODE);
  header->class_code = pci_read_register_byte(bus, slot, function, PCI_REGISTER_CLASS_CODE);
  header->cache_line_size = pci_read_register_byte(bus, slot, function, PCI_REGISTER_CACHE_LINE_SIZE);
  header->latency_timer = pci_read_register_byte(bus, slot, function, PCI_REGISTER_LATENCY_TIMER);
  header->header_type = pci_read_register_byte(bus, slot, function, PCI_REGISTER_HEADER_TYPE) & 0x7F;
  header->built_in_self_test = pci_read_register_byte(bus, slot, function, PCI_REGISTER_BUILT_IN_SELF_TEST);

  switch (header->header_type) {
    case PCI_HEADER_TYPE_GENERAL:
      header->header_extension.general_header = pci_get_general_header(bus, slot, function);
      break;
    case PCI_HEADER_TYPE_PCI_TO_PCI:
      header->header_extension.pci_to_pci_header = pci_get_pci_to_pci_header(bus, slot, function);
      break;
    case PCI_HEADER_TYPE_PCI_TO_CARDBUS:
      header->header_extension.pci_to_cardbus_header = pci_get_pci_to_cardbus_header(bus, slot, function);
      break;
    default:
      break;
  }
}

bool pci_try_get_device(PCIDevice* device, uint8_t bus, uint8_t slot) {
  device->bus = bus;
  device->slot = slot;
  device->functions_count = 0;

  if (!pci_device_exists(bus, slot, 0)) {
    return false;
  }

  if (pci_read_register_byte(bus, slot, 0, PCI_REGISTER_HEADER_TYPE) & 0x80) { 
    for (uint8_t function = 0; function < 8; function++) {
      if (pci_device_exists(bus, slot, function)) {
        pci_get_header(&device->headers[function], bus, slot, function);
        device->functions_count++;
      }
    }
  } else {
    if (pci_device_exists(bus, slot, 0)) {
      pci_get_header(&device->headers[0], bus, slot, 0);
      device->functions_count++;
    }
  }

  return device->functions_count > 0;
}

bool pci_add_device(PCIDevice* device) {
  if (pci_devices_last_index >= PCI_MAX_DEVICES) {
    return false;
  }

  pci_devices[pci_devices_last_index] = *device;
  pci_devices_last_index++;
  return true;
}

void pci_probe() {
  pci_devices_last_index = 0;
  memset(pci_devices, 0, PCI_MAX_DEVICES * sizeof(PCIDevice));

  PCIDevice device;
  for (uint16_t bus = 0; bus < 0x100; bus++) {
    for (uint16_t slot = 0; slot < 0x20; slot++) {
      if (!pci_try_get_device(&device, bus, slot)) {
        continue;
      }
      if (!pci_add_device(&device)) {
        return;
      }
    }
  }
}

PCIDevice* pci_get_device(uint8_t id) {
  if (id >= pci_devices_last_index) {
    return nullptr;
  }

  return &pci_devices[id];
} 

uint8_t pci_get_device_count() {
  return pci_devices_last_index;
}

uint16_t pci_get_io_port(uint32_t base_address) {
  if (base_address & 1) {
    return base_address & 0xFFFC;
  }

  return 0;
}
