#include "shell.h"

#include "keyboard.h"
#include "stdio.h"
#include "string.h"
#include "vga.h"

void shell_init(Shell* shell) {
  memset(shell, 0, sizeof(Shell));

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
  
  printf("BOSS (B\x1b\x07\x61sic \x1b\x0FO\x1b\x07perating \x1b\x0FS\x1b\x07ystem \x1b\x0FS\x1b\x07hell\x1b\x0F) version 1.0.0 by Killar.\n");

  cursor_enable(14, 15);
  cursor_set_position(vga_get_print_position());
}

void shell_read_line(Shell* shell) {
  memset(shell->input, 0, SHELL_MAX_INPUT_SIZE);
  while (1) {
    KeyEvent key = keyboard_get_input();
    if (!key.is_release && key.chr) {
      if (key.chr == '\b') {
        if (shell->input_index != 0) {
          shell->input[shell->input_index] = '\0';
          shell->input_index--;

          uint16_t new_cursor_pos = cursor_get_position() - 1;
          cursor_set_position(new_cursor_pos);
          vga_set_print_position(new_cursor_pos);

          putc(' ');

          cursor_set_position(new_cursor_pos);
          vga_set_print_position(new_cursor_pos);
        }
        continue;
      }

      putc(key.chr);
      shell->input[shell->input_index] = key.chr;
      shell->input_index++;
      cursor_set_position(vga_get_print_position());
      if (key.chr == '\n') {
        shell->input[shell->input_index - 1] = '\0';
        shell->input_index = 0;
        break;
      }
    }
  }
}

void shell_update(Shell* shell) {
  printf("> ");
  cursor_set_position(vga_get_print_position());
  shell_read_line(shell);
}
