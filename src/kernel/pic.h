#ifndef PIC_H
#define PIC_H

#include "stdint.h"

#define PIC_MASTER_COMMAND_PORT 0x20
#define PIC_MASTER_DATA_PORT 0x21

#define PIC_SLAVE_COMMAND_PORT 0xA0
#define PIC_SLAVE_DATA_PORT 0xA1

#define PIC_MASTER_REMAP_OFFSET 0x20
#define PIC_SLAVE_REMAP_OFFSET PIC_MASTER_REMAP_OFFSET + 8

typedef enum PICFlags {
  PIC_FLAGS_EXTEND = 0x01,
  PIC_FLAGS_SINGLE = 0x02,
  PIC_FLAGS_5BIT_INTERRUPT = 0x04,
  PIC_FLAGS_LEVEL_TRIGGER = 0x08,
  PIC_FLAGS_INITIALIZE = 0x10,

  PIC_EXTENDED_FLAGS_8086 = 0x01,
  PIC_EXTENDED_FLAGS_AUTO_EOI = 0x02,
  PIC_EXTENDED_FLAGS_BUFFERED_MASTER = 0x04,
  PIC_EXTENDED_FLAGS_BUFFERED_SLAVE = 0x00,
  PIC_EXTENDED_FLAGS_BUFFERED = 0x08,
  PIC_EXTENDED_FLAGS_FULLY_NESTED = 0x10
} PICFlags;

typedef enum PICCommands {
  PIC_COMMANDS_READ_IRR = 0x0A,
  PIC_COMMANDS_READ_ISR = 0x0B,
  PIC_COMMANDS_END_OF_INTERRUPT = 0x20,
  PIC_COMMANDS_MASK_ALL = 0xFF
} PICCommands;

void PIC_setup(uint8_t offset_pic1, uint8_t offset_pic2);

void PIC_send_EOI(uint8_t irq);

void PIC_disable(); // If using the APIC

void PIC_set_mask(uint8_t irq);

void PIC_clear_mask(uint8_t irq);

uint16_t PIC_read_IRQ_request_register();

uint16_t PIC_read_in_service_register();

#endif
