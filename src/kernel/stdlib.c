#include "memory.h"

int atoi(const char* nptr) {
  int result = 0;

  while (*nptr) {
    result *= 10;

    if (*nptr < '0' || *nptr > '9') {
      return 0;
    }

    result += *nptr - '0';
    nptr++;
  }

  return result;
}

void* malloc(uint32_t size) {
  return memory_allocate(size);
}

void free(void* ptr) {
  memory_free(ptr);
}
