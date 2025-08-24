#include "vga.h"

uint16_t print_position = 0;

void vga_scroll(uint8_t lines) {
  uint16_t amount = VGA_WIDTH * lines;
  for (uint16_t i = amount; i < VGA_BUFFER_SIZE; i++) {
    VGA_BUFFER[i - amount] = VGA_BUFFER[i];
  }
  for (uint16_t i = VGA_BUFFER_SIZE - amount; i < VGA_BUFFER_SIZE; i++) {
    VGA_BUFFER[i] = 0x0000;
  }
  print_position -= amount;
}

void vga_put_chr(char chr, uint8_t color) {
  switch (chr) {
    case '\n':
      print_position += VGA_WIDTH - print_position % VGA_WIDTH;
      break;
    
    case '\t':
      for (uint8_t i = 0; i < TAB_SIZE; i++) {
        vga_put_chr(' ', color);
      }
      break;

    case '\r':
      print_position -= print_position % VGA_WIDTH;
      break;

    default:
      vga_set_data(vga_data(chr, color), print_position);
      print_position++;
      break;
  }
  if (print_position >= VGA_BUFFER_SIZE) {
    vga_scroll(1);
  }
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
  return (uint16_t)chr | (uint16_t) color << 8;
}

uint16_t vga_index(uint8_t x, uint8_t y) {
  return y * VGA_WIDTH + x;
}

void vga_set_data(uint16_t data, uint16_t index) {
  VGA_BUFFER[index] = data;
}
