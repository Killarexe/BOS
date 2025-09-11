#ifndef MEMORY_H
#define MEMORY_H

#include "stdint.h"
#include "stdbool.h"

typedef struct HeapBlock {
  uint32_t size;
  bool free;
  struct HeapBlock* next;
} HeapBlock;

void memory_init(void* heap_start, uint32_t heap_size);

void* memory_allocate(uint32_t size);

void* memory_allocate_aligned(uint32_t size, uint32_t alignment);

void memory_free(void* pointer);

uint32_t memory_get_alignment_offset(void* pointer, uint32_t alignment);

bool memory_is_aligned(void* pointer, uint32_t alignment);

#endif
