#include "stdio.h"

#include "stdint.h"
#include "stdbool.h"

#include "drivers/vga.h"

void clrscr() {
  for (uint16_t i = 0; i < VGA_BUFFER_SIZE; i++) {
    VGA_BUFFER[i] = 0x00 | (uint16_t)(vga_get_color()) << 8;
  }
  vga_set_print_position(0);
}

void putc(char c) {
  vga_put_chr(c);
}

void puts(const char* str) {
  while (*str) {
    putc(*str);
    str++;
  }
}

#define PRINTF_STATE_NORMAL         0
#define PRINTF_STATE_LENGTH         1
#define PRINTF_STATE_LENGTH_SHORT   2
#define PRINTF_STATE_LENGTH_LONG    3
#define PRINTF_STATE_SPEC           4

#define PRINTF_LENGTH_DEFAULT       0
#define PRINTF_LENGTH_SHORT_SHORT   1
#define PRINTF_LENGTH_SHORT         2
#define PRINTF_LENGTH_LONG          3
#define PRINTF_LENGTH_LONG_LONG     4

const char number_chars[] = "0123456789abcdef";

int* printf_number(int* argp, int length, bool sign, int radix) {
  char buffer[32];
  unsigned long long number;
  int number_sign = 1;
  int pos = 0;

  switch (length) {
    case PRINTF_LENGTH_SHORT_SHORT:
    case PRINTF_LENGTH_SHORT:
    case PRINTF_LENGTH_DEFAULT:
      if (sign) {
        int n = *argp;
        if (n < 0) {
          n = -n;
          number_sign = -1;
        }
        number = (unsigned long long)n;
      } else {
        number = *(unsigned int*)argp;
      }
      argp++;
      break;
    case PRINTF_LENGTH_LONG:
      if (sign) {
        long int n = *(long int*)argp;
        if (n < 0) {
          n = -n;
          number_sign = -1;
        }
        number = (unsigned long long)n;
      } else {
        number = *(unsigned long int*)argp;
      }
      argp += 2;
      break;
    case PRINTF_LENGTH_LONG_LONG:
      if (sign) {
        long long int n = *(long long int*)argp;
        if (n < 0) {
          n = -n;
          number_sign = -1;
        }
        number = (unsigned long long)n;
      } else {
        number = *(unsigned long long int*)argp;
      }
      argp += 4;
      break;
  }

  // convert number to ASCII
  do {
    unsigned long long rem = number % radix;
    number /= radix;
    buffer[pos++] = number_chars[rem];
  } while (number > 0);

  // add sign
  if (sign && number_sign < 0) {
    buffer[pos++] = '-';
  }

  // print number in reverse order
  while (--pos >= 0) {
    putc(buffer[pos]);
  }
  return argp;
}

void printf(const char* fmt, ...) {
  int* argp = ((int*)&fmt) + 1;
  int state = PRINTF_STATE_NORMAL;
  int length = PRINTF_LENGTH_DEFAULT;

  while (*fmt) {
    switch (state) {
      case PRINTF_STATE_NORMAL:
        if (*fmt == '%') {
          state = PRINTF_STATE_LENGTH;
        } else if (*fmt == 0x1B) {
          if (*(fmt + 1)) {
            fmt++;
            vga_set_color(*fmt);
          } else {
            vga_set_color(DEFAULT_COLOR);
          }
        } else {
          putc(*fmt);
        }
        break;
      case PRINTF_STATE_LENGTH:
        switch (*fmt) {
          case 'h':
            length = PRINTF_LENGTH_SHORT;
            state = PRINTF_STATE_LENGTH_SHORT;
            break;
          case 'l':
            length = PRINTF_LENGTH_LONG;
            state = PRINTF_STATE_LENGTH_LONG;
            break;
          default:
            fmt--;
            state = PRINTF_STATE_SPEC;
        }
        break;
      case PRINTF_STATE_LENGTH_SHORT:
        if (*fmt == 'h') {
          length = PRINTF_LENGTH_SHORT_SHORT;
          state = PRINTF_STATE_SPEC;
        } else {
          fmt--;
          state = PRINTF_STATE_SPEC;
        };
        break;
      case PRINTF_STATE_LENGTH_LONG:
        if (*fmt == 'l') {
          length = PRINTF_LENGTH_LONG_LONG;
          state = PRINTF_STATE_SPEC;
        } else {
          fmt--;
          state = PRINTF_STATE_SPEC;
        }
        break;
      case PRINTF_STATE_SPEC:
        switch (*fmt) {
          case 'c':
            putc((char)*argp);
            argp++;
            break;
          case 's':
            puts(*(const char**)argp);
            if (length == PRINTF_LENGTH_LONG || length == PRINTF_LENGTH_LONG_LONG) {
              argp += 2;
            } else {
              argp++;
            }
            break;
          case '%':
            putc('%');
            break;
          case 'd':
          case 'i':
            argp = printf_number(argp, length, true, 10);
            break;
          case 'u':
            argp = printf_number(argp, length, false, 10);
            break;
          case 'X':
          case 'x':
          case 'p':
            argp = printf_number(argp, length, false, 16);
            break;
          case 'o':
            argp = printf_number(argp, length, false, 8);
            break;
          default:    break;
        }
        state = PRINTF_STATE_NORMAL;
        length = PRINTF_LENGTH_DEFAULT;
        break;
    }

    fmt++;
  }
}
