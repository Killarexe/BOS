#include "pit.h"
#include "../io.h"

volatile uint64_t system_ticks = 0;

void pit_init() {
  outb(PIT_COMMAND, 0x34);

  uint16_t divisor = PIT_FREQUENCY / 1000;
  outb(PIT_CHANNEL_0, divisor & 0xFF);
  outb(PIT_CHANNEL_0, (divisor >> 8) & 0xFF);
}

void pit_tick() {
  system_ticks++;
}

uint64_t pit_get_ticks() {
  return system_ticks;
}

void pit_sleep(uint32_t milliseconds) {
  if (milliseconds == 0) {
    return;
  }

  uint64_t end_ticks = system_ticks + milliseconds;

  if (system_ticks == 0) {
    return;
  }

  while (system_ticks < end_ticks) {
    asm volatile("nop");
  }
}

void pit_play_square(uint32_t frequency) {
  uint32_t divisor = PIT_FREQUENCY / frequency;
  
  outb(PIT_COMMAND, 0b10110110);
  outb(PIT_CHANNEL_2, divisor & 0xFF);
  outb(PIT_CHANNEL_2, (divisor >> 8) & 0xFF);

  uint8_t temp = inb(0x61);
  if (temp != (temp | 3)) {
    outb(0x61, temp | 3);
  }
}

void pit_stop_square() {
  uint8_t tmp = inb(0x61) & 0xFC;
  outb(0x61, tmp);
}
