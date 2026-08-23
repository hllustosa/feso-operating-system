#ifndef _GDT
#define _GDT

#include "hal/tipos.hpp"
#include "memoria.h"

/*
 * Seletores de segmento da GDT montada em gdt.cpp: índice do descritor
 * deslocado 3 bits, com os 2 bits menos significativos indicando o RPL
 * (anel de privilégio requisitado).
 */
constexpr uint16_t SELETOR_ANEL0_CODIGO = 0x08; // índice 1, RPL 0
constexpr uint16_t SELETOR_ANEL0_DADOS = 0x10;  // índice 2, RPL 0
constexpr uint16_t SELETOR_ANEL1_CODIGO = 0x19; // índice 3, RPL 1
constexpr uint16_t SELETOR_ANEL1_DADOS = 0x21;  // índice 4, RPL 1
constexpr uint16_t SELETOR_ANEL3_CODIGO = 0x2B; // índice 5, RPL 3
constexpr uint16_t SELETOR_ANEL3_DADOS = 0x33;  // índice 6, RPL 3
constexpr uint16_t SELETOR_TSS = 0x38;          // índice 7, RPL 0

/**
 * Estrutura do TSS (task state segment) estrutura utilizada no troca de contexto via hardware.
 * Necessário para indicar qual é o ESP da pilha do kernel durante uma interrupção.
 */
struct TSS {
    uint16_t link;
    uint16_t link_h;
    uint32_t esp0;
    uint16_t ss0;
    uint16_t ss0_h;
    uint32_t esp1;
    uint16_t ss1;
    uint16_t ss1_h;
    uint32_t esp2;
    uint16_t ss2;
    uint16_t ss2_h;
    uint32_t cr3;
    uint32_t eip;
    uint32_t eflags;
    uint32_t eax;
    uint32_t ecx;
    uint32_t edx;
    uint32_t ebx;
    uint32_t esp;
    uint32_t ebp;
    uint32_t esi;
    uint32_t edi;
    uint16_t es;
    uint16_t es_h;
    uint16_t cs;
    uint16_t cs_h;
    uint16_t ss;
    uint16_t ss_h;
    uint16_t ds;
    uint16_t ds_h;
    uint16_t fs;
    uint16_t fs_h;
    uint16_t gs;
    uint16_t gs_h;
    uint16_t ldt;
    uint16_t ldt_h;
    uint16_t trap;
    uint16_t iomap;

} __attribute__((packed));

/**
 *Struct para definir um registro na GDT
 */
struct REGISTRO_GDT {
    uint16_t limite_low;
    uint16_t base_low;
    uint8_t base_meio;
    uint8_t accesso;
    uint8_t granularidade;
    uint8_t base_high;
} __attribute__((packed));

/**
 *Ponteiro para a GDT
 */
struct GDT_PTR {
    uint16_t limite;
    uint32_t base;

} __attribute__((packed));

/**
 *Declaração da Classe GDT (Global Descriptors Table) com vetor de 8 entradas
 */
class Gdt {
    TSS tss;
    REGISTRO_GDT registros[24];
    uint32_t qtd_registros;

  public:
    // Constantes para tidos de entradas na GDT
    static const uint8_t ANEL0_CODIGO = 0x9A;
    static const uint8_t ANEL0_DATA = 0x92;
    static const uint8_t ANEL1_CODIGO = 0xBA;
    static const uint8_t ANEL1_DATA = 0xB2;
    static const uint8_t ANEL3_CODIGO = 0xFA;
    static const uint8_t ANEL3_DATA = 0xF2;

    // Protótipos
    void inicializar(uint32_t bss);
    void adicionar_registro(uint32_t, uint32_t, uint32_t, uint8_t, uint8_t);
    void adicionar_tss(uint32_t);
    void alterar_tss_esp(uint32_t);
};

extern volatile Gdt gdt;
extern "C" void carregar_gdt();

#endif
