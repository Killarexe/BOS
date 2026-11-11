#include "vga.h"
#include "io.h"

uint16_t print_position = 0;
uint8_t print_color = DEFAULT_COLOR;

void vga_scroll(uint8_t lines) {
  uint16_t amount = VGA_WIDTH * lines;
  for (uint16_t i = amount; i < VGA_BUFFER_SIZE; i++) {
    VGA_BUFFER[i - amount] = VGA_BUFFER[i];
  }
  for (uint16_t i = VGA_BUFFER_SIZE - amount; i < VGA_BUFFER_SIZE; i++) {
    VGA_BUFFER[i] = 0x0F00;
  }
  print_position -= amount;
}

void vga_put_chr(char chr) {
  switch (chr) {
    case '\n':
      print_position += VGA_WIDTH - print_position % VGA_WIDTH;
      break;
    
    case '\t':
      uint16_t x_position = (print_position % VGA_WIDTH) + 1;
      uint16_t tab_spaces = TAB_SIZE - (x_position % TAB_SIZE);
      for (uint8_t i = 0; i < tab_spaces; i++) {
        vga_put_chr(' ');
      }
      break;

    case '\r':
      print_position -= print_position % VGA_WIDTH;
      break;

    default:
      vga_set_data(vga_data(chr, print_color), print_position);
      print_position++;
      break;
  }
  if (print_position >= VGA_BUFFER_SIZE) {
    vga_scroll(1);
  }
}

void vga_set_color(uint8_t color) {
  print_color = color;
}

uint8_t vga_get_color() {
  return print_color;
}

void vga_set_print_position(uint16_t position) {
  print_position = position;
}

uint16_t vga_get_print_position() {
  return print_position;
}

uint8_t vga_color(VGAColor foreground, VGAColor background) {
  return (uint8_t)foreground | (uint8_t)background << 4;
}

uint16_t vga_data(unsigned char chr, uint8_t color) {
  return (uint16_t)chr | ((uint16_t)color) << 8;
}

uint16_t vga_index(uint8_t x, uint8_t y) {
  return y * VGA_WIDTH + x;
}

void vga_set_data(uint16_t data, uint16_t index) {
  VGA_BUFFER[index] = data;
}

void cursor_enable(uint8_t start, uint8_t end) {
  outb(0x03D4, 0x0A);
  outb(0x03D5, (inb(0x03D5) & 0xC0) | start);

  outb(0x03D4, 0x0B);
  outb(0x03D5, (inb(0x03D5) & 0xE0) | end);
}

void cursor_disable() {
  outb(0x03D4, 0x0A);
  outb(0x03D5, 0x20);
}

void cursor_set_position(uint16_t position) {
  outb(0x03D4, 0x0F);
  outb(0x03D5, (uint8_t)(position & 0xFF));

  outb(0x03D4, 0x0E);
  outb(0x03D5, (uint8_t)((position >> 8) & 0xFF));
}

uint16_t cursor_get_position() {
  uint16_t position = 0;
  outb(0x03D4, 0x0F);
  position |= inb(0x03D5);
  outb(0x03D4, 0x0E);
  position |= ((uint16_t)inb(0x03D5)) << 8;
  return position;
}
