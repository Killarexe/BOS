#include "keyboard.h"
#include "../io.h"
#include "../interrupts/irq.h"
#include "string.h"

const char QWERTY_LAYOUT[256] = {
  0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
  '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
  0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
  0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
  '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '-',
  0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0,

  0, 0, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
  '\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
  0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ':', '"', '~',
  0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
  '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '-',
  0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

const char AZERTY_LAYOUT[256] = {
  0, 0, '&', '\xE9', '"', '\'', '(', '-', '\xE8', '_', '\xE7', '\xE0', ')', '=', '\b',
  '\t', 'a', 'z', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '^', '$', '\n',
  0, 'q', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', 'm', '\xF9', '*',
  0, '<', 'w', 'x', 'c', 'v', 'b', 'n', ',', ';', ':', '!', 0,
  '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '-',
  0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0,

  0, 0, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '\xB0', '+', '\b',
  '\t', 'A', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
  0, 'Q', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', 'M', '%', '\xB5',
  0, '>', 'W', 'X', 'C', 'V', 'B', 'N', '?', '.', '/', '\xA7', 0,
  '*', 0, ' ', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, '-',
  0, 0, 0, '+', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

const char* LAYOUT_NAMES[2] = {
  "en",
  "fr"
};

const char* LAYOUTS[2] = {
  QWERTY_LAYOUT,
  AZERTY_LAYOUT
};

Keyboard keyboard;

void keyboard_update_leds() { // FIXME: bugs out
  uint8_t led_status = 0;
  
  if (keyboard.status & KEYBOARD_STATUS_SCROLL_LOCK) {
    led_status |= 0x01;
  }
  if (keyboard.status & KEYBOARD_STATUS_NUM_LOCK) {
    led_status |= 0x02;
  }
  if (keyboard.status & KEYBOARD_STATUS_CAPS_LOCK) {
    led_status |= 0x04;
  }

  outb(KEYBOARD_PS2_DATA_PORT, 0xED);
  while (inb(KEYBOARD_PS2_DATA_PORT) != 0xFA);
  outb(KEYBOARD_PS2_DATA_PORT, led_status);
  while (inb(KEYBOARD_PS2_DATA_PORT) != 0xFA);
}

void keyboard_init() {
  memset(&keyboard, 0x00, sizeof(Keyboard));
  keyboard.status |= KEYBOARD_STATUS_NUM_LOCK;

  keyboard.current_layout = QWERTY_LAYOUT;
  keyboard.input_buffer_index = 0xFF;

  keyboard_update_leds();

  IRQ_register_handler(0x01, keyboard_interrupt_handler);
}

char scancode_to_ascii(uint8_t scancode) {
  bool is_uppercase = (keyboard.status & KEYBOARD_STATUS_SHIFT) != 0;
  if (keyboard.status & KEYBOARD_STATUS_CAPS_LOCK) {
    is_uppercase = !is_uppercase;
  }

  if (is_uppercase) {
    scancode += 128;
  }

  return keyboard.current_layout[scancode];
}

void keyboard_append_input(KeyEvent event) {
  keyboard.input_buffer[keyboard.input_buffer_index].is_release = event.is_release;
  keyboard.input_buffer[keyboard.input_buffer_index].code = event.code;
  keyboard.input_buffer[keyboard.input_buffer_index].chr = event.chr;
  keyboard.input_buffer[keyboard.input_buffer_index].is_extended = event.is_extended;
  keyboard.input_buffer_index++;
  keyboard.input_buffer_index %= KEYBOARD_INPUT_BUFFER_SIZE;
}

void keyboard_process_extended_scancode(uint8_t scancode, bool is_release) {
  switch (scancode) {
    case 0x1D:
      if (!is_release) {
        keyboard.status |= KEYBOARD_STATUS_SHIFT;
      } else {
        keyboard.status &= ~KEYBOARD_STATUS_SHIFT;
      }
      break;

    case 0x38:
      if (!is_release) {
        keyboard.status |= KEYBOARD_STATUS_ALT;
      } else {
        keyboard.status &= ~KEYBOARD_STATUS_ALT;
      }
      break;
    default:
      keyboard_append_input((KeyEvent){
        .code = scancode,
        .is_release = is_release,
        .chr = '\0',
        .is_extended = true
      });
      break;
  }
}

void keyboard_process_scancode(uint8_t scancode) {
  if (scancode == 0xE1) {
    return;
  }

  if (scancode == 0xE0) {
    keyboard.status |= KEYBOARD_STATUS_EXTENDED_SCANCODE;
    return;
  }

  bool is_release = (scancode & 0x80) != 0;
  scancode &= 0x7F;

  if (keyboard.status & KEYBOARD_STATUS_EXTENDED_SCANCODE) {
    keyboard_process_extended_scancode(scancode, is_release);
    keyboard.status &= ~KEYBOARD_STATUS_EXTENDED_SCANCODE;
    return;
  }

  switch (scancode) {
    case 0x2A:
    case 0x36:
      if (!is_release) {
        keyboard.status |= KEYBOARD_STATUS_SHIFT;
      } else {
        keyboard.status &= ~KEYBOARD_STATUS_SHIFT;
      }
      break;

    case 0x1D:
      if (!is_release) {
        keyboard.status |= KEYBOARD_STATUS_CTRL;
      } else {
        keyboard.status &= ~KEYBOARD_STATUS_CTRL;
      }
      break;

    case 0x38:
      if (!is_release) {
        keyboard.status |= KEYBOARD_STATUS_ALT;
      } else {
        keyboard.status &= ~KEYBOARD_STATUS_ALT;
      }
      break;

    case 0x3A:
      if (!is_release) {
        keyboard.status ^= KEYBOARD_STATUS_CAPS_LOCK;
        keyboard_update_leds();
      }
      break;

    case 0x45:
      if (!is_release) {
        keyboard.status ^= KEYBOARD_STATUS_NUM_LOCK;
        keyboard_update_leds();
      }
      break;

    case 0x46:
      if (!is_release) {
        keyboard.status ^= KEYBOARD_STATUS_SCROLL_LOCK;
        keyboard_update_leds();
      }
      break;

    default:
      char chr = scancode_to_ascii(scancode);
      keyboard_append_input((KeyEvent){
        .is_release = is_release,
        .code = scancode,
        .chr = chr,
        .is_extended = false
      });
      break;
  }
}

void keyboard_interrupt_handler(Registers* _registers) {
  uint8_t scancode = inb(KEYBOARD_PS2_DATA_PORT);
  keyboard_process_scancode(scancode);
}

KeyEvent keyboard_get_input() {
  if (keyboard.input_buffer_index == 0) {
    return KEY_EMPTY;
  }

  KeyEvent result = keyboard.input_buffer[keyboard.input_buffer_index - 1];
  keyboard.input_buffer_index--;
  keyboard.input_buffer_index %= KEYBOARD_INPUT_BUFFER_SIZE;

  return result;
}

KeyboardStatus keybord_get_status() {
  return keyboard.status;
}

void keyboard_set_status(KeyboardStatus status) {
  keyboard.status = status;
  keyboard_update_leds();
}

const char* keyboard_get_layout() {
  return keyboard.current_layout;
}

void keyboard_set_layout(const char* layout) {
  keyboard.current_layout = layout;
}
