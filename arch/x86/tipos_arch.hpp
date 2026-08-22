#ifndef ARCH_X86_TIPOS_ARCH_HPP
#define ARCH_X86_TIPOS_ARCH_HPP

/*
 * Tipos de largura fixa e aliases dependentes da arquitetura (i386).
 * Sem stdint.h / libc. Incluído via hal/tipos.hpp.
 */

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long long uint64_t;

typedef signed char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef long long int64_t;

typedef uint32_t uintptr_t;
typedef int32_t intptr_t;
typedef uint32_t size_t;
typedef int32_t ssize_t;

constexpr unsigned FESO_BITS_PONTEIRO = 32;
constexpr unsigned FESO_TAM_PAGINA = 4096;

#endif
