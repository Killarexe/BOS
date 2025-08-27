#ifndef GDT_H
#define GDT_H

#include "stdint.h"

#define GDT_CODE_SEGMENT 0x08
#define GDT_DATA_SEGMENT 0x10

typedef enum GDTAccess {
  GDT_ACCESS_CODE_READABLE = 0x02,
  GDT_ACCESS_DATA_WRITEABLE = 0x02,

  GDT_ACCESS_CODE_CONFORMING = 0x04,
  GDT_ACCESS_DATA_DIRECTION_NORMAL = 0x00,
  GDT_ACCESS_DATA_DIRECTION_DOWN = 0x04,

  GDT_ACCESS_CODE_SEGMENT = 0x18,
  GDT_ACCESS_DATA_SEGMENT = 0x10,
  GDT_ACCESS_TASK_SEGMENT = 0x00,

  GDT_ACCESS_LEVEL_0 = 0x00,
  GDT_ACCESS_LEVEL_1 = 0x20,
  GDT_ACCESS_LEVEL_2 = 0x40,
  GDT_ACCESS_LEVEL_3 = 0x60,

  GDT_ACCESS_PRESENT = 0x80
} GDTAccess;

typedef enum GDTFlags {
  GDT_FLAGS_64BIT = 0x20,
  GDT_FLAGS_32BIT = 0x40,
  GDT_FLAGS_16BIT = 0x00,
  GDT_FLAGS_SIZE_BYTE = 0x00,
  GDT_FLAGS_SIZE_4KIB = 0x80
} GDTFlags;

typedef struct GDTEntry {
  uint16_t limit_low;
  uint16_t base_low;
  uint8_t base_middle;
  uint8_t access;
  uint8_t limit_high_flags;
  uint8_t base_high;
} __attribute__((packed)) GDTEntry;

typedef struct GDTDescriptor {
  uint16_t size;
  GDTEntry* address;
} __attribute__((packed)) GDTDescriptor;

#define GDT_ENTRY(base, limit, access, flags) { \
  limit & 0xFFFF, \
  base & 0xFFFF, \
  (base >> 16) & 0xFF, \
  access, \
  (flags & 0xF0) | ((limit >> 16) & 0x0F), \
  (base >> 24) & 0xFF \
}

extern GDTEntry GDT[];

extern const GDTDescriptor GDT_DESCRIPTOR;

void __attribute__((cdecl)) GDT_load(GDTDescriptor* descriptor, uint16_t code_segment, uint16_t data_segment);

void GDT_init();

#endif
