#include "string.h"
#include "stdint.h"

void* memcpy(void* dst, const void* src, uint16_t num) {
  uint8_t* result = dst;
  const uint8_t* source = src;
  for (uint16_t i = 0; i < num; i++) {
    result[i] = source[i];
  }
  return dst;
}

void* memset(void* ptr, int value, uint16_t num) {
  uint8_t* pointer = ptr;
  for (uint16_t i = 0; i < num; i++) {
    pointer[i] = (uint8_t)value;
  }
  return ptr;
}

int memcmp(const void* ptr1, const void* ptr2, uint16_t num) {
  const uint8_t* pointer1 = ptr1;
  const uint8_t* pointer2 = ptr2;

  for (uint16_t i = 0; i < num; i++) {
    if (pointer1[i] != pointer2[i]) {
      return 1;
    }
  }

  return 0;
}

unsigned strlen(const char* str) {
  unsigned result = 0;
  
  while (*str) {
    result++;
    str++;
  }

  return result;
}

const char* strchr(const char* str, char chr) {
  if (str == nullptr) {
    return nullptr;
  }

  while (*str) {
    if (*str == chr) {
      return str;
    }
    str++;
  }

  return nullptr;
}

char* strcpy(char* dst, const char* src) {
  char* result = dst;
  if (dst == nullptr) {
    return nullptr;
  }
  if (src == nullptr) {
    *dst = '\0';
    return dst;
  }

  while (*src) {
    *dst = *src;
    src++;
    dst++;
  }

  *dst = '\0';
  return result;
}

int strcmp(const char* lhs, const char* rhs) {
  while(*lhs && *rhs) {
    if (*lhs != *rhs) {
      return -1;
    }
    lhs++;
    rhs++;
  }
  if (*lhs || *rhs) {
    return 1;
  }
  return 0;
}
