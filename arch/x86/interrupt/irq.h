#ifndef _IRQ
#define _IRQ

#include "hal/tipos.hpp"
#include "idt.h"

/**
 * Classe que contém funções para a instalação das IRQs.
 */
class Irq {
  public:
    // Protótipos
    Irq(void);
    void inicializar(Idt& idt);
    void remapear_irqs(void);
    void instalar_funcao(NUMERO_IRQ, void (*handler)(REGS* r));
    void desinstalar_funcao(NUMERO_IRQ);
};

extern Irq irq;

#endif
