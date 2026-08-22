#ifndef HAL_TIPOS_HPP
#define HAL_TIPOS_HPP

/*
 * Tipos canônicos do feSO.
 * Código novo pode incluir este header; a migração do legado é gradual.
 */

#if defined(__i386__) || defined(FESO_ARCH_X86)
#include "arch/x86/tipos_arch.hpp"
#else
#error "Arquitetura nao suportada: adicione arch/<arch>/tipos_arch.hpp e o include aqui"
#endif

using BYTE = uint8_t;
using WORD = uint32_t;
using PID = uint32_t;
using END_VIRTUAL = uintptr_t;
using END_FISICO = uintptr_t;
using DESCRITOR = int32_t;
using NUMERO_IRQ = uint8_t;

#endif
