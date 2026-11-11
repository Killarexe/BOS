#include "device.h"

#include "string.h"

Device devices[DEVICE_MANAGER_MAX_DEVICES];
uint16_t device_last_index;

void device_manager_init() {
  memset(devices, 0, DEVICE_MANAGER_MAX_DEVICES * sizeof(Device));
  device_last_index = 0;
}

uint16_t device_manager_add(Device* device) {
  if (device_last_index >= DEVICE_MANAGER_MAX_DEVICES) {
    return 0; 
  }

  devices[device_last_index] = *device;
  device_last_index++;
  return device_last_index - 1;
}

Device* device_manager_get(uint16_t id) {
  if (id >= DEVICE_MANAGER_MAX_DEVICES) {
    return nullptr;
  }
  return &devices[id];
}

Device* device_manager_get_from_unique_id(uint32_t uinque_id) {
  for (uint16_t i = 0; i < device_last_index; i++) {
    if (devices[i].uinque_id == uinque_id) {
      return &devices[i];
    }
  }
  return nullptr;
}

uint16_t device_manager_get_device_count() {
  return device_last_index;
}
