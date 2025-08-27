#ifndef VGA_H
#define VGA_H

#include "stdint.h"

#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define VGA_BUFFER_SIZE VGA_WIDTH * VGA_HEIGHT
#define VGA_BUFFER ((uint16_t*)0x000B8000)

#define TAB_SIZE 2
#define DEFAULT_COLOR 0x0F

typedef enum VGAColor {
  VGA_COLOR_BLACK = 0,
	VGA_COLOR_BLUE = 1,
	VGA_COLOR_GREEN = 2,
	VGA_COLOR_CYAN = 3,
	VGA_COLOR_RED = 4,
	VGA_COLOR_MAGENTA = 5,
	VGA_COLOR_BROWN = 6,
	VGA_COLOR_LIGHT_GREY = 7,
	VGA_COLOR_DARK_GREY = 8,
	VGA_COLOR_LIGHT_BLUE = 9,
	VGA_COLOR_LIGHT_GREEN = 10,
	VGA_COLOR_LIGHT_CYAN = 11,
	VGA_COLOR_LIGHT_RED = 12,
	VGA_COLOR_LIGHT_MAGENTA = 13,
	VGA_COLOR_LIGHT_BROWN = 14,
	VGA_COLOR_WHITE = 15,
} VGAColor;

void vga_scroll(uint8_t lines);

void vga_put_chr(char chr);

void vga_set_color(uint8_t color);

uint8_t vga_get_color();

void vga_set_print_position(uint16_t position);

uint16_t vga_get_print_position();

uint8_t vga_color(VGAColor foreground, VGAColor background);

uint16_t vga_data(unsigned char chr, uint8_t color);

uint16_t vga_index(uint8_t x, uint8_t y);

void vga_set_data(uint16_t data, uint16_t index);

void cursor_enable(uint8_t start, uint8_t end);

void cursor_disable();

void cursor_set_position(uint16_t position);

uint16_t cursor_get_position();

#define VGA_DATA(chr, foreground, background) vga_data(chr, vga_color(foreground, background))

#endif
