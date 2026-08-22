/*   This program is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    This program is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef _KERNEL_UTILIDADES
#define _KERNEL_UTILIDADES

#define TRUE 1
#define NULL 0

/**
Classe que representa um recurso no sistema feSO, e mantém um mutex para controle de acesso
assoaciado.
*/
class Recurso {
  public:
    int qtd;
    int rec_num;
    int mutex;
    int id_dono;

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
extern "C" void _down(int* mutex);

/**
Função memcpy da biblioteca padrão.
*/
extern "C" unsigned char* memcpy(unsigned char*, unsigned char*, int);

/**
Função memset da biblioteca padrão.
*/
unsigned char* memset(unsigned char*, unsigned char, int);

/**
Função memsetw da biblioteca padrão.
*/
unsigned short* memsetw(unsigned short*, unsigned short, int);

/**
Função strcmp da biblioteca padrão.
*/
int strcmp(const char* s1, const char* s2);

/**
Função strlen da biblioteca padrão.
*/
int strlen(const char*);

/**
Função strtok da biblioteca padrão.
*/
char* strtok(char* s, const char* delim);

/**
Função strcat da biblioteca padrão.
*/
char* strcat(char* dest, char* src);

void* malloc(unsigned nbytes);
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
int atoi(const char* c);

/**
Função itoa da biblioteca padrão.
*/
char* itoa(int val, int base);

/**
Função itoa da biblioteca padrão.
*/
char* itoa2(int val, int base, char* buf);

// leitura de portas (delegadas à HAL x86)
#include "hal/io.hpp"
inline unsigned char inportb(unsigned short port) {
    return hal::inb(port);
}
inline void outportb(unsigned short port, unsigned char data) {
    hal::outb(port, data);
}
inline void outportw(unsigned short port, unsigned short val) {
    hal::outw(port, val);
}
inline unsigned short inportw(unsigned short port) {
    return hal::inw(port);
}
inline void outportsw(unsigned short port, const void* addr, int cnt) {
    hal::outsw(port, addr, cnt);
}
inline void inportsw(unsigned short port, void* addr, int cnt) {
    hal::insw(port, addr, cnt);
}

/* QEMU isa-debugcon (port 0xE9). Safe for kernel + drivers (ring 0/1).
 * User apps (ring 3) must NOT call this — outb will GP-fault.
 * Enable with: make iso FESO_DEBUG_BOOT=1
 */
#ifdef FESO_DEBUG_BOOT
inline void dbg(char c) {
    outportb(0xE9, static_cast<unsigned char>(c));
}
inline void dbg_hex8(unsigned int v) {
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
inline void dbg_hex8(unsigned int) {}
inline void dbg_str(const char*) {}
#endif

// misc
/**
Obtém o valor do bit em uma posição específica.
*/
int obter_estado_bit(unsigned char bloco, short index);

/**
Seta o valor do bit em uma posição específica.
*/
void setar_byte(unsigned char* bloco, short index, short val);

/**
Retorna o valor maior entre a e b.
*/
int MAIOR(int a, int b);

#endif
