#ifndef DEVICE_H
#define DEVICE_H

#include "stdint.h"
#include "stdbool.h"

#define DEVICE_MANAGER_MAX_DEVICES 16

typedef enum DeviceType {
  DEVICE_TTYPE_UNKNOWN = 0,
  DEVICE_TYPE_BYTE = 1,
  DEVICE_TYPE_BLOCK = 2
} DeviceType;

typedef struct Device {
  char* name;
  uint32_t uinque_id;
  DeviceType type;

  bool (*read)(struct Device* device, uint32_t address, uint8_t* buffer, uint32_t size);
  bool (*write)(struct Device* device, uint32_t address, uint8_t* buffer, uint32_t size);
  
  void* additional_data;
} Device;

void device_manager_init();

uint16_t device_manager_add(Device* device);

Device* device_manager_get(uint16_t id);

Device* device_manager_get_from_unique_id(uint32_t uinque_id);

uint16_t device_manager_get_device_count();

#endif
