#include "drivers/ata.h"
#include "drivers/device.h"
#include "drivers/pci.h"
#include "gdt.h"
#include "interrupts/idt.h"
#include "interrupts/isr.h"
#include "interrupts/irq.h"
#include "drivers/keyboard.h"
#include "shell/shell.h"
#include "string.h"
#include "stdio.h"
#include "drivers/vga.h"

extern uint8_t __bss_start;
extern uint8_t __end;

void __attribute__((section(".entry"))) start(uint16_t boot_drive) {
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

  printf("Setup Interrupts (IRQ)... ");
  IRQ_init();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Starting PCI Manager...");
  pci_probe();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Starting Device Manager... ");
  device_manager_init();
  ata_probe();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Setup Keyboard... ");
  keyboard_init();
  printf("\x1b\x02[OK]\n\x1b");

  printf("Initializing Shell (BOSS)... ");

  Shell shell;
  shell_init(&shell);

  for (uint8_t id = 0; id < pci_get_device_count(); id++) {
    PCIDevice* device = pci_get_device(id);
    printf(
      "PCI Device %d: type: 0x%x, stype: 0x%x, htype: 0x%x, ven: 0x%x, devid: 0x%x\n",
      id,
      device->header.class_code,
      device->header.subclass_code,
      device->header.header_type,
      device->header.vendor_id,
      device->header.device_id
    );
  }
  
  while(1) {
    shell_update(&shell);
  }
}
