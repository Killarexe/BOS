#ifndef SHELL_H
#define SHELL_H

#include "stdint.h"

#define SHELL_MAX_INPUT_SIZE 256

typedef struct Shell {
  char input[SHELL_MAX_INPUT_SIZE];
  uint8_t input_index;
} Shell;

void shell_init(Shell* shell);

void shell_update(Shell* shell);

#endif
