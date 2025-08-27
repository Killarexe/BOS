#include "gdt.h"
#include "idt.h"
#include "irq.h"
#include "isr.h"
#include "string.h"
#include "stdio.h"
#include "vga.h"

extern uint8_t __bss_start;
extern uint8_t __end;

void __attribute__((section(".entry"))) start(uint16_t boot_drive) {
  memset(&__bss_start, 0, (&__end) - (&__bss_start));

  clrscr();
  cursor_disable();
  printf("BOS kernel initialization...\n");
  
  printf("Loading Global Description Table (GDT)... ");
  GDT_init();
  printf("\x1b\x02[OK]\n\x1b");
  
  printf("Loading Interrupt Description Table (IDT)... ");
  IDT_init();
  printf("\x1b\x02[OK]\n\x1b");
  
  printf("Adding Interrupt handlers (ISR)... ");
  ISR_init();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Setup Interrupts (IRQ)... ");
  IRQ_init();
  printf("\x1b\x02[OK]\n\x1b");
  
  clrscr();

  printf(" \x1b\xF0           \x1b\x0F     \x1b\xF0       \x1b\x0F     \x1b\xF0         \n\x1b");
  printf("\x1b\x80  \x1b\xF0   \x1b\x80     \x1b\xF0   \x1b\x0F  \x1b\xF0   \x1b\x80     \x1b\xF0   \x1b\x0F  \x1b\xF0   \x1b\x80     \x1b\xF0   \n\x1b");
  printf(" \x1b\x80 \x1b\xF0   \x1b\x0F    \x1b\x80 \x1b\xF0   \x1b\x0F \x1b\xF0   \x1b\x0F     \x1b\x80  \x1b\xF0   \x1b\x80 \x1b\xF0   \x1b\x0F    \x1b\x80   \n\x1b");
  printf(" \x1b\x80 \x1b\xF0          \x1b\x0F \x1b\x80 \x1b\xF0   \x1b\x0F      \x1b\x80 \x1b\xF0   \x1b\x80  \x1b\xF0         \n\x1b");
  printf(" \x1b\x80 \x1b\xF0   \x1b\x80     \x1b\xF0   \x1b\x80 \x1b\xF0   \x1b\x0F      \x1b\x80 \x1b\xF0   \x1b\x0F \x1b\x80        \x1b\xF0   \n\x1b");
  printf(" \x1b\x80 \x1b\xF0   \x1b\x0F    \x1b\x80 \x1b\xF0   \x1b\x80  \x1b\xF0   \x1b\x0F     \x1b\xF0   \x1b\x0F  \x1b\xF0   \x1b\x0F    \x1b\x80 \x1b\xF0   \n\x1b");
  printf(" \x1b\xF0           \x1b\x0F  \x1b\x80   \x1b\xF0       \x1b\x80 \x1b\x0F  \x1b\x80  \x1b\xF0         \n\x1b");
  printf("\x1b\x80           \x1b\x0F     \x1b\x80       \x1b\x0F     \x1b\x80         \n\x1b");
  printf("        B\x1b\x07\x61sic \x1b\x0FO\x1b\x07perating \x1b\x0FS\x1b\x07ystem\n\x1b\x0F       Version 1.0.0 by Killar.\n\n");

  cursor_enable(14, 15);
  cursor_set_position(vga_get_print_position());
  
  while(1);
}
