#ifndef HAL_CPU_HPP
#define HAL_CPU_HPP

#include "boot_info.hpp"
#include "feso/inteiros.hpp"

namespace hal {

/*
 * Prepara a CPU no boot (segmentação, TSS e estado mínimo da arquitetura).
 * Em x86: GDT, usando a pilha inicial de InformacaoBoot.
 * Deve rodar antes de remover o mapeamento de identidade.
 */
void inicializar_cpu(const InformacaoBoot& info);

/*
 * Instala o caminho de interrupções e chamadas ao sistema.
 * Em x86: IDT, IRQs do PIC e gate de syscall. Só após o mapeamento virtual estável.
 */
void inicializar_interrupcoes();

/* Detecta e inicia processadores adicionais (SMP), se houver. */
void cpu_inicializar_smp();

/*
 * Libera o acesso direto às portas de E/S para código executando no anel 1
 * (ajusta o campo IOPL das flags do processador).
 */
void cpu_habilitar_io_anel1();

/* Identificador do processador atual (APIC id em x86 SMP; 0 se UP). */
uint32_t cpu_obter_id();

} // namespace hal

#endif
