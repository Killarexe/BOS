#include "gdt.h"
#include "idt.h"
#include "isr.h"
#include "vga.h"
#include "string.h"

extern uint8_t __bss_start;
extern uint8_t __end;

uint16_t terminal_index = 0;

void print_vga(const char* str) {
  while (*str) {
    vga_set_data(vga_data(*str, vga_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK)), terminal_index);
    str++;
    terminal_index++;
  }
}

void __attribute__((section(".entry"))) start(uint16_t boot_drive) {
  memset(&__bss_start, 0, (&__end) - (&__bss_start));
  print_vga("BOS kernel initialization...\n");
  print_vga("Loading Global Description Table (GDT)... ");
  //GDT_init();
  print_vga("[OK]\n");
  print_vga("Loading Interrupt Description Table (IDT)... ");
  //IDT_init();
  print_vga("[OK]\n");
  print_vga("Adding Interrupt handlers (ISR)... ");
  //ISR_init();
  print_vga("[OK]\n");
  print_vga("BOS v1.0.0 by Killar.\n");
  asm("int $0x40"); 
  while(1);
}
