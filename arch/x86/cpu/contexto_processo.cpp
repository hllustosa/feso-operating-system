#include "hal/cpu.hpp"
#include "hal/cpu_context.hpp"
#include "hal/constants.hpp"
#include "hal/interrupt.hpp"
#include "gdt.h"
#include "irq.h"
#include "smp.h"

namespace hal {

uint32_t cpu_obter_id() {
    return static_cast<uint32_t>(multiproc.obter_apicid());
}

void contexto_definir_retorno(ContextoCpu* ctx, uint32_t valor) {
    ctx->eax = valor;
}

void contexto_preparar_thread(ContextoCpu* ctx, AnelPrivilegio anel, uint32_t eip, uint32_t esp,
                              uint32_t eflags) {
    uint16_t seletor_dados = SELETOR_ANEL3_DADOS;
    uint16_t seletor_codigo = SELETOR_ANEL3_CODIGO;
    uint32_t esp_final = esp;

    if (anel == AnelPrivilegio::Driver) {
        seletor_dados = SELETOR_ANEL1_DADOS;
        seletor_codigo = SELETOR_ANEL1_CODIGO;
    } else if (anel == AnelPrivilegio::Kernel) {
        seletor_dados = SELETOR_ANEL0_DADOS;
        seletor_codigo = SELETOR_ANEL0_CODIGO;
        esp_final = POS_INICIAL_KERNEL - 4;
    }

    ctx->eax = ctx->ebx = ctx->ecx = ctx->edx = 0;
    ctx->gs = ctx->es = ctx->fs = ctx->ds = ctx->ss = seletor_dados;
    ctx->cs = seletor_codigo;
    ctx->eflags = eflags;
    ctx->eip = eip;
    ctx->esp = esp_final;
    ctx->useresp = esp_final;
}

NUMERO_IRQ irq_de_contexto(const ContextoCpu* ctx) {
    return static_cast<NUMERO_IRQ>(ctx->int_no - VETOR_IDT_IRQ0);
}

void irq_instalar(NUMERO_IRQ irq_num, ManipuladorIrq handler) {
    irq.instalar_funcao(irq_num, handler);
}

} // namespace hal
