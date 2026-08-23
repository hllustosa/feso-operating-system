#ifndef _KERNEL_UTILIDADES
#define _KERNEL_UTILIDADES

#include "hal/tipos.hpp"

#define TRUE 1
#define NULL 0

/**
Classe que representa um recurso no sistema feSO, e mantém um mutex para controle de acesso
assoaciado.
*/
class Recurso {
  public:
    int32_t qtd;
    int32_t rec_num;
    int32_t mutex;
    int32_t id_dono;

    void down();
    void up();
};

/**
Operação up do mutex.
*/
extern "C" void _up();

/**
Operação down do mutex.
*/
extern "C" void _down(int32_t* mutex);

/**
Função memcpy da biblioteca padrão.
*/
extern "C" uint8_t* memcpy(uint8_t*, uint8_t*, size_t);

/**
Função memset da biblioteca padrão.
*/
uint8_t* memset(uint8_t*, uint8_t, size_t);

/**
Função memsetw da biblioteca padrão.
*/
uint16_t* memsetw(uint16_t*, uint16_t, size_t);

/**
Função strcmp da biblioteca padrão.
*/
int32_t strcmp(const char* s1, const char* s2);

/**
Função strlen da biblioteca padrão.
*/
size_t strlen(const char*);

/**
Função strtok da biblioteca padrão.
*/
char* strtok(char* s, const char* delim);

/**
Função strcat da biblioteca padrão.
*/
char* strcat(char* dest, char* src);

void* malloc(size_t nbytes);
void free(void* ap);

// conversão de dados

/**
Função ftoa da biblioteca padrão.
*/
char* ftoa(double valor);

/**
Função strtod da biblioteca padrão.
*/
double strtod(const char* str, char** endptr);

/**
Função atoi da biblioteca padrão.
*/
int32_t atoi(const char* c);

/**
Função itoa da biblioteca padrão.
*/
char* itoa(int32_t val, int32_t base);

/**
Função itoa da biblioteca padrão.
*/
char* itoa2(int32_t val, int32_t base, char* buf);

// leitura de portas (delegadas à HAL x86)
#include "hal/io.hpp"
inline uint8_t inportb(uint16_t port) {
    return hal::inb(port);
}
inline void outportb(uint16_t port, uint8_t data) {
    hal::outb(port, data);
}
inline void outportw(uint16_t port, uint16_t val) {
    hal::outw(port, val);
}
inline uint16_t inportw(uint16_t port) {
    return hal::inw(port);
}
inline void outportsw(uint16_t port, const void* addr, uint32_t cnt) {
    hal::outsw(port, addr, cnt);
}
inline void inportsw(uint16_t port, void* addr, uint32_t cnt) {
    hal::insw(port, addr, cnt);
}

/* QEMU isa-debugcon (port 0xE9). Safe for kernel + drivers (ring 0/1).
 * User apps (ring 3) must NOT call this — outb will GP-fault.
 * Enable with: make iso FESO_DEBUG_BOOT=1
 */
#ifdef FESO_DEBUG_BOOT
inline void dbg(char c) {
    outportb(0xE9, static_cast<uint8_t>(c));
}
inline void dbg_hex8(uint32_t v) {
    const char* hex = "0123456789abcdef";
    dbg(hex[(v >> 4) & 0xF]);
    dbg(hex[v & 0xF]);
}
inline void dbg_str(const char* s) {
    while (s && *s)
        dbg(*s++);
}
#else
inline void dbg(char) {}
inline void dbg_hex8(uint32_t) {}
inline void dbg_str(const char*) {}
#endif

// misc
/**
Obtém o valor do bit em uma posição específica.
*/
int32_t obter_estado_bit(uint8_t bloco, int16_t index);

/**
Seta o valor do bit em uma posição específica.
*/
void setar_byte(uint8_t* bloco, int16_t index, int16_t val);

/**
Retorna o valor maior entre a e b.
*/
int32_t MAIOR(int32_t a, int32_t b);

#endif
