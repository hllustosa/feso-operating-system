#ifndef HAL_CPU_HPP
#define HAL_CPU_HPP

#include "feso/inteiros.hpp"

namespace hal {

void cpu_inicializar_gdt(uint32_t bss);
void cpu_inicializar_idt();
void cpu_inicializar_irq();
void cpu_inicializar_syscall();
void cpu_inicializar_smp();

/*
 * Libera o acesso direto às portas de E/S para código executando no anel 1
 * (ajusta o campo IOPL das flags do processador).
 */
void cpu_habilitar_io_anel1();

} // namespace hal

#endif
