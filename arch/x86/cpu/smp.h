#ifndef _MULTIPROC
#define _MULTIPROC

#include "hal/tipos.hpp"
#include "memoria.h"
#include "loader.h"
#include "avl.h"

/*
 * Assinaturas ASCII das tabelas percorridas na detecção de múltiplos processadores.
 * Fontes: Intel MultiProcessor Specification 1.4 (MP) e ACPI Specification (RSDP/MADT).
 */
constexpr const char* ASSINATURA_RSDP = "RSD PTR";
constexpr const char* ASSINATURA_MADT = "APIC";
constexpr const char* ASSINATURA_MP_FLOAT_POINT = "_MP_";
constexpr const char* ASSINATURA_MP_CONFIG_TABLE = "PCMP";

/*
 * Local APIC (LAPIC). Os valores são deslocamentos em bytes a partir da base do LAPIC.
 * Fonte: Intel SDM Vol. 3A, capítulo "Advanced Programmable Interrupt Controller (APIC)".
 */
constexpr uint32_t LAPIC_ENDERECO_FISICO_PADRAO = 0xFEE00000;
constexpr uint32_t LAPIC_REG_ID = 0x020;
constexpr uint32_t LAPIC_REG_TPR = 0x080;                 /*!< Task Priority Register */
constexpr uint32_t LAPIC_REG_EOI = 0x0B0;                 /*!< End Of Interrupt */
constexpr uint32_t LAPIC_REG_LDR = 0x0D0;                 /*!< Logical Destination Register */
constexpr uint32_t LAPIC_REG_DFR = 0x0E0;                 /*!< Destination Format Register */
constexpr uint32_t LAPIC_REG_SPURIOUS = 0x0F0;            /*!< Spurious Interrupt Vector */
constexpr uint32_t LAPIC_REG_ICR_BAIXO = 0x300;           /*!< Interrupt Command, 31:0 */
constexpr uint32_t LAPIC_REG_ICR_ALTO = 0x310;            /*!< Interrupt Command, 63:32 */
constexpr uint32_t LAPIC_REG_LVT_TIMER = 0x320;
constexpr uint32_t LAPIC_REG_LVT_LINT0 = 0x350;
constexpr uint32_t LAPIC_REG_LVT_LINT1 = 0x360;
constexpr uint32_t LAPIC_REG_TIMER_CONTAGEM = 0x380;      /*!< Initial Count do timer */
constexpr uint32_t LAPIC_REG_TIMER_DIVISOR = 0x3E0;       /*!< Divide Configuration */

// Campos e valores gravados nos registradores do LAPIC.
constexpr uint32_t LAPIC_SPURIOUS_HABILITA_APIC = 0x100;  /*!< bit 8 do Spurious Vector */
constexpr uint32_t LAPIC_VETOR_SPURIOUS = 0xFF;
constexpr uint32_t LAPIC_VETOR_TIMER = 0x22;              /*!< vetor 34 da IDT */
constexpr uint32_t LAPIC_LVT_MASCARADO = 0x10000;         /*!< bit 16: entrada desabilitada */
constexpr uint32_t LAPIC_LVT_MODO_PERIODICO = 0x20000;    /*!< bit 17 do LVT do timer */
constexpr uint32_t LAPIC_TPR_ACEITA_TODAS = 0x00;
constexpr uint32_t LAPIC_EOI_ESCRITA = 0x00;              /*!< qualquer escrita encerra a IRQ */
constexpr uint32_t LAPIC_DFR_MODELO_FLAT = 0xFFFFFFFF;
constexpr uint32_t LAPIC_LDR_MASCARA_RESERVADA = 0x00FFFFFF;
constexpr uint32_t LAPIC_LDR_CPU_LOGICA_0 = 1;
constexpr uint32_t LAPIC_TIMER_DIVISOR_POR_16 = 0x03;
constexpr uint32_t LAPIC_TIMER_CONTAGEM_MAXIMA = 0xFFFFFFFF;
constexpr uint32_t LAPIC_TIMER_CONTAGEM_CALIBRACAO = 0xFFFFFF;
constexpr uint32_t LAPIC_ID_DESLOCAMENTO = 24;            /*!< id fica em 31:24 */
constexpr uint32_t LAPIC_ID_MASCARA = 0x0F;

/*
 * Interrupt Command Register: campos usados na sequência INIT/SIPI que acorda os APs.
 * Fonte: Intel SDM Vol. 3A, "Multiple-Processor Management".
 */
constexpr uint32_t ICR_DESLOCAMENTO_DESTINO = 24;
constexpr uint32_t ICR_ASSERT = 0x01u << 14;      /*!< level = assert */
constexpr uint32_t ICR_MODO_INIT = 0x05u << 8;    /*!< delivery mode INIT */
constexpr uint32_t ICR_MODO_STARTUP = 0x06u << 8; /*!< delivery mode Start-Up */
constexpr uint32_t ICR_DESLOCAMENTO_VETOR_SIPI = 12; /*!< vetor do SIPI = endereço / 4096 */

/*
 * IOAPIC. O acesso é indireto: escreve-se o índice do registrador em IOREGSEL e
 * lê/escreve o dado em IOWIN. Fonte: Intel 82093AA I/O APIC datasheet.
 */
constexpr uint32_t IOAPIC_ENDERECO_FISICO_PADRAO = 0xFEC00000;
constexpr uint32_t IOAPIC_INDICE_IOREGSEL = 0;    /*!< deslocamento 0x00 em uint32_t */
constexpr uint32_t IOAPIC_INDICE_IOWIN = 4;       /*!< deslocamento 0x10 em uint32_t */
constexpr uint32_t IOAPIC_MASCARA_REGISTRADOR = 0xFF;
constexpr uint32_t IOAPIC_REG_REDIRECIONAMENTO = 0x10; /*!< primeira entrada da tabela */
constexpr uint32_t IOAPIC_REGS_POR_ENTRADA = 2;   /*!< cada entrada ocupa 64 bits */
constexpr uint32_t IOAPIC_DESLOCAMENTO_PALAVRA_ALTA = 0x01;

// Campos da entrada da tabela de redirecionamento do IOAPIC.
constexpr uint32_t IOAPIC_DESLOCAMENTO_MASCARA = 16;
constexpr uint32_t IOAPIC_DESLOCAMENTO_TRIGGER = 15;
constexpr uint32_t IOAPIC_DESLOCAMENTO_POLARIDADE = 13;
constexpr uint32_t IOAPIC_DESLOCAMENTO_MODO_DESTINO = 11;
constexpr uint32_t IOAPIC_DESLOCAMENTO_MODO_ENTREGA = 8;
constexpr uint32_t IOAPIC_DESLOCAMENTO_DESTINO = 24;
constexpr uint32_t IOAPIC_ENTREGA_FIXED = 0x00;
constexpr uint32_t IOAPIC_ENTREGA_SMI = 0x02;
constexpr uint32_t IOAPIC_ENTREGA_NMI = 0x04;
constexpr uint32_t IOAPIC_DESTINO_MODO_FISICO = 0x00;
constexpr uint32_t IOAPIC_POLARIDADE_ATIVO_ALTO = 0x00;
constexpr uint32_t IOAPIC_POLARIDADE_ATIVO_BAIXO = 0x01;
constexpr uint32_t IOAPIC_TRIGGER_BORDA = 0x00;
constexpr uint32_t IOAPIC_TRIGGER_NIVEL = 0x01;
constexpr uint32_t IOAPIC_NAO_MASCARADO = 0x00;
constexpr uint32_t IOAPIC_CPU_DESTINO_PADRAO = 0x00;

/*
 * Tipos e flags das entradas da MP Configuration Table.
 * Fonte: Intel MultiProcessor Specification 1.4, capítulo 4.
 */
constexpr uint8_t MP_ENTRADA_PROCESSADOR = 0;
constexpr uint8_t MP_ENTRADA_IOAPIC = 2;
constexpr uint8_t MP_ENTRADA_INTERRUPCAO = 3;
constexpr size_t MP_TAM_ENTRADA_PROCESSADOR = 20;
constexpr size_t MP_TAM_ENTRADA_PADRAO = 8;

// Tipo da interrupção (campo tipo_interrupcao de MP_CONFIG_INTERRUPT).
constexpr uint8_t MP_INT_TIPO_INT = 0;
constexpr uint8_t MP_INT_TIPO_NMI = 1;
constexpr uint8_t MP_INT_TIPO_SMI = 2;
constexpr uint8_t MP_INT_TIPO_EXTINT = 3;

// Flags da interrupção: bits 1:0 dão a polaridade (PO) e bits 3:2 o disparo (EL).
constexpr uint8_t MP_INT_MASCARA_POLARIDADE = 0x03;
constexpr uint8_t MP_INT_MASCARA_TRIGGER = 0x0C;
constexpr uint8_t MP_INT_PO_CONFORME_BARRAMENTO = 0;
constexpr uint8_t MP_INT_PO_ATIVO_ALTO = 1;
constexpr uint8_t MP_INT_PO_RESERVADO = 2;
constexpr uint8_t MP_INT_PO_ATIVO_BAIXO = 3;
constexpr uint8_t MP_INT_EL_CONFORME_BARRAMENTO = 0;
constexpr uint8_t MP_INT_EL_BORDA = 1;
constexpr uint8_t MP_INT_EL_RESERVADO = 2;
constexpr uint8_t MP_INT_EL_NIVEL = 3;

/*
 * Tipos das entradas da MADT (tabela APIC do ACPI) e flags do LAPIC descrito nela.
 * Fonte: ACPI Specification, "Multiple APIC Description Table".
 */
constexpr uint8_t MADT_TIPO_LAPIC = 0;
constexpr uint8_t MADT_TIPO_IOAPIC = 1;
constexpr uint8_t MADT_TIPO_OVERRIDE_IRQ = 2;
constexpr uint32_t ACPI_LAPIC_FLAG_HABILITADO = 0x01;

// Bits do campo cpu_enable_bsp de MP_CONFIG_TABLE_PROC.
constexpr int16_t BIT_CPU_HABILITADA = 0;
constexpr int16_t BIT_CPU_BSP = 1;

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct MP_FLOAT_POINT {
    uint8_t assinatura[4]; /*!<assinatura "_MP_" */
    uint8_t* config_ptr;   /*!<Ponteiro para a MP Configuration Table */
    uint8_t tam;           /*!<tamanho da estrutura */
    uint8_t versao;        /*!<versão da especificação */
    uint8_t checksum;
    uint8_t mp_feat1;      /*!<flags de características */
    uint8_t mp_feat2;      /*!<flags de características */
    uint8_t mp_feat3_5[3]; /*!<flags de características */

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct MP_CONFIG_TABLE {
    uint8_t assinatura[4]; /*!< assinatura "PCMP" */
    uint16_t tam;          /*!< tamanho da tabela base */
    uint8_t spec_rev;      /*!< versão */
    uint8_t checksum;
    uint8_t oemid[8];       /*!<string com id do fabricante	*/
    uint8_t productid[12];  /*!<string com id do produto */
    uint32_t* oem_table_ptr;  /*!<ponteiro para oem table */
    uint16_t oem_table_tam; /*!<tamanho da oem table */
    uint16_t qtd_itens;     /*!<Quantidade de itens na MP Config Table */
    uint32_t lapic_add;       /*!<Endereço físico do local do LAPIC */
    uint16_t xtable_tam;    /*!<Tamanho da Extended Table */
    uint16_t xtable_checksum;

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct MP_CONFIG_TABLE_PROC {
    uint8_t tipo;     /*!<entrada da MP_CONFIG_TABLE referente a um processador (valor 0) */
    uint8_t lapicid;  /*!<id do Local APIC */
    uint8_t lapicver; /*!<versão do LAPIC */
    uint8_t cpu_enable_bsp; /*!<Bit 0 indica se a CPU está habilitada, e o 1 se é o bootstrap
                                     processor */
    uint8_t cpu_assinatura[4]; /*!<Assinatura da CPU */
    uint8_t cpu_flags[4];      /*!<Flags da CPU*/

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct MP_CONFIG_TABLE_IOAPIC {
    uint8_t tipo;      /*!<entrada da MPConfig Table referente a um processador (valor 0) */
    uint8_t iopicid;   /*!<Id do IOAPIC */
    uint8_t ioapicver; /*!<versão do IOAPIC */
    uint8_t iopaic_enable; /*!<Bit 7 indica se IO apic está habilitado */
    uint32_t ioapic_add;     /*!<Endereço físico da localização do IO APIC */

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct MP_CONFIG_INTERRUPT {
    uint8_t tipo; /*!<entrada da MPConfig Table referente a uma interrupt (valor 3) */
    uint8_t tipo_interrupcao; /*!<tipo da interrupcao */
    uint8_t flag[2];          /*!<flags */
    uint8_t source_bus;       /*!<barramento de origem */
    uint8_t source_bus_irq;
    uint8_t idioapicdest; /*!<id do ioapic de destino */
    uint8_t indice;       /*!<índice da entrada de redirecionamento no IOAPIC de destino */

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct RSDP {
    uint8_t assinatura[8];
    uint8_t checksum;
    uint8_t oemid[6];
    uint8_t revisao;
    uint32_t rsdt_end;

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct RSDT_HEADER {
    uint8_t assinatura[4];
    uint32_t tam;
    uint8_t revisao;
    uint8_t checksum;
    uint8_t oemid[6];
    uint8_t oemtableid[8];
    uint32_t oemrevisao;
    uint32_t criadorid;
    uint32_t criadorrevisao;

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct RSDT {
    RSDT_HEADER cabecalho;
    uint32_t conteudo[200];

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct MADT_ENTRY {
    uint8_t type;
    uint8_t size;

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct MADT_HEADER {
    RSDT_HEADER header;
    uint32_t lapic_end;
    uint32_t flags;

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct MADT {
    MADT_HEADER header;
    uint32_t* content;

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct ACPI_LAPIC {
    MADT_ENTRY cabecalho;
    uint8_t idprocessador; /*!<ID do processador.*/
    uint8_t apicid;        /*!<ID do APIC.*/
    uint32_t flags;          /*!<Bit zero indica se o processador está reservado.*/

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct ACPI_IOAPIC {
    MADT_ENTRY cabecalho;
    uint8_t ioapicid;  /*!<ID do I/O apic.*/
    uint8_t reservado; /*!<Reservado.*/
    uint32_t ioapic_end; /*!<Endereço do I/O apic.*/
    uint32_t gsib;       /*!<Número da primeira interrupção.*/

} __attribute__((packed));

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct ACPI_INTERRUPT_SOURCE {
    MADT_ENTRY cabecalho;
    uint8_t bus;
    uint8_t origem;
    uint32_t gsi;
    uint8_t flags[2];

} __attribute__((packed));

/**
 *Esta classe é responsável por detectar e inicializar múltiplos processadores.
 */
class Multiproc {
    Lista<MP_CONFIG_TABLE_IOAPIC> ioapics;
    Lista<MP_CONFIG_TABLE_PROC> processadores;
    Lista<MP_CONFIG_INTERRUPT> interrupcoes;
    Arvore<int32_t> apics;

    int32_t multiproc_habilitado;
    uint32_t apic;
    uint32_t ioapic;
    uint32_t entrada;

  public:
    volatile int32_t processadores_iniciados;

    void inicializar();
    void inicializar_ioapic();
    void habilitar_apic();
    void habilitar_apic_timer();
    void analisar_madt(uint32_t* end);
    void carregar_codigo_trampolim(char* imagem);
    void analisar_MPConfigTable(char* ptr);
    void escrever_reg_apic(uint32_t reg, uint32_t dado);
    void escrever_reg_ioapic(uint32_t reg, uint32_t dado);
    void enviar_eoi_apic();
    int32_t buscar_floating_point_struc(MP_FLOAT_POINT* mpfloatpoint);
    int32_t buscar_rsdt();
    int32_t obter_apicid();
    uint32_t ler_reg_apic(uint32_t reg);
    uint32_t ler_reg_ioapic(uint32_t reg);
};

extern volatile Multiproc multiproc;
extern "C" volatile int32_t test_and_set(int32_t novo_valor, int32_t* ptr);
void trampolim();
void down();
void up();

#endif
