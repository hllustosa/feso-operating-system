#ifndef HAL_IO_HPP
#define HAL_IO_HPP

#include "feso/inteiros.hpp"

namespace hal {

uint8_t  inb(uint16_t port);
void          outb(uint16_t port, uint8_t data);
uint16_t inw(uint16_t port);
void          outw(uint16_t port, uint16_t data);
void          outsw(uint16_t port, const void* addr, int count);
void          insw(uint16_t port, void* addr, int count);

void serial_escrever(const char* texto);

} // namespace hal

#endif
