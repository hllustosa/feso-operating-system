#ifndef _MULTIPROC
#define _MULTIPROC

#include "hal/tipos.hpp"
#include "memoria.h"
#include "loader.h"
#include "avl.h"

/**
 * Estrutura utilizada no suporte a múltiplos processadores.
 */
struct MP_FLOAT_POINT {
    uint8_t assinatura[4]; /*!<assinatura "_MP_" */
    uint8_t* config_ptr;   /*!<Poteiro para a MP Configuration Table */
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
    uint8_t indice;       /*!<id do ioapic de destino */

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
    void inicializar_ioapic2();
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
