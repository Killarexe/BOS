#include "panic.h"
#include "interrupts/isr.h"
#include "stdio.h"
#include "drivers/vga.h"

void panic(const char* error_message, PanicType panic_type, ...) {
  vga_set_color(vga_color(VGA_COLOR_WHITE, VGA_COLOR_RED));
  clrscr();
  cursor_disable();
  printf("A fatal error occured! :(\n\nError: %s\n\n\n\n", error_message);

  int* arguments = ((int*)&panic_type) + 1;

  switch (panic_type) {
    case INTERRUPT_ERROR:
      Registers* registers = *(Registers**)(arguments);
      printf(
        "Interrupt code %u: %s\nError code: %u\n\n",
        registers->interrupt,
        INTERRUPT_ERROR_NAMES[registers->interrupt],
        registers->error
      );

      printf("Registers:\n");
      printf(
        "eax=0x%x, ebx=0x%x, ecx=0x%x, edx=0x%x, esi=0x%x, edi=0x%x,\n",
        registers->eax,
        registers->ebx,
        registers->ecx,
        registers->edx,
        registers->esi,
        registers->edi
      );
      printf(
        "esp=0x%x, ebp=0x%x, eip=0x%x, cs=0x%x, ds=0x%x, ss=0x%x,\n",
        registers->esp,
        registers->ebp,
        registers->eip,
        registers->cs,
        registers->ds,
        registers->ss
      );
      break;
    case DEFAULT:
    default:
      break;
  }

  vga_set_print_position(VGA_WIDTH * (VGA_HEIGHT - 1));
  printf("Kernel panic error. Please reboot your computer.");
  halt();
}

void halt() {
  __asm__ volatile (
    "cli\n"
    "hlt"
    :
    :
    :
  );
}
