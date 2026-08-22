#ifndef HAL_CPU_CONTEXT_HPP
#define HAL_CPU_CONTEXT_HPP

#include "feso/inteiros.hpp"

namespace hal {

/** Estado da CPU salvo na pilha ao tratar interrupção ou exceção (layout x86). */
struct ContextoCpu {
    uint32_t gs, fs, es, ds;
    uint32_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
    uint32_t int_no, err_code;
    uint32_t eip, cs, eflags, useresp, ss;
} __attribute__((packed));

} // namespace hal

#endif
