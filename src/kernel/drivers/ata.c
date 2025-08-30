#include "ata.h"
#include "../interrupts/irq.h"
#include "../io.h"

void ata_primary_interrupt_handler(Registers* registers) {
  return;
}

void ata_secondary_interrupt_handler(Registers* registers) {
  return;
}

void ata_init() {
  IRQ_register_handler(14, ata_primary_interrupt_handler);
  IRQ_register_handler(15, ata_secondary_interrupt_handler);
}

void ata_wait_ready() {
  while (inb(ATA_PRIMARY_STATUS) & ATA_STATUS_BUSY);
}

// Support secondary ata drive
void ata_read_sector(uint32_t lba, uint8_t* buffer) {
  ata_wait_ready();

  outb(ATA_PRIMARY_DRIVE, 0xE0 | ((lba >> 24) & 0x0F));
  outb(ATA_PRIMARY_SECTOR_COUNT, 1);
  outb(ATA_PRIMARY_SECTOR, lba & 0xFF);
  outb(ATA_PRIMARY_CYLINDER_HIGH, (lba >> 8) & 0xFF);
  outb(ATA_PRIMARY_CYLINDER_LOW, (lba >> 16) & 0xFF);

  outb(ATA_PRIMARY_COMMAND, 0x20);

  ata_wait_ready();

  for (uint16_t i = 0; i < 256; i++) {
    uint16_t data = inw(ATA_PRIMARY_DATA);
    buffer[i * 2] = data & 0xFF;
    buffer[i * 2 + 1] = (data >> 8) & 0xFF;
  }
}
