#include "gdt.h"
#include "idt.h"
#include "irq.h"
#include "Syscall.h"
#include "Memoria.h"
#include "Processo.h"
#include "Mensagem.h"
#include "Loader.h"
#include "Util.h"
#include "Vfs.h"
#include "Testes.h"
#include "smp.h"
#include "grub_modulos.hpp"
#include "hal/interrupt.hpp"
#include "arch/x86/boot/multiboot.hpp"

int main(MULTIBOOT_INFO* mbd, int end_fim_kernel, int bss) {
    mem_fisica.inicializar(mbd, end_fim_kernel);
    mem_virtual.inicializar();

    gdt.inicializar(bss);
    mem_virtual.remover_entrada_inicial();

    idt.inicializar();
    irq.inicializar(idt);
    syscall.inicializar(idt);

    entregador.inicializar(irq);
    vfs.inicializar();
    escalonador.inicializar();

    inicializar_modulos_grub(mbd);

#ifdef FESO_DEBUG_BOOT
    {
        dbg('Q');
        dbg(static_cast<char>('0' + (escalonador.threads_prontas.tamanho() % 10)));
        dbg(static_cast<char>('0' + (escalonador.drivers_prontos.tamanho() % 10)));
    }
#endif

#ifdef FESO_TESTES_BOOT
    testes.inicializar();
#endif

    escalonador.escalonamento_ativo = 1;
    multiproc.inicializar();

    hal::cpu_habilitar_interrupcoes();

    for (;;) {
    }
}
