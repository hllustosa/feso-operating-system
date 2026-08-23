#include "memoria.h"
#include "processo.h"
#include "mensagem.h"
#include "virtual_fs.h"
#include "testes.h"
#include "grub_modulos.hpp"
#include "hal/boot_info.hpp"
#include "hal/cpu.hpp"
#include "hal/interrupt.hpp"

using hal::boot_info;
using hal::InformacaoBoot;

int32_t kmain(int32_t argc, char** argv) {
    const InformacaoBoot& info = boot_info(argc, argv);
    mem_fisica.inicializar(info);
    mem_virtual.inicializar();
    hal::inicializar_cpu(info);
    hal::inicializar_interrupcoes();
    mem_virtual.inicializar_heap_kernel();
    entregador.inicializar();
    virtual_fs.inicializar();
    escalonador.inicializar();

    inicializar_modulos_boot(info);

#ifdef FESO_TESTES_BOOT
    testes.inicializar();
#endif

    escalonador.ativar();
    hal::cpu_inicializar_smp();
    hal::cpu_habilitar_interrupcoes();
    hal::cpu_entrar_ocioso();
    return 0;
}
