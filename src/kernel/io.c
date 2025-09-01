#include "io.h"

void outb(uint16_t port, uint8_t value) {
  __asm__ volatile (
    "outb %b0, %w1"
    :
    : "a" (value), "Nd" (port)
    : "memory"
  );
} 

uint8_t inb(uint16_t port) {
  uint8_t result;

  __asm__ volatile(
    "inb %w1, %b0"
    : "=a" (result)
    : "Nd" (port)
    : "memory"
  );

  return result;
} 

void outw(uint16_t port, uint16_t value) {
  __asm__ volatile (
    "outw %w0, %w1"
    :
    : "a" (value), "Nd" (port)
    : "memory"
  );
}

uint16_t inw(uint16_t port) {
  uint16_t result;

  __asm__ volatile(
    "inw %w1, %w0"
    : "=a" (result)
    : "Nd" (port)
    : "memory"
  );

  return result;
}

void outl(uint16_t port, uint32_t value) {
  __asm__ volatile (
    "outl %%eax, %%dx"
    :
    : "a" (value), "dN" (port)
    : "memory"
  );
}

uint32_t inl(uint16_t port) {
  uint32_t result;

  __asm__ volatile(
    "inl %%dx, %%eax"
    : "=a" (result)
    : "dN" (port)
  );

  return result;
}

void io_wait(void) {
  outb(0x80, 0x00);
}
