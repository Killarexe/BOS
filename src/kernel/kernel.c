#include "drivers/ata.h"
#include "drivers/ahci.h"
#include "drivers/device.h"
#include "drivers/pci.h"
#include "gdt.h"
#include "interrupts/idt.h"
#include "interrupts/isr.h"
#include "interrupts/irq.h"
#include "drivers/keyboard.h"
#include "memory.h"
#include "shell/shell.h"
#include "string.h"
#include "stdio.h"
#include "drivers/vga.h"
#include "drivers/uhci.h"

#define HEAP_SIZE 1048576 // 1MiB

extern uint8_t __bss_start;
extern uint8_t __end;

void __attribute__((section(".entry"))) start() {
  memset(&__bss_start, 0, (&__end) - (&__bss_start));

  clrscr();
  cursor_disable();
  printf("BOS kernel initialization...\n");
  
  printf("Loading Global Description Table (GDT)... ");
  GDT_init();
  printf("\x1b\x02[OK]\n\x1b");
  
  printf("Loading Interrupt Description Table (IDT)... ");
  IDT_init();
  printf("\x1b\x02[OK]\n\x1b");
  
  printf("Adding Interrupt handlers (ISR)... ");
  ISR_init();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Starting PCI Manager...");
  pci_probe();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Setup Keyboard... ");
  keyboard_init();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Setup Interrupts (IRQ)... ");
  IRQ_init();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Allocating Heap with size %u KiB...", HEAP_SIZE / 1024);
  memory_init(&__end, HEAP_SIZE);
  printf("\x1b\x02[OK]\n\x1b");

  printf("Starting Device Manager... ");
  device_manager_init();
  ata_probe();
  ahci_probe();
  uhci_probe();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Initializing Shell (BOSS)... ");

  Shell shell;
  shell_init(&shell);

  while(1) {
    shell_update(&shell);
  }
}
