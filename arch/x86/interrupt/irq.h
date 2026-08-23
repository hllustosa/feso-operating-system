#ifndef _IRQ
#define _IRQ

#include "hal/interrupt.hpp"
#include "hal/tipos.hpp"
#include "idt.h"

/*
 * As IRQs do PIC são remapeadas para os vetores 32 a 47 da IDT, porque os vetores
 * 0 a 31 são reservados para as exceções da CPU em modo protegido.
 */
using hal::QTD_IRQS;
constexpr uint8_t VETOR_IDT_IRQ0 = 32;
constexpr uint8_t VETOR_IDT_IRQ8 = VETOR_IDT_IRQ0 + 8;

/*
 * Portas e palavras de comando do PIC 8259A. O PIC secundário atende as IRQs 8 a 15
 * e está encadeado na IRQ2 do primário.
 */
constexpr uint16_t PIC_PRIMARIO_COMANDO = 0x20;
constexpr uint16_t PIC_PRIMARIO_DADOS = 0x21;
constexpr uint16_t PIC_SECUNDARIO_COMANDO = 0xA0;
constexpr uint16_t PIC_SECUNDARIO_DADOS = 0xA1;
constexpr uint8_t PIC_ICW1_INICIAR = 0x11;         /*!< inicialização em cascata, espera ICW4 */
constexpr uint8_t PIC_ICW3_PRIMARIO_IRQ2 = 0x04;   /*!< escravo ligado na linha 2 */
constexpr uint8_t PIC_ICW3_SECUNDARIO_ID = 0x02;   /*!< identidade do escravo na cascata */
constexpr uint8_t PIC_ICW4_MODO_8086 = 0x01;
constexpr uint8_t PIC_MASCARA_NENHUMA = 0x00;
constexpr uint8_t PIC_MASCARA_TODAS = 0xFF;
constexpr uint8_t PIC_FIM_DA_INTERRUPCAO = 0x20;   /*!< comando EOI */

/**
 * Classe que contém funções para a instalação das IRQs.
 */
class Irq {
  public:
    // Protótipos
    Irq(void);
    void inicializar(Idt& idt);
    void remapear_irqs(void);
    void instalar_funcao(NUMERO_IRQ, hal::ManipuladorIrq handler);
    void desinstalar_funcao(NUMERO_IRQ);
};

extern Irq irq;

#endif
