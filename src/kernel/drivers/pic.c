#include "pic.h"
#include "io.h"

void PIC_setup(uint8_t offset_pic1, uint8_t offset_pic2) {
  outb(PIC_MASTER_COMMAND_PORT, PIC_FLAGS_INITIALIZE | PIC_FLAGS_EXTEND);
  io_wait();
  outb(PIC_SLAVE_COMMAND_PORT, PIC_FLAGS_INITIALIZE | PIC_FLAGS_EXTEND);
  io_wait();

  outb(PIC_MASTER_DATA_PORT, offset_pic1);
  io_wait();
  outb(PIC_SLAVE_DATA_PORT, offset_pic2);
  io_wait();

  outb(PIC_MASTER_DATA_PORT, 0x04); // Tell the master PIC has a slave at IRQ2
  io_wait();
  outb(PIC_SLAVE_DATA_PORT, 0x02); // Tell the slave PIC it's a slave with cascade identity
  io_wait();

  outb(PIC_MASTER_DATA_PORT, PIC_EXTENDED_FLAGS_8086);
  io_wait();
  outb(PIC_SLAVE_DATA_PORT, PIC_EXTENDED_FLAGS_8086);
  io_wait();

  outb(PIC_MASTER_DATA_PORT, 0);
  io_wait();
  outb(PIC_SLAVE_DATA_PORT, 0);
  io_wait();
}

void PIC_send_EOI(uint8_t irq) {
  if (irq >= 8) {
    outb(PIC_SLAVE_COMMAND_PORT, PIC_COMMANDS_END_OF_INTERRUPT);
    io_wait();
  } 
  outb(PIC_MASTER_COMMAND_PORT, PIC_COMMANDS_END_OF_INTERRUPT);
}

void PIC_disable() {
  outb(PIC_MASTER_DATA_PORT, PIC_COMMANDS_MASK_ALL);
  io_wait();
  outb(PIC_SLAVE_DATA_PORT, PIC_COMMANDS_MASK_ALL);
  io_wait();
}

void PIC_set_mask(uint8_t irq) {
  uint8_t port = PIC_MASTER_DATA_PORT;
  if (irq >= 8) {
    irq -= 8;
    port = PIC_SLAVE_DATA_PORT;
  }

  uint8_t mask = inb(port);
  outb(port, mask | (1 << irq));
}

void PIC_clear_mask(uint8_t irq) {
  uint8_t port = PIC_MASTER_DATA_PORT;
  if (irq >= 8) {
    irq -= 8;
    port = PIC_SLAVE_DATA_PORT;
  }

  uint8_t mask = inb(port);
  outb(port, mask & ~(1 << irq));
}

uint16_t PIC_read_IRQ_request_register() {
  outb(PIC_MASTER_COMMAND_PORT, PIC_COMMANDS_READ_IRR);
  io_wait();
  outb(PIC_MASTER_COMMAND_PORT, PIC_COMMANDS_READ_IRR);
  io_wait();
  return inb(PIC_SLAVE_COMMAND_PORT) | ((uint16_t)(inb(PIC_MASTER_COMMAND_PORT) << 8));
}

uint16_t PIC_read_in_service_register() {
  outb(PIC_MASTER_COMMAND_PORT, PIC_COMMANDS_READ_ISR);
  io_wait();
  outb(PIC_MASTER_COMMAND_PORT, PIC_COMMANDS_READ_ISR);
  io_wait();
  return inb(PIC_SLAVE_COMMAND_PORT) | ((uint16_t)(inb(PIC_MASTER_COMMAND_PORT) << 8));
}
