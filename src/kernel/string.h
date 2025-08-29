#ifndef STRING_H
#define STRING_H

#include "stdint.h"

#define nullptr (void*)0

void* memcpy(void* dst, const void* src, uint16_t num);
void* memset(void* ptr, int value, uint16_t num);
int memcmp(const void* ptr1, const void* ptr2, uint16_t num);

unsigned strlen(const char* str);
const char* strchr(const char* str, char chr);
char* strcpy(char* dst, const char* src);
int strcmp(const char* lhs, const char* rhs);

#endif
