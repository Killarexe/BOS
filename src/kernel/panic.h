#ifndef PANIC_H
#define PANIC_H

typedef enum PanicType {
  DEFAULT,
  INTERRUPT_ERROR
} PanicType;

void panic(const char* error_message, PanicType panic_type, ...);

void halt();

#endif
