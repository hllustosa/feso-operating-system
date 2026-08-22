#include "gdt.h"
#include "idt.h"
#include "irq.h"
#include "syscall.h"
#include "memoria.h"
#include "processo.h"
#include "mensagem.h"
#include "loader.h"
#include "util.h"
#include "vfs.h"
#include "testes.h"
#include "smp.h"
#include "grub_modulos.hpp"
#include "hal/interrupt.hpp"
#include "arch/x86/boot/multiboot.hpp"

int32_t main(MULTIBOOT_INFO* mbd, int32_t end_fim_kernel, int32_t bss) {
    mem_fisica.inicializar(mbd, end_fim_kernel);
    mem_virtual.inicializar();

    gdt.inicializar(static_cast<uint32_t>(bss));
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
