#ifndef _IRQ
#define _IRQ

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
    void instalar_funcao(int, void (*handler)(REGS* r));
    void desinstalar_funcao(int);
};

extern Irq irq;

#endif