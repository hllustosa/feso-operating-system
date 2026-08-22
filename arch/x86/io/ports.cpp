#include "hal/io.hpp"
#include "feso/inteiros.hpp"

namespace hal {

uint8_t inb(uint16_t port) {
    uint8_t rv;
    __asm__ __volatile__("inb %1, %0" : "=a"(rv) : "dN"(port));
    return rv;
}

void outb(uint16_t port, uint8_t data) {
    __asm__ __volatile__("outb %1, %0" : : "dN"(port), "a"(data));
}

uint16_t inw(uint16_t port) {
    uint16_t ret;
    __asm__ __volatile__("inw %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

void outw(uint16_t port, uint16_t val) {
    __asm__ __volatile__("outw %0, %1" : : "a"(val), "Nd"(port));
}

void outsw(uint16_t port, const void* addr, uint32_t count) {
    __asm__ __volatile__("rep; outsw" : "+S"(addr), "+c"(count) : "d"(port));
}

void insw(uint16_t port, void* addr, uint32_t count) {
    __asm__ __volatile__("rep; insw" : "+D"(addr), "+c"(count) : "d"(port) : "memory");
}

void serial_escrever(const char* texto) {
    const uint16_t COM1 = 0x3F8;
    for (size_t i = 0; texto[i] != '\0'; ++i) {
        outb(COM1, static_cast<uint8_t>(texto[i]));
    }
}

} // namespace hal

extern "C" void serial_escrever(const char* texto) {
    hal::serial_escrever(texto);
}
