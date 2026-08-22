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

namespace feso {

using Byte = uint8_t;
using Palavra = uint32_t;

using Pid = uint32_t;
using EnderecoVirtual = uintptr_t;
using EnderecoFisico = uintptr_t;
using Tamanho = size_t;
using Descritor = int32_t;
using IrqNumero = uint8_t;

} // namespace feso

#endif
