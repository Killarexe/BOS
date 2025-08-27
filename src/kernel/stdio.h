#ifndef STDIO_H
#define STDIO_H

#include "stdint.h"

void clrscr();
void putc(char c);
void puts(const char* str);
void printf(const char* fmt, ...);

#endif
