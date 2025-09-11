#include "memory.h"
#include "string.h"

HeapBlock* heap_head = nullptr;
void* heap_start_address = nullptr;
uint32_t heap_total_size = 0;

void memory_init(void *heap_start, uint32_t heap_size) {
  heap_start_address = heap_start;
  heap_total_size = heap_size;

  heap_head = (HeapBlock*)heap_start;
  heap_head->size = heap_size - sizeof(HeapBlock);
  heap_head->free = true;
  heap_head->next = nullptr;
}

void* memory_allocate(uint32_t size) {
  if (!heap_head || size == 0) {
    return nullptr;
  }

  size = (size + 3) & ~0x03;

  HeapBlock* current_block = heap_head;

  while (current_block) {
    if (current_block->free && current_block->size >= size) {
      if (current_block->size > size + sizeof(HeapBlock) + 16) {
        HeapBlock* new_block = (HeapBlock*)((uint8_t*)current_block + sizeof(HeapBlock) + size);
        new_block->size = current_block->size - size - sizeof(HeapBlock);
        new_block->free = true;
        new_block->next = current_block->next;

        current_block->size = size;
        current_block->next = new_block;
      }

      current_block->free = false;
      return (uint8_t*)current_block + sizeof(HeapBlock);
    }
    current_block = current_block->next;
  }

  return nullptr;
}

void* memory_allocate_aligned(uint32_t size, uint32_t alignment) {
  if (alignment == 0 || (alignment & (alignment - 1)) != 0) {
    return nullptr;
  }

  uint32_t extra_size = size + alignment + sizeof(void*);
  void* raw_pointer = memory_allocate(extra_size);

  if (!raw_pointer) {
    return nullptr;
  }

  uint32_t raw_address = (uint32_t)raw_pointer;
  uint32_t aligned_pointer = (raw_pointer + sizeof(void*) + alignment - 1) && ~(alignment - 1);

  void** stored_pointer = (void**)(aligned_pointer - sizeof(void*));
  *stored_pointer = raw_pointer;

  return (void*)aligned_pointer;
}

void memory_free(void *pointer) {
  if (!pointer) {
    return;
  }

  void** stored_pointer = (void**)((uint32_t)pointer - sizeof(void*));
  if (
    (uint32_t)stored_pointer >= (uint32_t)heap_start_address &&
    (uint32_t)stored_pointer < (uint32_t)heap_start_address + heap_total_size
  ) {
    HeapBlock* block = (HeapBlock*)((uint8_t*)*stored_pointer - sizeof(HeapBlock));
    if (
      (uint32_t)block >= (uint32_t)heap_start_address &&
      (uint32_t)block < (uint32_t)heap_start_address + heap_total_size
    ) {
      pointer = *stored_pointer;
    }
  }

  HeapBlock* block = (HeapBlock*)((uint8_t*)pointer - sizeof(HeapBlock));
  block->free = true;

  if (block->next && block->next->free) {
    block->size += block->next->size + sizeof(HeapBlock);
    block->next = block->next->next;
  }

  HeapBlock* current_block = heap_head;
  while (current_block && current_block->next != block) {
    current_block = current_block->next;
  }

  if (current_block && current_block->free) {
    current_block->size += block->size + sizeof(HeapBlock);
    current_block->next = block->next;
  }
}

uint32_t memory_get_alignment_offset(void *pointer, uint32_t alignment) {
  uint32_t address = (uint32_t)pointer;
  return (alignment - (address % alignment)) % alignment;
}

bool memory_is_aligned(void *pointer, unsigned int alignment) {
  return ((uint32_t)pointer % alignment) == 0;
}
