#ifndef _IDT
#define _IDT

#include "hal/cpu_context.hpp"
#include "hal/tipos.hpp"

typedef hal::ContextoCpu REGS;

/**
 *Estrutura de uma entrada na IDT.
 */
struct REGISTRO_IDT {
    uint16_t base_low;
    uint16_t seg;        /*!<Segmento de memória do kernel.*/
    uint8_t sempre_zero; /*!<Valor deve ser sempre 0.*/
    uint8_t flags;       /*!<Valores do flag.*/
    uint16_t base_high;

} __attribute__((packed));

/**
 *Ponteiro para IDT.
 */
struct IDT_PTR {
    uint16_t limite;
    uint32_t base;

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
    void adicionar_registro(uint8_t, uint32_t, uint16_t, uint8_t);
    void inicializar();
    void instalar_isrs();
};

// Definido externamente em  start.asm
extern "C" void carregar_idt();

extern Idt idt;

#endif
