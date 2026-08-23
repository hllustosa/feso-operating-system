#include "hal/interrupt.hpp"
#include "hal/cpu.hpp"

namespace hal {

/*
 * Campo IOPL do EFLAGS (bits 12 e 13): nível de privilégio mínimo para
 * instruções de E/S. Valor 1 libera IN/OUT para o anel 1.
 * Intel SDM Vol. 3A, "EFLAGS Register".
 */
constexpr uint32_t EFLAGS_IOPL_ANEL1 = 0x1000u;

void cpu_habilitar_interrupcoes() {
    __asm__ __volatile__("sti");
}

void cpu_desabilitar_interrupcoes() {
    __asm__ __volatile__("cli");
}

void cpu_pause() {
    __asm__ __volatile__("pause");
}

void cpu_halt() {
    __asm__ __volatile__("hlt");
}

void cpu_entrar_ocioso() {
    for (;;) {
        cpu_halt();
    }
}

void cpu_habilitar_io_anel1() {
    uint32_t eflags;
    __asm__ __volatile__("pushf\n\tpop %0" : "=r"(eflags));
    eflags |= EFLAGS_IOPL_ANEL1;
    __asm__ __volatile__("push %0\n\tpopf" : : "r"(eflags) : "cc");
}

} // namespace hal
