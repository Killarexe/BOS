#include "shell.h"

#include "../drivers/keyboard.h"
#include "../stdio.h"
#include "../string.h"
#include "../drivers/vga.h"
#include "../drivers/pit.h"
#include "ctype.h"
#include "commands.h"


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

  pit_play_square(440);
  pit_sleep(100);
  pit_stop_square();
  pit_sleep(1000);

  cursor_enable(14, 15);
  cursor_set_position(vga_get_print_position());
}

void shell_process_backspace(Shell* shell) {
  if (shell->input_index != 0) {
    memcpy(shell->input + shell->input_index, shell->input + shell->input_index + 1, shell->input_size - shell->input_index);
    shell->input[shell->input_size] = '\0';
    shell->input_size--;

    uint16_t new_cursor_pos = cursor_get_position() - 1;
    cursor_set_position(new_cursor_pos);
    vga_set_print_position(new_cursor_pos);

    putc(' ');

    cursor_set_position(new_cursor_pos);
    vga_set_print_position(new_cursor_pos);
  }
}

void shell_process_extended_key(Shell* shell, KeyEvent key) {
  switch (key.code) {
    case KEY_EVENT_EXTENDED_CODE_LEFT:
      if (shell->input_index != 0) {
        shell->input_index--;
        uint16_t cursor_position = cursor_get_position();
        uint16_t cursor_line = (cursor_position - (cursor_position % VGA_WIDTH)) / VGA_WIDTH;
        uint16_t new_cursor_position = vga_index(shell->input_index + 2, cursor_line);
        cursor_set_position(new_cursor_position);
        vga_set_print_position(new_cursor_position);
      }
      break;
    case KEY_EVENT_EXTENDED_CODE_RIGHT:
      if (shell->input_index <= shell->input_size) {
        shell->input_index++;
        uint16_t cursor_position = cursor_get_position();
        uint16_t cursor_line = (cursor_position - (cursor_position % VGA_WIDTH)) / VGA_WIDTH;
        uint16_t new_cursor_position = vga_index(shell->input_index + 2, cursor_line);
        cursor_set_position(new_cursor_position);
        vga_set_print_position(new_cursor_position);
      }
      break;
  } 
}

void shell_read_line(Shell* shell) {
  memset(shell->input, 0, SHELL_MAX_INPUT_SIZE);
  while (1) {
    KeyEvent key = keyboard_get_input();
    if (key.is_release) {
      continue;
    }
    if (key.chr && !key.is_extended) {
      if (key.chr == '\b') {
        shell_process_backspace(shell);
        continue;
      }

      if (key.chr != '\n' && key.chr && shell->input_size == 0xFF) {
        continue;
      }

      putc(key.chr);
      shell->input[shell->input_index] = key.chr;
      shell->input_index++;
      if (shell->input_index > shell->input_size) {
        shell->input_size++;
      }

      uint16_t cursor_position = cursor_get_position();
      uint16_t cursor_line = (cursor_position - (cursor_position % VGA_WIDTH)) / VGA_WIDTH;
      uint16_t new_cursor_position = vga_index(shell->input_index + 2, cursor_line);
      cursor_set_position(new_cursor_position);

      if (key.chr == '\n') {
        shell->input[shell->input_size - 1] = '\0';
        shell->input_index = 0;
        shell->input_size = 0;
        break;
      }
    } else if (key.is_extended) {
      shell_process_extended_key(shell, key);
    }
  }

  memcpy(shell->commands_history[shell->last_history_index], shell->input, SHELL_MAX_INPUT_SIZE);
  shell->last_history_index = (shell->last_history_index + 1) % SHELL_MAX_HISTORY_SIZE;
}

uint8_t shell_parse_line(Shell* shell) {
  char* line = shell->input;
  uint8_t index = 0;

  while (*line) {
    while (isspace(*line)) {
      *line = '\0';
      line++;
    }
    if (*line == '"') {
      line++;
      while (*line != '"') {
        if (!*line) {
          return index;
        }
        shell->commands[index] = line;
        index++;
        line++;
      }
      *line = '\0';
      line++;
    }
    shell->commands[index] = line;
    index++;
    while (!isspace(*line) && *line) {
      line++;
    }
  }
  return index;
}

void shell_execute_line(Shell* shell, uint8_t commands_size) {
  char** args = shell->commands;
  bool command_found = false;

  for (uint16_t i = 0; i < sizeof(BUILTIN_COMMANDS_STR) / sizeof(char*); i++) {
    if (strcmp(args[0], BUILTIN_COMMANDS_STR[i]) == 0) {
      shell->last_exit_code = (*BUILTIN_COMMANDS_FUNC[i])(commands_size, args);
      command_found = true;
      break;
    }
  }

  if (!command_found) {
    printf("Command not found: \"%s\"\n", args[0]);
  }

  memset(shell->commands, 0, commands_size); // Safety measure
}

void shell_update(Shell* shell) {
  printf("> ");
  cursor_set_position(vga_get_print_position());
  shell_read_line(shell);
  uint8_t commands_size = shell_parse_line(shell);
  if (commands_size != 0) {
    shell_execute_line(shell, commands_size);
  }
}
