#include "irq.h"
#include "isr.h"
#include "../drivers/pic.h"
#include "../drivers/vga.h"
#include "../drivers/pit.h"
#include "stdio.h"
#include "../string.h"

IRQHandler IRQHandlers[16];

void IRQ_handler(Registers* registers) {
  uint8_t irq = registers->interrupt - PIC_MASTER_REMAP_OFFSET;

  uint16_t isr = PIC_read_in_service_register();
  uint16_t irr = PIC_read_IRQ_request_register();

  if (IRQHandlers[irq] == nullptr) {
    uint8_t previous_color = vga_get_color();
    vga_set_color(vga_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK));
    printf("Kernel error: Unhandled IRQ %u! ISR: 0x%x, IRR=0x%x\n", irq, isr, irr);
    vga_set_color(previous_color);
    cursor_set_position(vga_get_print_position());
  } else {
    IRQHandlers[irq](registers);
  }

  PIC_send_EOI(irq);
}

void empty_interrupt_handler(Registers* _registers) {
  return;
}

void timer_interrupt_handler(Registers* _registers) {
  pit_tick();
}

void IRQ_init() {
  PIC_setup(PIC_MASTER_REMAP_OFFSET, PIC_SLAVE_REMAP_OFFSET);
  
  for (uint8_t i = 0; i < 16; i++) {
    ISR_register_handler(PIC_MASTER_REMAP_OFFSET + i, IRQ_handler);
  }

  IRQ_register_handler(0, timer_interrupt_handler);
  IRQ_register_handler(7, empty_interrupt_handler);

  pit_init();

  enable_interrupts(true);
}

void IRQ_register_handler(uint8_t irq, IRQHandler handler) {
  IRQHandlers[irq] = handler;
}
