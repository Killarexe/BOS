#include "commands.h"
#include "stdint.h"
#include "stdio.h"
#include "../drivers/vga.h"
#include "panic.h"
#include "string.h"
#include "../drivers/keyboard.h"
#include "../io.h"
#include "../drivers/ata.h"
#include <stdio.h>

uint8_t shell_clear_command(uint8_t argc, char** argv) {
  clrscr();
  return 0;
}

uint8_t shell_echo_command(uint8_t argc, char** argv) {
  if (argc > 1) {
    printf("%s", argv[1]);
  }
  putc('\n');
  return 0;
}

uint8_t shell_reboot_command(uint8_t argc, char** argv) {
  uint8_t good = 0x02;
  while (good & 0x02) {
    good = inb(0x64);
  }
  outb(0x64, 0xFE);
  halt();
  return 0;
}

uint8_t shell_rm_command(uint8_t argc, char** argv) {
  uint8_t buffer[512];
  ata_read_sector(0, buffer);
  for (uint16_t i = 0; i < 512; i++) {
    printf("0x%x, ", buffer[i]);
    if (i % 13 == 12) {
      putc('\n');
    }
  }
  putc('\n');
  return 0;
}

uint8_t shell_stclr_command(uint8_t argc, char** argv) {
  uint8_t color = 0x0F;
  if (argc > 1) {
    color = argv[1][0]; // TODO: add atoi funciton
  }
  vga_set_color(color);
  return 0;
}

uint8_t shell_stkbd_command(uint8_t argc, char** argv) {
  if (argc < 2) {
    for (uint8_t i = 0; i < sizeof(LAYOUTS) / sizeof(char*); i++) {
      if (memcmp(LAYOUTS[i], keyboard_get_layout(), 256) == 0) {
        printf("Current keybord layout: %s\n", LAYOUT_NAMES[i]);
        return 0;
      } 
    }
    uint8_t previous_color = vga_get_color();
    vga_set_color(vga_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK));
    printf("Error: Could not find keybord layout.\n");
    vga_set_color(previous_color);
    return 1;
  }

  uint8_t previous_color = vga_get_color();
  for (uint8_t i = 0; i < sizeof(LAYOUT_NAMES) / sizeof(char*); i++) {
    if (strcmp(LAYOUT_NAMES[i], argv[1]) == 0) {
      keyboard_set_layout(LAYOUTS[i]);
      vga_set_color(vga_color(VGA_COLOR_LIGHT_GREEN, VGA_COLOR_BLACK));
      printf("Set keybord layout to \"%s\".\n", argv[1]);
      vga_set_color(previous_color);
      return 0;
    }
  }

  vga_set_color(vga_color(VGA_COLOR_LIGHT_RED, VGA_COLOR_BLACK));
  printf("Error: Could not find keybord layout named \"%s\".\n", argv[1]);
  vga_set_color(previous_color);
  return 1;
}

uint8_t shell_ping_command(uint8_t argc, char** argv) {
  printf("pong!\n");
  return 0;
}

uint8_t shell_help_command(uint8_t argc, char** argv) {
  for (uint8_t i = 0; i < sizeof(BUILTIN_COMMANDS_STR) / sizeof(char*); i++) {
    printf("%s, ", BUILTIN_COMMANDS_STR[i]);
  }
  putc('\n');
  return 0;
}
