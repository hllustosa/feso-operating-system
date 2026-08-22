#include "idt.h"
#include "syscall.h"
#include "memoria.h"
#include "processo.h"
#include "smp.h"
#include "mensagem.h"
#include "util.h"

// Instância GLOBAL da IDT
Idt idt;

// ponteiro para a  IDT
volatile struct IDT_PTR idtp;

// declaração de interrupções (funções contidas no start.asm)
extern "C" void isr0();
extern "C" void isr1();
extern "C" void isr2();
extern "C" void isr3();
extern "C" void isr4();
extern "C" void isr5();
extern "C" void isr6();
extern "C" void isr7();
extern "C" void isr8();
extern "C" void isr9();
extern "C" void isr10();
extern "C" void isr11();
extern "C" void isr12();
extern "C" void isr13();
extern "C" void isr14();
extern "C" void isr15();
extern "C" void isr16();
extern "C" void isr17();
extern "C" void isr18();
extern "C" void isr19();
extern "C" void isr20();
extern "C" void isr21();
extern "C" void isr22();
extern "C" void isr23();
extern "C" void isr24();
extern "C" void isr25();
extern "C" void isr26();
extern "C" void isr27();
extern "C" void isr28();
extern "C" void isr29();
extern "C" void isr30();
extern "C" void isr31();

REGISTRO_IDT registros[256];

// Configura a IDT
void Idt::inicializar() {
    // Obtendo o endereço da IDT para que a função em assembly  possa carregar a IDT  */
    idtp.limite = (sizeof(struct REGISTRO_IDT) * 256) - 1;
    idtp.base = reinterpret_cast<uint32_t>(&registros);

    // Limpando a IDT, inicializando com zeros */
    memset(reinterpret_cast<uint8_t*>(registros), 0, sizeof(struct REGISTRO_IDT) * 256);

    // Chamar função em assembly para configurar IDT
    carregar_idt();

    // Instala ISRs (rotinas para tratamento de exceção)
    instalar_isrs();
}

// Adicionar funções é IDT
void Idt::adicionar_registro(uint8_t num, uint32_t base, uint16_t sel, uint8_t flags) {
    // Dividindo o endereço base da rotina de tratamento de interrupção
    registros[num].base_low = (base & 0xFFFF);
    registros[num].base_high = (base >> 16) & 0xFFFF;

    // Definindo qual segmento será usado pela ISR (rotina de tratamento de interrupção)
    registros[num].seg = sel;
    registros[num].sempre_zero = 0;
    registros[num].flags = flags;
}

// Instala as ISRs (interrupt server routines) para as exceções
void Idt::instalar_isrs() {
    adicionar_registro(0, reinterpret_cast<uint32_t>(isr0), 0x08, 0x8E);
    adicionar_registro(1, reinterpret_cast<uint32_t>(isr1), 0x08, 0x8E);
    adicionar_registro(2, reinterpret_cast<uint32_t>(isr2), 0x08, 0x8E);
    adicionar_registro(3, reinterpret_cast<uint32_t>(isr3), 0x08, 0x8E);
    adicionar_registro(4, reinterpret_cast<uint32_t>(isr4), 0x08, 0x8E);
    adicionar_registro(5, reinterpret_cast<uint32_t>(isr5), 0x08, 0x8E);
    adicionar_registro(6, reinterpret_cast<uint32_t>(isr6), 0x08, 0x8E);
    adicionar_registro(7, reinterpret_cast<uint32_t>(isr7), 0x08, 0x8E);
    adicionar_registro(8, reinterpret_cast<uint32_t>(isr8), 0x08, 0x8E);
    adicionar_registro(9, reinterpret_cast<uint32_t>(isr9), 0x08, 0x8E);
    adicionar_registro(10, reinterpret_cast<uint32_t>(isr10), 0x08, 0x8E);
    adicionar_registro(11, reinterpret_cast<uint32_t>(isr11), 0x08, 0x8E);
    adicionar_registro(12, reinterpret_cast<uint32_t>(isr12), 0x08, 0x8E);
    adicionar_registro(13, reinterpret_cast<uint32_t>(isr13), 0x08, 0x8E);
    adicionar_registro(14, reinterpret_cast<uint32_t>(isr14), 0x08, 0x8E);
    adicionar_registro(15, reinterpret_cast<uint32_t>(isr15), 0x08, 0x8E);
    adicionar_registro(16, reinterpret_cast<uint32_t>(isr16), 0x08, 0x8E);
    adicionar_registro(17, reinterpret_cast<uint32_t>(isr17), 0x08, 0x8E);
    adicionar_registro(18, reinterpret_cast<uint32_t>(isr18), 0x08, 0x8E);
    adicionar_registro(19, reinterpret_cast<uint32_t>(isr19), 0x08, 0x8E);
    adicionar_registro(20, reinterpret_cast<uint32_t>(isr20), 0x08, 0x8E);
    adicionar_registro(21, reinterpret_cast<uint32_t>(isr21), 0x08, 0x8E);
    adicionar_registro(22, reinterpret_cast<uint32_t>(isr22), 0x08, 0x8E);
    adicionar_registro(23, reinterpret_cast<uint32_t>(isr23), 0x08, 0x8E);
    adicionar_registro(24, reinterpret_cast<uint32_t>(isr24), 0x08, 0x8E);
    adicionar_registro(25, reinterpret_cast<uint32_t>(isr25), 0x08, 0x8E);
    adicionar_registro(26, reinterpret_cast<uint32_t>(isr26), 0x08, 0x8E);
    adicionar_registro(27, reinterpret_cast<uint32_t>(isr27), 0x08, 0x8E);
    adicionar_registro(28, reinterpret_cast<uint32_t>(isr28), 0x08, 0x8E);
    adicionar_registro(29, reinterpret_cast<uint32_t>(isr29), 0x08, 0x8E);
    adicionar_registro(30, reinterpret_cast<uint32_t>(isr30), 0x08, 0x8E);
    adicionar_registro(31, reinterpret_cast<uint32_t>(isr31), 0x08, 0x8E);
}

// Função chamada a partir da start.asm para tratamento das interrupções
extern "C" void tratar_exception(REGS* r) {
    down();

    if (r->int_no < 32) {
        // notificando exception ao escalonador
        escalonador.notificar_exception(r->int_no, r);

        // criando evento
        Evento evt;
        evt.num = KERNEL_PORTA_EXCEPTION;
        evt.param1 = escalonador.obter_pid_em_execucao();
        memcpy(evt.dados, (char*)r, sizeof(REGS));

        // notificando exceção
        char msg[100];
        memcpy(msg, (char*)&evt, sizeof(Evento));
        entregador.notificar_evento(msg, KERNEL_PORTA_EXCEPTION);
    }

    up();
}
