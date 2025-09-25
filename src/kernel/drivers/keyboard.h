#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "../interrupts/isr.h"
#include "stdint.h"
#include "stdbool.h"

#define KEYBOARD_PS2_DATA_PORT 0x60
#define KEYBOARD_PS2_CONTROLLER_PORT 0x64

#define KEYBOARD_INPUT_BUFFER_SIZE 255

extern const char QWERTY_LAYOUT[256];
extern const char AZERTY_LAYOUT[256];

extern const char* LAYOUT_NAMES[2];
extern const char* LAYOUTS[2];

typedef enum KeyboardStatus {
  KEYBOARD_STATUS_CTRL = 0x01,
  KEYBOARD_STATUS_ALT = 0x02,
  KEYBOARD_STATUS_SHIFT = 0x04,
  KEYBOARD_STATUS_CAPS_LOCK = 0x08,
  KEYBOARD_STATUS_NUM_LOCK = 0x10,
  KEYBOARD_STATUS_SCROLL_LOCK = 0x20,
  KEYBOARD_STATUS_EXTENDED_SCANCODE = 0x40,
} KeyboardStatus;

typedef enum KeyEventExtendedCode {
  KEY_EVENT_EXTENDED_CODE_LEFT = 0x4B,
  KEY_EVENT_EXTENDED_CODE_RIGHT = 0x4D,
  KEY_EVENT_EXTENDED_CODE_UP = 0x48,
  KEY_EVENT_EXTENDED_CODE_DOWN = 0x50,
  KEY_EVENT_EXTENDED_CODE_INSERT = 0x52,
  KEY_EVENT_EXTENDED_CODE_HOME = 0x47,
  KEY_EVENT_EXTENDED_CODE_PRIOR = 0x49,
  KEY_EVENT_EXTENDED_CODE_DELETE = 0x53,
  KEY_EVENT_EXTENDED_CODE_END = 0x4F,
  KEY_EVENT_EXTENDED_CODE_NEXT = 0x51,
} KeyEventExtendedCode;

typedef struct KeyEvent {
  uint8_t code;
  char chr;
  bool is_release;
  bool is_extended;
} KeyEvent;

typedef struct Keyboard {
  KeyboardStatus status;
  KeyEvent input_buffer[KEYBOARD_INPUT_BUFFER_SIZE];
  uint8_t input_buffer_index;
  const char* current_layout;
} Keyboard;

#define KEY_EMPTY (KeyEvent){0, 0, false}

void keyboard_interrupt_handler(Registers* registers);

void keyboard_init();

KeyEvent keyboard_get_input();

KeyboardStatus keybord_get_status();

void keyboard_set_status(KeyboardStatus status);

const char* keyboard_get_layout();

void keyboard_set_layout(const char* layout);

#endif
