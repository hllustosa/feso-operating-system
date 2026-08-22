#ifndef _IDT
#define _IDT

#include "hal/cpu_context.hpp"
typedef hal::ContextoCpu REGS;

/**
 *Estrutura de uma entrada na IDT.
 */
struct REGISTRO_IDT {
    unsigned short base_low;
    unsigned short seg;        /*!<Segmento de memória do kernel.*/
    unsigned char sempre_zero; /*!<Valor deve ser sempre 0.*/
    unsigned char flags;       /*!<Valores do flag.*/
    unsigned short base_high;

} __attribute__((packed));

/**
 *Ponteiro para IDT.
 */
struct IDT_PTR {
    unsigned short limite;
    unsigned int base;

} __attribute__((packed));

/**
 *Struct que representa o estado na pilha, quando a função de tratamento de interrupções e exceções
 *é chamada.
 */

/**
 *Classe para a criação da Interrupt Descriptors Table.
 */
class Idt {
  public:
    // Prótotipos
    void adicionar_registro(unsigned char, unsigned long, unsigned short, unsigned char);
    void inicializar();
    void instalar_isrs();
};

// Definido externamente em  start.asm
extern "C" void carregar_idt();

extern Idt idt;

#endif
