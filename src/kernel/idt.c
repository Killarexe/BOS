#include "idt.h"

IDTEntry IDT[256] = {};

const IDTDescriptor IDT_DESCRIPTOR = {sizeof(IDT) - 1, IDT};


void IDT_load(IDTDescriptor* descriptor) {
  asm volatile (
    "lidt (%0)"
    :
    : "r" (descriptor)
    : "memory", "eax"
  );
}

void IDT_set_interrupt(uint8_t interrupt, void* handler, uint16_t segment_descriptor, uint8_t flags) {
  IDT[interrupt].offset_low = ((uint32_t)handler) & 0xFFFF;
  IDT[interrupt].offset_high = (((uint32_t)handler) >> 16) & 0xFFFF;
  IDT[interrupt].reserved = 0x00;
  IDT[interrupt].segment_selector = segment_descriptor;
  IDT[interrupt].flags = flags;
}

void IDT_enable_interrupt(uint8_t interrupt, bool enable) {
  if (enable) {
    IDT[interrupt].flags |= IDT_FLAGS_PRESENT;
  } else {
    IDT[interrupt].flags &= ~IDT_FLAGS_PRESENT;
  }
}

void IDT_init() {
  IDT_load((IDTDescriptor*) &IDT_DESCRIPTOR);
}
