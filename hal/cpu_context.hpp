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

/** Anel de privilégio x86 usado ao preparar o contexto inicial de uma thread. */
enum class AnelPrivilegio : uint8_t {
    Kernel = 0,  // anel 0 (idle / código do núcleo)
    Driver = 1,  // anel 1
    Usuario = 3, // anel 3
};

/* Define o valor de retorno da syscall/interrupção no contexto salvo. */
void contexto_definir_retorno(ContextoCpu* ctx, uint32_t valor);

/*
 * Preenche segmentos, EIP/ESP/EFLAGS e zera GPRs para a primeira execução.
 * Em anel Kernel, ESP fica em POS_INICIAL_KERNEL - 4 (pilha do núcleo).
 */
void contexto_preparar_thread(ContextoCpu* ctx, AnelPrivilegio anel, uint32_t eip, uint32_t esp,
                              uint32_t eflags);

} // namespace hal

#endif
