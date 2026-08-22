#ifndef _UTILIDADES
#define _UTILIDADES

#include "hal/tipos.hpp"

#define TRUE 1
#define NULL 0

/**
Classe que representa um recurso no sistema feSO (stub em userland).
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

// biblioteca padrão
uint8_t* memcpy(uint8_t*, uint8_t*, size_t);
uint8_t* memset(uint8_t*, uint8_t, size_t);
uint16_t* memsetw(uint16_t*, uint16_t, size_t);
int32_t strcmp(const char* s1, const char* s2);
size_t strlen(const char*);
char* strtok(char* s, const char* delim);
char* strcat(char* dest, char* src);

// memoria
void* malloc(size_t nbytes);
void free(void* ap);

// leitura de portas
uint8_t inportb(uint16_t);
void outportb(uint16_t, uint8_t);
void outportw(uint16_t port, uint16_t val);
uint16_t inportw(uint16_t port);
void outportsw(uint16_t port, const void* addr, uint32_t cnt);
void inportsw(uint16_t port, void* addr, uint32_t cnt);

// conversão de dados
char* ftoa(double valor);
double strtod(const char* str, char** endptr);
int32_t atoi(const char* c);
char* itoa(int32_t val, int32_t base);
char* itoa2(int32_t val, int32_t base, char* buf);

// outras
int32_t obter_estado_bit(uint8_t bloco, int16_t index);
void setar_byte(uint8_t* bloco, int16_t index, int16_t val);
int32_t MAIOR(int32_t a, int32_t b);

#endif
