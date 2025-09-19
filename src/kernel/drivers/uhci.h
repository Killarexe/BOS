#ifndef UHCI_H
#define UHCI_H

#include "stdint.h"
#include "stdbool.h"

#define MAX_USB_DEVICES 16
#define FRAME_LIST_SIZE 1024

#define PCI_CLASS_SERIAL_USB 0x0C03
#define PCI_SUBCLASS_UHCI 0x00

typedef enum UHCIRegister {
  UHCI_REGISTER_USB_COMMAND = 0x00,
  UHCI_REGISTER_USB_STATUS = 0x02,
  UHCI_REGISTER_USB_INTERRUPT_ENABLE = 0x04,
  UHCI_REGISTER_FRAME_NUMBER = 0x06,
  UHCI_REGISTER_FRAME_LIST_ADDRESS = 0x08,
  UHCI_REGISTER_START_OF_FRAME_MOD = 0x0C,
  UHCI_REGISTER_PORT_STATUS_CONTROL_1 = 0x10,
  UHCI_REGISTER_PORT_STATUS_CONTROL_2 = 0x12,
} UHCIRegister;

typedef enum USBCommand {
  USB_COMMAND_RUN_STOP = 0x01,
  USB_COMMAND_HOST_CONTROLLER_RESET = 0x02,
  USB_COMMAND_GLOBAL_RESET = 0x04,
  USB_COMMAND_ENTER_GLOBAL_SUSPENDED_MODE = 0x08,
  USB_COMMAND_FORCE_GLOBAL_RESUME = 0x10,
  USB_COMMAND_SOFTWARE_DEBUG = 0x20,
  USB_COMMAND_CONFIGURE_FLAG = 0x40,
  USB_COMMAND_MAX_PACKET = 0x80,
} USBCommand;

typedef enum USBStatus {
  USB_STATUS_USB_INTERRUPT = 0x01,
  USB_STATUS_ERROR = 0x02,
  USB_STATUS_RESUME_DETECT = 0x04,
  USB_STATUS_HOST_SYSTEM_ERROR = 0x08,
  USB_STATUS_HOST_CONTOLLER_PROCESS_ERROR = 0x10,
  USB_STATUS_HOST_CONTOLLER_HALTED = 0x20,
} USBStatus;

typedef enum UHCIStatCtrlReg {
  UHCI_STAT_CTRL_REG_CURRENT_CONNECT_STATUS = 0x01,
  UHCI_STAT_CTRL_REG_CONNECT_STATUS_CHANGE = 0x02,
  UHCI_STAT_CTRL_REG_PORT_ENABLED = 0x04,
  UHCI_STAT_CTRL_REG_PORT_ENABLE_DISABLE_CHANGE = 0x08,
  UHCI_STAT_CTRL_REG_LINE_STATUS = 0x30,
  UHCI_STAT_CTRL_REG_RESUME_DETECT = 0x40,
  UHCI_STAT_CTRL_REG_LOW_SPEED_DEVICE_ATTACHED = 0x100,
  UHCI_STAT_CTRL_REG_PORT_RESET = 0x200,
  UHCI_STAT_CTRL_REG_SUSPEND = 0x1000,
} UHCIStatCtrlReg;

typedef enum UHCITransDescLinkPtr {
  UHCI_TRANS_DESC_LINK_PTR_TERINATE = 0x01,
  UHCI_TRANS_DESC_LINK_PTR_QUEUE_HEAD = 0x02,
  UHCI_TRANS_DESC_LINK_PTR_DEPTH = 0x04,
} UHCITransDescLinkPointer;

typedef enum UHCITransDescCtrlStat {
  UHCI_TRANS_DESC_CTRL_STAT_BITSTUFF_ERROR = 0x20000,
  UHCI_TRANS_DESC_CTRL_STAT_TIMEOUT_ERROR = 0x40000,
  UHCI_TRANS_DESC_CTRL_STAT_NAK_RECEIVED = 0x80000,
  UHCI_TRANS_DESC_CTRL_STAT_BABBLE = 0x100000,
  UHCI_TRANS_DESC_CTRL_STAT_DATA_BUFFER_ERROR = 0x200000,
  UHCI_TRANS_DESC_CTRL_STAT_STALLED = 0x400000,
  UHCI_TRANS_DESC_CTRL_STAT_ACTIVE = 0x800000,
  UHCI_TRANS_DESC_CTRL_STAT_INTERRUPT_ON_COMPLETE = 0x1000000,
  UHCI_TRANS_DESC_CTRL_STAT_ISOCHRONOUS_SELECT = 0x2000000,
  UHCI_TRANS_DESC_CTRL_STAT_LOW_SPEED_DEVICE = 0x4000000,
  UHCI_TRANS_DESC_CTRL_STAT_ERROR_COUTNER = 0x18000000,
  UHCI_TRANS_DESC_CTRL_STAT_SHORT_PACKET_DETECT = 0x20000000,
} UHCITransDescCtrlStat;

typedef enum USBTokenType {
  USB_TOKEN_TYPE_IN = 0x69,
  USB_TOKEN_TYPE_OUT = 0xE1,
  USB_TOKEN_TYPE_SETUP = 0x2D,
} USBTokenType;

typedef enum USBRequestType {
  USB_REQUEST_TYPE_GET_STATUS = 0x00,
  USB_REQUEST_TYPE_CLEAR_FEATURE = 0x01,
  USB_REQUEST_TYPE_SET_FEATURE = 0x03,
  USB_REQUEST_TYPE_SET_ADDRESS = 0x05,
  USB_REQUEST_TYPE_GET_DESCRIPTOR = 0x06,
  USB_REQUEST_TYPE_SET_DESCRIPTOR = 0x07,
  USB_REQUEST_TYPE_GET_CONFIG = 0x08,
  USB_REQUEST_TYPE_SET_CONFIG = 0x09,
} USBRequestType;

typedef enum USBDesciptorType {
  USB_DESCRIPTOR_TYPE_DEVICE = 0x01,
  USB_DESCRIPTOR_TYPE_CONFIG = 0x02,
  USB_DESCRIPTOR_TYPE_STRING = 0x03,
  USB_DESCRIPTOR_TYPE_INTERFACE = 0x04,
  USB_DESCRIPTOR_TYPE_ENDPOINT = 0x05,
} USBDesciptorType;

typedef struct UHCITransferDescriptor {
  uint32_t link_pointer;
  uint32_t control_status;
  uint32_t usb_token;
  uint32_t data_buffer;

  struct UHCITransferDescriptor* next;
  void* data;
  uint32_t length;
  bool completed;
} __attribute__((packed)) UHCITransferDescriptor;

typedef struct UHCIQueueHead {
  uint32_t head_pointer;
  uint32_t element_pointer;

  struct UHCIQueueHead* next;
  UHCITransferDescriptor* first_transfer_descriptor;
} __attribute__((packed)) UHCIQueueHead;

typedef struct USBSetup {
  uint8_t request_type;
  uint8_t request;
  uint16_t value;
  uint16_t index;
  uint16_t length;
} __attribute__((packed)) USBSetup;

typedef struct USBDeviceDescriptor {
  uint8_t length;
  uint8_t type;
  uint16_t usb_version;
  uint8_t device_class;
  uint8_t device_subclass;
  uint8_t device_protocol;
  uint8_t max_packet_size;
  uint16_t vendor_id;
  uint16_t product_id;
  uint16_t device_version;
  uint8_t manufacturer_index;
  uint8_t product_index;
  uint8_t serial_index;
  uint8_t num_configs;
} __attribute__((packed)) USBDeviceDescriptor;

typedef struct USBConfigDescriptor {
  uint8_t length;
  uint8_t type;
  uint16_t total_length;
  uint8_t num_interfaces;
  uint8_t config_value;
  uint8_t config_index;
  uint8_t attributes;
  uint8_t max_power;
} __attribute__((packed)) USBConfigDescriptor;

typedef struct USBInterfaceDescriptor {
  uint8_t length;
  uint8_t type;
  uint8_t interface_num;
  uint8_t alternate_setting;
  uint8_t num_endpoints;
  uint8_t interface_class;
  uint8_t interface_subclass;
  uint8_t interface_protocol;
  uint8_t interface_index;
} __attribute__((packed)) USBInterfaceDescriptor;

typedef struct USBEndpointDescriptor {
  uint8_t length;
  uint8_t type;
  uint8_t endpoint_address;
  uint8_t attributes;
  uint8_t max_packet_size;
  uint8_t interval;
} __attribute__((packed)) USBEndpointDescriptor;

typedef struct USBDevice {
  uint8_t address;
  uint8_t port;

  bool connected;
  bool low_speed;

  USBDeviceDescriptor descriptor;
} USBDevice;

typedef struct UHCIController {
  uint16_t io_base;
  uint32_t* frame_list;
  UHCIQueueHead* control_queue_head;
  UHCIQueueHead* bulk_queue_head;
  USBDevice devices[MAX_USB_DEVICES];
  uint8_t next_address;
} UHCIController;

void* uchi_alloc_aligned(uint32_t size, uint32_t align);
UHCITransferDescriptor* uchi_create_transfer_desciptor(uint32_t token, void* buffer, uint32_t length);
UHCIQueueHead* uchi_create_queue_head(void);
bool uchi_wait_transfer_descriptor(UHCITransferDescriptor* transfer_descriptor, uint32_t timeout_ms);
bool uchi_control_transfer(uint8_t device_address, USBSetup* setup, void* data, uint32_t length);
bool uchi_get_device_descriptor(uint8_t device_address, USBDeviceDescriptor* descriptor);
bool uchi_set_address(uint8_t old_address, uint8_t new_address);
bool uchi_reset_port(uint8_t port);
bool uchi_enumerate_device(uint8_t port);
bool uchi_init_frame_list();
bool uchi_init(uint16_t io_base);
bool uchi_probe();
uint8_t uhci_get_device_count();

#endif
