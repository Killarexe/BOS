#include "uhci.h"
#include "../stdlib.h"
#include "../string.h"
#include "pit.h"
#include "../io.h"
#include "pci.h"
#include "device.h"
#include "stdio.h"
#include "../interrupts/irq.h"

UHCIController controller;

void* uhci_alloc_aligned(uint32_t size, uint32_t align) {
  void* pointer = malloc(size + align - 1);
  if (!pointer) {
    return nullptr;
  }

  uint32_t aligned = (uint32_t)(pointer + align - 1) & ~(align - 1);
  return (void*)aligned;
}

UHCITransferDescriptor* uhci_create_transfer_desciptor(uint32_t token, void* buffer, uint32_t length) {
  UHCITransferDescriptor* descriptor = uhci_alloc_aligned(sizeof(UHCITransferDescriptor), 16);
  if (!descriptor) {
    return nullptr;
  }

  memset(descriptor, 0, sizeof(UHCITransferDescriptor));

  descriptor->link_pointer = UHCI_TRANS_DESC_LINK_PTR_TERMINATE;
  descriptor->control_status = UHCI_TRANS_DESC_CTRL_STAT_ACTIVE | (3 << 27);
  descriptor->usb_token = token;
  descriptor->data_buffer = (uint32_t)buffer;
  descriptor->data = buffer;
  descriptor->length = length;
  descriptor->completed = false;

  return descriptor;
}

UHCIQueueHead* uhci_create_queue_head(void) {
  UHCIQueueHead* queue_head = uhci_alloc_aligned(sizeof(UHCIQueueHead), 16);
  if (!queue_head) {
    return nullptr;
  }

  memset(queue_head, 0, sizeof(UHCIQueueHead));

  queue_head->head_pointer = UHCI_TRANS_DESC_LINK_PTR_TERMINATE;
  queue_head->element_pointer = UHCI_TRANS_DESC_LINK_PTR_TERMINATE;

  return queue_head;
}

bool uhci_wait_transfer_descriptor(UHCITransferDescriptor* transfer_descriptor, uint32_t timeout_ms) {
  uint32_t timeout = timeout_ms;

  while (timeout-- && (transfer_descriptor->control_status & UHCI_TRANS_DESC_CTRL_STAT_ACTIVE)) {
    pit_sleep(1);
  }

  transfer_descriptor->completed = true;
  return !(transfer_descriptor->control_status & UHCI_TRANS_DESC_CTRL_STAT_ACTIVE);
}

bool uhci_control_transfer(uint8_t device_address, USBSetup* setup, void* data, uint32_t length) {
  uint32_t setup_token = (sizeof(USBSetup) - 1) << 21 | device_address << 8 | USB_TOKEN_TYPE_SETUP;
  UHCITransferDescriptor* setup_descriptor = uhci_create_transfer_desciptor(setup_token, setup, sizeof(USBSetup));
  if (!setup_descriptor) {
    return false;
  }

  UHCITransferDescriptor* data_descriptor = nullptr;
  UHCITransferDescriptor* status_descriptor = nullptr;

  if (data && length > 0) {
    uint8_t data_token = (setup->request_type & 0x80) ? USB_TOKEN_TYPE_IN : USB_TOKEN_TYPE_OUT;
    uint32_t token = ((length - 1) << 21) | (device_address << 8) | data_token | (1 << 19);
    data_descriptor = uhci_create_transfer_desciptor(token, data, length);
    
    if (!data_descriptor) {
      free(setup_descriptor);
      return false;
    }

    setup_descriptor->link_pointer = (uint32_t)data_descriptor;
  }

  uint8_t status_token = (setup->request_type & 0x80) ? USB_TOKEN_TYPE_OUT : USB_TOKEN_TYPE_IN;
  uint32_t status_token_value = (device_address << 8) | status_token | (1 << 19);
  status_descriptor = uhci_create_transfer_desciptor(status_token_value, nullptr, 0);
  if (!status_descriptor) {
    free(setup_descriptor);
    if (data_descriptor) {
      free(data_descriptor);
    }
    return false;
  }

  if (data_descriptor) {
    data_descriptor->link_pointer = (uint32_t)status_descriptor;
  } else {
    setup_descriptor->link_pointer = (uint32_t)status_descriptor;
  }

  controller.control_queue_head->element_pointer = (uint32_t)setup_descriptor;

  bool success = uhci_wait_transfer_descriptor(setup_descriptor, 1000);
  if (data_descriptor && success) {
    success = uhci_wait_transfer_descriptor(data_descriptor, 1000);
  }
  if (success) {
    success = uhci_wait_transfer_descriptor(status_descriptor, 1000);
  }

  if (setup_descriptor->control_status & (UHCI_TRANS_DESC_CTRL_STAT_STALLED | UHCI_TRANS_DESC_CTRL_STAT_BABBLE | UHCI_TRANS_DESC_CTRL_STAT_TIMEOUT_ERROR)) {
    success = false;
  }

  controller.control_queue_head->element_pointer = UHCI_TRANS_DESC_LINK_PTR_TERMINATE;
  free(setup_descriptor);
  if (data_descriptor) {
    free(data_descriptor);
  }
  free(status_descriptor);

  return success;
}

bool uhci_get_device_descriptor(uint8_t device_address, USBDeviceDescriptor* descriptor) {
  USBSetup setup = {
    .request_type = 0x80,
    .request = USB_REQUEST_TYPE_GET_DESCRIPTOR,
    .value = (USB_DESCRIPTOR_TYPE_DEVICE << 8),
    .index = 0,
    .length = sizeof(USBDeviceDescriptor)
  };

  return uhci_control_transfer(device_address, &setup, descriptor, sizeof(USBDeviceDescriptor));
}

bool uhci_set_address(uint8_t old_address, uint8_t new_address) {
  USBSetup setup = {
    .request_type = 0x00,
    .request = USB_REQUEST_TYPE_SET_ADDRESS,
    .value = new_address,
    .index = 0,
    .length = 0
  };

  return uhci_control_transfer(old_address, &setup, nullptr, 0);
}

void uhci_reset_port(uint8_t port) {
  uint16_t port_register = (port == 0) ? UHCI_REGISTER_PORT_STATUS_CONTROL_1 : UHCI_REGISTER_PORT_STATUS_CONTROL_2;

  outw(controller.io_base + port_register, UHCI_STAT_CTRL_REG_PORT_RESET);
  pit_sleep(50);

  outw(controller.io_base + port_register, 0);
  pit_sleep(10);

  uint16_t status = inw(controller.io_base + port_register);
  outw(controller.io_base + port_register, status | UHCI_STAT_CTRL_REG_PORT_ENABLED);
}

bool uhci_enumerate_device(uint8_t port) {
  //printf("Enumerating USB port %u...\n", port);
  uint16_t port_register = (port == 0) ? UHCI_REGISTER_PORT_STATUS_CONTROL_1 : UHCI_REGISTER_PORT_STATUS_CONTROL_2;
  uint16_t status = inw(controller.io_base + port_register);

  if (!(status & UHCI_STAT_CTRL_REG_CURRENT_CONNECT_STATUS)) {
    printf("[ERROR]: UHCI Status control not connected...\n");
    return false;
  }

  uhci_reset_port(port);

  status = inw(controller.io_base + port_register);
  bool low_speed = (status & UHCI_STAT_CTRL_REG_LOW_SPEED_DEVICE_ATTACHED) != 0;

  int device_index = -1;
  for (int i = 0; i < MAX_USB_DEVICES; i++) {
    if (!controller.devices[i].connected) {
      device_index = i;
      break;
    }
  }

  if (device_index == -1) {
    printf("[ERROR]: UHCI Error, can't support over %u USB devices...\n", MAX_USB_DEVICES);
    return false;
  }

  USBDevice* device = &controller.devices[device_index];
  device->port = port;
  device->low_speed = low_speed;
  device->address = 0;

  if (!uhci_get_device_descriptor(0, &device->descriptor)) {
    printf("[ERROR]: UHCI Error, failed to get USB descriptor...\n");
    return false;
  }

  uint8_t new_address = controller.next_address++;
  if (!uhci_set_address(0, new_address)) {
    printf("[ERROR]: UHCI Error, failed to set USB address...\n");
    return false;
  }

  device->address = new_address;
  device->connected = true;

  Device usb_device;
  usb_device.name = "USB Device";
  usb_device.uinque_id = port;
  usb_device.type = DEVICE_TYPE_BLOCK;
  usb_device.read = nullptr;
  usb_device.write = nullptr;
  usb_device.additional_data = &controller.devices[device_index];
  device_manager_add(&usb_device);

  return true;
}

bool uhci_init_frame_list() {
  controller.frame_list = uhci_alloc_aligned(FRAME_LIST_SIZE * sizeof(uint32_t), 4096);
  if (!controller.frame_list) {
    return false;
  }

  controller.control_queue_head = uhci_create_queue_head();
  controller.bulk_queue_head = uhci_create_queue_head();

  if (!controller.control_queue_head || !controller.bulk_queue_head) {
    return false;
  }

  controller.control_queue_head->head_pointer = (uint32_t)controller.bulk_queue_head | UHCI_TRANS_DESC_LINK_PTR_QUEUE_HEAD;
  controller.bulk_queue_head->head_pointer = UHCI_TRANS_DESC_LINK_PTR_TERMINATE;

  for (uint16_t i = 0; i < FRAME_LIST_SIZE; i++) {
    controller.frame_list[i] = (uint32_t)controller.control_queue_head | UHCI_TRANS_DESC_LINK_PTR_QUEUE_HEAD;
  }

  return true;
}

void uhci_interrupt_handler(Registers* _registers) {

}

bool uhci_init(uint16_t io_base) {
  controller.io_base = io_base;
  controller.next_address = 1;

  for (uint8_t i = 0; i < MAX_USB_DEVICES; i++) {
    controller.devices[i].connected = false;
  }

  outw(io_base + UHCI_REGISTER_USB_COMMAND, 0);
  outw(io_base + UHCI_REGISTER_USB_COMMAND, USB_COMMAND_HOST_CONTROLLER_RESET);
  pit_sleep(10);

  uint16_t timeout = 100;
  while ((inw(io_base + UHCI_REGISTER_USB_COMMAND) & USB_COMMAND_HOST_CONTROLLER_RESET) && timeout--) {
    pit_sleep(1);
  }

  if (!uhci_init_frame_list()) {
    printf("[ERROR]: UHCI Error, failed to init frame list...\n");
    return false;
  }
  IRQ_register_handler(11, uhci_interrupt_handler);

  outl(io_base + UHCI_REGISTER_FRAME_LIST_ADDRESS, (uint32_t)controller.frame_list);
  outw(io_base + UHCI_REGISTER_FRAME_NUMBER, 0);
  outw(io_base + UHCI_REGISTER_USB_INTERRUPT_ENABLE, 0x00);
  outw(io_base + UHCI_REGISTER_USB_COMMAND, USB_COMMAND_RUN_STOP | USB_COMMAND_CONFIGURE_FLAG | USB_COMMAND_MAX_PACKET);
  pit_sleep(100);

  uhci_enumerate_device(0);
  uhci_enumerate_device(1);

  return true;
}

bool uhci_probe() {
  const uint16_t common_bases[] = {0xC000, 0xC020, 0xC040, 0xC060, 0};
  for (int i = 0; common_bases[i]; i++) {
    uint8_t old_value = inb(common_bases[i] + UHCI_REGISTER_START_OF_FRAME_MOD);
    outb(common_bases[i] + UHCI_REGISTER_START_OF_FRAME_MOD, 0x40);
    uint8_t new_value = inb(common_bases[i] + UHCI_REGISTER_START_OF_FRAME_MOD);
    outb(common_bases[i] + UHCI_REGISTER_START_OF_FRAME_MOD, old_value);

    if (new_value == 0x40) {
      return uhci_init(common_bases[i]);
    }
  }

  for (uint8_t id = 0; id < pci_get_device_count(); id++) {
    PCIDevice* device = pci_get_device(id);
    for (uint8_t function = 0; function < device->functions_count; function++) {
      PCIHeader header = device->headers[function];
      if (header.class_code != 0x0C) {
        continue;
      }
      if (header.subclass_code != 0x03) {
        continue;
      }
      if (header.programming_interface == 0x80) {
        //printf("Wrong Interface\n");
        continue;
      }
      if (header.header_type != PCI_HEADER_TYPE_GENERAL) {
        continue;
      }

      PCIGeneralHeader info = header.header_extension.general_header;

      for (int i = 0; i < 6; i++) {
        uint16_t port = info.base_addresses[i] & 0xFFFF;
        if (port) {
          //printf("Try port 0x%x on bar %u...\n", port, i);
        }
        uint8_t old_value = inb(port + UHCI_REGISTER_START_OF_FRAME_MOD);
        outb(port + UHCI_REGISTER_START_OF_FRAME_MOD, 0x40);
        uint8_t new_value = inb(port + UHCI_REGISTER_START_OF_FRAME_MOD);
        outb(port + UHCI_REGISTER_START_OF_FRAME_MOD, old_value);

        if (new_value == 0x40) {
          return uhci_init(port);
        }
      }
    }
  }

  //printf("No USB device found...\n");
  return false;
}

uint8_t uhci_get_device_count() {
  uint8_t count = 0;
  for (uint8_t i = 0; i < MAX_USB_DEVICES; i++) {
    if (controller.devices[i].connected) {
      count++;
    }
  }

  return count;
}

bool uhci_get_device_info(int deivce_index, USBDevice* info) {
  if (deivce_index >= MAX_USB_DEVICES || !controller.devices[deivce_index].connected) {
    return false;
  }

  *info = controller.devices[deivce_index];
  return true;
}
