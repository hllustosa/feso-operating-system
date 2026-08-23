#ifndef HAL_INTERRUPT_HPP
#define HAL_INTERRUPT_HPP

#include "cpu_context.hpp"

namespace hal {

using ManipuladorIrq = void (*)(ContextoCpu* ctx);

void cpu_habilitar_interrupcoes();
void cpu_desabilitar_interrupcoes();

/* Dica ao processador em spin-wait (instrução PAUSE). */
void cpu_pause();

/* Espera a próxima interrupção (instrução HLT). */
void cpu_halt();

} // namespace hal

#endif
