#pragma once
/* Somente para clang-tidy: sobrecargas que o i386-elf-g++ -fpermissive aceita
 * implicitamente (char* / void* vs unsigned char*). Nao entra no build do kernel. */

unsigned char* memcpy(void* dest, const void* src, int count);
unsigned char* memset(void* dest, unsigned char val, int count);

int strlen(const char*);
inline int strlen(const unsigned char* s) {
    return strlen(reinterpret_cast<const char*>(s));
}

int strcmp(const char*, const char*);
inline int strcmp(const unsigned char* a, const unsigned char* b) {
    return strcmp(reinterpret_cast<const char*>(a), reinterpret_cast<const char*>(b));
}
inline int strcmp(const unsigned char* a, const char* b) {
    return strcmp(reinterpret_cast<const char*>(a), b);
}
inline int strcmp(const char* a, const unsigned char* b) {
    return strcmp(a, reinterpret_cast<const char*>(b));
}

char* strtok(char*, const char*);
inline char* strtok(unsigned char* s, const char* d) {
    return strtok(reinterpret_cast<char*>(s), d);
}

char* strcat(char*, char*);
inline char* strcat(unsigned char* dest, unsigned char* src) {
    return strcat(reinterpret_cast<char*>(dest), reinterpret_cast<char*>(src));
}
