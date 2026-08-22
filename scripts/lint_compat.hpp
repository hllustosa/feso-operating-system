#pragma once
#include "hal/tipos.hpp"

/* Somente para clang-tidy: sobrecargas que o i386-elf-g++ -fpermissive aceita
 * implicitamente (char* / void* vs unsigned char*). Nao entra no build do kernel. */

uint8_t* memcpy(void* dest, const void* src, size_t count);
uint8_t* memset(void* dest, uint8_t val, size_t count);

int32_t strlen(const char*);
inline int32_t strlen(const uint8_t* s) {
    return strlen(reinterpret_cast<const char*>(s));
}

int32_t strcmp(const char*, const char*);
inline int32_t strcmp(const uint8_t* a, const uint8_t* b) {
    return strcmp(reinterpret_cast<const char*>(a), reinterpret_cast<const char*>(b));
}
inline int32_t strcmp(const uint8_t* a, const char* b) {
    return strcmp(reinterpret_cast<const char*>(a), b);
}
inline int32_t strcmp(const char* a, const uint8_t* b) {
    return strcmp(a, reinterpret_cast<const char*>(b));
}

char* strtok(char*, const char*);
inline char* strtok(uint8_t* s, const char* d) {
    return strtok(reinterpret_cast<char*>(s), d);
}

char* strcat(char*, char*);
inline char* strcat(uint8_t* dest, uint8_t* src) {
    return strcat(reinterpret_cast<char*>(dest), reinterpret_cast<char*>(src));
}
