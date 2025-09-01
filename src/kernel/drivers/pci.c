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
  value_long = (value_long & ~(0xFFFF << shift) | ((uint32_t)value << shift));
  outl(PCI_CONFIG_DATA, value_long);
}

bool pci_device_exists(uint8_t bus, uint8_t slot, uint8_t function) {
  return pci_read_register_word(bus, slot, function, PCI_REGISTER_VENDOR_ID) != 0xFFFF;
}

PCIGeneralHeader pci_get_general_header(uint8_t bus, uint8_t slot, uint8_t function) {
  PCIGeneralHeader header;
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

bool pci_try_get_device(PCIDevice* device, uint8_t bus, uint8_t slot, uint8_t function) {
  if (!pci_device_exists(bus, slot, function)) {
    return false;
  }
  
  device->bus = bus;
  device->slot = slot;
  device->function = function;

  device->header.device_id = pci_read_register_word(bus, slot, function, PCI_REGISTER_DEVICE_ID);
  device->header.command = pci_read_register_word(bus, slot, function, PCI_REGISTER_COMMAND);
  device->header.status = pci_read_register_word(bus, slot, function, PCI_REGISTER_STATUS);
  device->header.vendor_id = pci_read_register_word(bus, slot, function, PCI_REGISTER_VENDOR_ID);
  device->header.revision_id = pci_read_register_byte(bus, slot, function, PCI_REGISTER_REVISION_ID);
  device->header.programming_interface = pci_read_register_byte(bus, slot, function, PCI_REGISTER_PROGRAMING_INTERFACE);
  device->header.subclass_code = pci_read_register_byte(bus, slot, function, PCI_REGISTER_SUBCLASS_CODE);
  device->header.class_code = pci_read_register_byte(bus, slot, function, PCI_REGISTER_CLASS_CODE);
  device->header.cache_line_size = pci_read_register_byte(bus, slot, function, PCI_REGISTER_CACHE_LINE_SIZE);
  device->header.latency_timer = pci_read_register_byte(bus, slot, function, PCI_REGISTER_LATENCY_TIMER);
  device->header.header_type = pci_read_register_byte(bus, slot, function, PCI_REGISTER_HEADER_TYPE);
  device->header.built_in_self_test = pci_read_register_byte(bus, slot, function, PCI_REGISTER_BUILT_IN_SELF_TEST);

  switch (device->header.header_type) {
    case PCI_HEADER_TYPE_GENERAL:
      device->header.header_extension.general_header = pci_get_general_header(bus, slot, function);
      break;
    case PCI_HEADER_TYPE_PCI_TO_PCI:
      device->header.header_extension.pci_to_pci_header = pci_get_pci_to_pci_header(bus, slot, function);
      break;
    case PCI_HEADER_TYPE_PCI_TO_CARDBUS:
      device->header.header_extension.pci_to_cardbus_header = pci_get_pci_to_cardbus_header(bus, slot, function);
      break;
    default:
      break;
  }

  return true;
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
  for (uint16_t bus = 0; bus < 256; bus++) {
    for (uint16_t slot = 0; slot < 256; slot++) {
      for (uint16_t function = 0; function < 256; function++) {
        if (!pci_try_get_device(&device, bus, slot, function)) {
          continue;
        }
        if (!pci_add_device(&device)) {
          return;
        }
      }
    }
  }
}

PCIDevice* pci_get_device(uint8_t id) {
  if (id >= PCI_MAX_DEVICES) {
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
