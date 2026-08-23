#ifndef HAL_INTERRUPT_HPP
#define HAL_INTERRUPT_HPP

#include "cpu_context.hpp"
#include "tipos.hpp"

namespace hal {

using ManipuladorIrq = void (*)(ContextoCpu* ctx);

/* Quantidade de linhas de IRQ da plataforma (PIC 8259: 0–15). */
constexpr uint8_t QTD_IRQS = 16;

void cpu_habilitar_interrupcoes();
void cpu_desabilitar_interrupcoes();

/* Dica ao processador em spin-wait (instrução PAUSE). */
void cpu_pause();

/* Espera a próxima interrupção (instrução HLT). */
void cpu_halt();

/*
 * Entra em espera ociosa permanente: HLT em loop até a próxima interrupção.
 * Não retorna.
 */
void cpu_entrar_ocioso();

/* Converte o vetor de interrupção do contexto no número de IRQ da plataforma. */
NUMERO_IRQ irq_de_contexto(const ContextoCpu* ctx);

/* Registra o manipulador de uma linha de IRQ. */
void irq_instalar(NUMERO_IRQ irq, ManipuladorIrq handler);

} // namespace hal

#endif
