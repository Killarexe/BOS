#ifndef SHELL_H
#define SHELL_H

#include "stdint.h"

#define SHELL_MAX_INPUT_SIZE 256
#define SHELL_MAX_HISTORY_SIZE 16

typedef struct Shell {
  char input[SHELL_MAX_INPUT_SIZE];
  uint8_t input_index;
  uint8_t input_size;
  
  char* commands[SHELL_MAX_INPUT_SIZE / 2];
  char last_exit_code;

  char* commands_history[SHELL_MAX_HISTORY_SIZE][SHELL_MAX_INPUT_SIZE];
  uint8_t current_history_index;
  uint8_t last_history_index;
} Shell;

void shell_init(Shell* shell);

void shell_update(Shell* shell);

#endif
