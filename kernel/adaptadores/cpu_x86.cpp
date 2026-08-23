#include "hal/cpu.hpp"
#include "gdt.h"
#include "idt.h"
#include "irq.h"
#include "syscall.h"
#include "smp.h"

namespace hal {

void inicializar_cpu(const InformacaoBoot& info) {
    gdt.inicializar(info.endereco_pilha);
}

void inicializar_interrupcoes() {
    idt.inicializar();
    irq.inicializar(idt);
    syscall.inicializar(idt);
}

void cpu_inicializar_smp() {
    multiproc.inicializar();
}

} // namespace hal
