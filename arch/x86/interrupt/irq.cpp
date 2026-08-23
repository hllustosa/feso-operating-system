#include "irq.h"
#include "idt.h"
#include "mensagem.h"
#include "smp.h"
#include "util.h"

// Funções IRQ externas, definidas em start.asm
extern "C" void irq0();
extern "C" void irq1();
extern "C" void irq2();
extern "C" void irq3();
extern "C" void irq4();
extern "C" void irq5();
extern "C" void irq6();
extern "C" void irq7();
extern "C" void irq8();
extern "C" void irq9();
extern "C" void irq10();
extern "C" void irq11();
extern "C" void irq12();
extern "C" void irq13();
extern "C" void irq14();
extern "C" void irq15();
extern "C" void irq_spu();

namespace {

// Seletor do segmento de código do kernel (2ª entrada da GDT).
constexpr uint16_t SELETOR_CODIGO_KERNEL = 0x08;

// Flags de uma entrada da IDT: presente, gate de interrupção de 32 bits e nível de privilégio.
constexpr uint8_t IDT_GATE_INTERRUPCAO_ANEL0 = 0x8E;
constexpr uint8_t IDT_GATE_INTERRUPCAO_ANEL3 = 0xEE;

// Faixa de vetores da IDT que sobra depois das IRQs e recebe o tratador de spurious.
constexpr uint32_t PRIMEIRO_VETOR_LIVRE = 48;
constexpr uint32_t TOTAL_VETORES_IDT = 256;

} // namespace

// Instância da classe irq
Irq irq;

// array de ponteiros para funções, armazenam o endereço das funções de tratamento para IRQ
void* funcoes[QTD_IRQS];

// Construtor que inicializa vetor de ponteiros
Irq::Irq(void) {
    memset(reinterpret_cast<uint8_t*>(funcoes), 0, sizeof(funcoes));
}

// Inicializano IRQS
void Irq::inicializar(Idt& idt) {
    remapear_irqs();

    idt.adicionar_registro(VETOR_IDT_IRQ0 + 0, reinterpret_cast<uint32_t>(irq0),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ0 + 1, reinterpret_cast<uint32_t>(irq1),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ0 + 2, reinterpret_cast<uint32_t>(irq2),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ0 + 3, reinterpret_cast<uint32_t>(irq3),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ0 + 4, reinterpret_cast<uint32_t>(irq4),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ0 + 5, reinterpret_cast<uint32_t>(irq5),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ0 + 6, reinterpret_cast<uint32_t>(irq6),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ0 + 7, reinterpret_cast<uint32_t>(irq7),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ8 + 0, reinterpret_cast<uint32_t>(irq8),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ8 + 1, reinterpret_cast<uint32_t>(irq9),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ8 + 2, reinterpret_cast<uint32_t>(irq10),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ8 + 3, reinterpret_cast<uint32_t>(irq11),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ8 + 4, reinterpret_cast<uint32_t>(irq12),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ8 + 5, reinterpret_cast<uint32_t>(irq13),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ8 + 6, reinterpret_cast<uint32_t>(irq14),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL0);
    idt.adicionar_registro(VETOR_IDT_IRQ8 + 7, reinterpret_cast<uint32_t>(irq15),
                           SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL3);

    for (uint32_t i = PRIMEIRO_VETOR_LIVRE; i < TOTAL_VETORES_IDT; i++)
        idt.adicionar_registro(static_cast<uint8_t>(i), reinterpret_cast<uint32_t>(irq_spu),
                               SELETOR_CODIGO_KERNEL, IDT_GATE_INTERRUPCAO_ANEL3);
}

// Instala um nova rotina de tratamento de interrupção para o IRQ especificado
void Irq::instalar_funcao(NUMERO_IRQ irq, hal::ManipuladorIrq funcao) {
    funcoes[irq] = reinterpret_cast<void*>(funcao);
}

// Remove a função de tratamento para o IRQ especificado
void Irq::desinstalar_funcao(NUMERO_IRQ irq) {
    funcoes[irq] = 0;
}

void Irq::remapear_irqs() {
    // Por padrão, as IRQs 0 a 7 chegam nas entradas 8 a 15 da IDT. O problema é que, em modo
    // protegido, as entradas 0 a 31 da IDT são reservadas para as exceções da CPU. Sem o
    // remapeamento, cada IRQ0 apareceria como uma Double Fault Exception que nunca ocorreu.
    // Por isso enviamos comandos ao PIC (Programmable Interrupt Controller) para mover as
    // IRQs 0 a 15 para as entradas 32 a 47 da IDT.

    outportb(PIC_PRIMARIO_COMANDO, PIC_ICW1_INICIAR);
    outportb(PIC_SECUNDARIO_COMANDO, PIC_ICW1_INICIAR);
    outportb(PIC_PRIMARIO_DADOS, VETOR_IDT_IRQ0);
    outportb(PIC_SECUNDARIO_DADOS, VETOR_IDT_IRQ8);
    outportb(PIC_PRIMARIO_DADOS, PIC_ICW3_PRIMARIO_IRQ2);
    outportb(PIC_SECUNDARIO_DADOS, PIC_ICW3_SECUNDARIO_ID);
    outportb(PIC_PRIMARIO_DADOS, PIC_ICW4_MODO_8086);
    outportb(PIC_SECUNDARIO_DADOS, PIC_ICW4_MODO_8086);
    outportb(PIC_PRIMARIO_DADOS, PIC_MASCARA_NENHUMA);
    outportb(PIC_SECUNDARIO_DADOS, PIC_MASCARA_NENHUMA);
}

// função que executa o tratamendo da IRQ
extern "C" void tratar_irq(REGS* r) {
    down();

    // Criando um ponteiro para uma função em branco
    hal::ManipuladorIrq funcao =
        reinterpret_cast<hal::ManipuladorIrq>(funcoes[r->int_no - VETOR_IDT_IRQ0]);

    uint32_t int_no = r->int_no;

    // Verifica se existe uma função de tratamento personalizada para a IRQ
    if (funcao) {
        funcao(r);
    }

    // Envia o sinal de fim de interrupção ao PIC secundário quando o vetor é 40 ou maior,
    // porque o PIC secundário trata as IRQs 8 a 15, mapeadas nesses vetores da IDT.
    // Nota: o PIC secundário está ligado na IRQ2 do primário, então toda IRQ de 8 a 15
    // dispara a IRQ2 ao mesmo tempo.
    if (int_no >= VETOR_IDT_IRQ8) {
        outportb(PIC_SECUNDARIO_COMANDO, PIC_FIM_DA_INTERRUPCAO);
    }

    // Notifica o PIC do final do tratamento do IRQ
    outportb(PIC_PRIMARIO_COMANDO, PIC_FIM_DA_INTERRUPCAO);

    // notifica o apic
    multiproc.enviar_eoi_apic();

    up();
}
