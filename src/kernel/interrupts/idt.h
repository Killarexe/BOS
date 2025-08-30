#ifndef IDT_H
#define IDT_H

#include "stdint.h"
#include "stdbool.h"

typedef enum IDTEntryFlags {
  IDT_FLAGS_GATE_TASK = 0x05,
  IDT_FLAGS_GATE_16BIT_INTERRUPT = 0x06,
  IDT_FLAGS_GATE_16BIT_TRAP = 0x07,
  IDT_FLAGS_GATE_32BIT_INTERRUPT = 0x0E,
  IDT_FLAGS_GATE_32BIT_TRAP = 0x0F,

  IDT_FLAGS_LEVEL_0 = 0x00,
  IDT_FLAGS_LEVEL_1 = 0x10,
  IDT_FLAGS_LEVEL_2 = 0x20,
  IDT_FLAGS_LEVEL_3 = 0x30,

  IDT_FLAGS_PRESENT = 0x80
} IDTEntryFlags;

typedef struct IDTEntry {
  uint16_t offset_low;
  uint16_t segment_selector;
  uint8_t reserved;
  uint8_t flags;
  uint16_t offset_high;
} __attribute__((packed)) IDTEntry;

typedef struct IDTDescriptor {
  uint16_t size;
  IDTEntry* entry;
} __attribute__((packed)) IDTDescriptor;

extern IDTEntry IDT[256];

extern const IDTDescriptor IDT_DESCRIPTOR;


void IDT_load(IDTDescriptor* descriptor);

void IDT_set_interrupt(uint8_t interrupt, void* handler, uint16_t segment_descriptor, uint8_t flags);

void IDT_enable_interrupt(uint8_t interrupt, bool enable);

void IDT_init();

#endif
