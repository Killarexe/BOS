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
  
  printf("Loading Global Description Table (GDT)...\t");
  GDT_init();
  printf("\x1b\x02[OK]\n\x1b");
  
  printf("Loading Interrupt Description Table (IDT)...\t");
  IDT_init();
  printf("\x1b\x02[OK]\n\x1b");
  
  printf("Adding Interrupt handlers (ISR)...\t");
  ISR_init();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Starting PCI Manager...\t");
  pci_probe();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Setup Keyboard...\t");
  keyboard_init();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Setup Interrupts (IRQ)...\t");
  IRQ_init();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Allocating Heap with size %u KiB...\t", HEAP_SIZE / 1024);
  memory_init(&__end, HEAP_SIZE);
  printf("\x1b\x02[OK]\n\x1b");

  printf("Starting Device Manager...\t");
  device_manager_init();
  printf("\x1b\x02[OK]\n\x1b");
  
  printf("\tProbing ATA disks...\t");
  ata_probe();
  printf("\t\x1b\x02[OK]\n\x1b");

  printf("\tProbing AHCI disks...\t");
  ahci_probe();
  printf("\t\x1b\x02[OK]\n\x1b");

  printf("\tProbing UHCI devices...\t");
  if (uhci_probe()) {
    printf("\t\x1b\x02[OK]\n\x1b");
  }

  printf("Starting shell...");

  Shell shell;
  shell_init(&shell);

  while(1) {
    shell_update(&shell);
  }
}
