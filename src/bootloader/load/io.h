#ifndef IO_H
#define IO_H

#include "stdint.h"

inline void outb(uint16_t port, uint8_t value);

inline uint8_t intb(uint16_t port);

inline void io_wait(void);

#endif
