#ifndef IRQ_H
#define IRQ_H

#include "isr.h"

typedef void (*IRQHandler)(Registers* registers);

void IRQ_init();

void IRQ_register_handler(uint8_t irq, IRQHandler handler);

extern IRQHandler IRQHandlers[16];

#endif
