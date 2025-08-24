#include "gdt.h"
#include "idt.h"
#include "isr.h"
#include "vga.h"

uint16_t terminal_index = 0;

void print_vga(const char* str) {
  while (*str) {
    vga_set_data(vga_data(*str, vga_color(VGA_COLOR_WHITE, VGA_COLOR_BLACK)), terminal_index);
    str++;
    terminal_index++;
  }
}

void kernel_main(void) {
  GDT_init();
  IDT_init();
  ISR_init();
  print_vga("Hello, world!");
  asm("int $0x40"); 
  while(1) {}
}
