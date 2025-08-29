#ifndef SHELL_H
#define SHELL_H

#include "stdint.h"

#define SHELL_MAX_INPUT_SIZE 256

typedef struct Shell {
  char input[SHELL_MAX_INPUT_SIZE];
  uint8_t input_index;
  char* commands[SHELL_MAX_INPUT_SIZE / 2];
  char last_exit_code;
} Shell;

void shell_init(Shell* shell);

void shell_update(Shell* shell);

#endif
