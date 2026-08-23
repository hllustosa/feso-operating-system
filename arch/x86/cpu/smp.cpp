#include "smp.h"
#include "processo.h"
#include "memoria.h"
#include "util.h"
#include "virtual_fs.h"
#include "idt.h"
#include "gdt.h"
#include "irq.h"
#include "hal/mm.hpp"

namespace {

// Deslocamentos, a partir da base virtual do kernel, das páginas usadas para mapear
// os registradores do LAPIC e do IOAPIC.
constexpr uint32_t DESLOCAMENTO_VIRTUAL_LAPIC = 0x4B000;
constexpr uint32_t DESLOCAMENTO_VIRTUAL_IOAPIC = 0x4C000;

/*
 * Área física combinada com o código trampolim: o BSP publica nela o endereço do page
 * directory e o ponto de entrada em C que cada processador secundário (AP) deve usar.
 */
constexpr uint32_t END_FISICO_SALTO_AP = 0x7D000;
constexpr uint32_t END_FISICO_PDIR_AP = 0x7D008;

// Pilha de cada AP e deslocamento aplicado por AP na pilha inicial do trampolim.
constexpr size_t TAM_PILHA_AP = hal::MM_TAM_PAGINA;
constexpr uint32_t TAM_PILHA_INICIAL_POR_AP = 512;

// Primeiro seletor de TSS na GDT (7ª entrada) e tamanho de um descritor da GDT.
constexpr uint32_t SELETOR_PRIMEIRA_TSS = 0x38;
constexpr uint32_t TAM_DESCRITOR_GDT = 0x08;

constexpr uint32_t EFLAGS_IOPL_ANEL1 = 0x1000;

// Atraso ativo entre os IPIs e quantidade de SIPIs enviados a cada AP.
constexpr int32_t ITERACOES_ATRASO_IPI = 1000000;
constexpr int32_t QTD_ENVIOS_SIPI = 1;

/*
 * Regiões varridas em busca das assinaturas do RSDP e da MP Floating Pointer Structure:
 * o último KB da memória base convencional e a ROM da BIOS. Ambas as estruturas ficam
 * sempre alinhadas em 16 bytes.
 */
constexpr uint32_t BUSCA_MEMORIA_BASE_INICIO = 639 * 1024;
constexpr uint32_t BUSCA_MEMORIA_BASE_FIM = 640 * 1024;
constexpr uint32_t BUSCA_ROM_RSDP_INICIO = 0x000E0000;
constexpr uint32_t BUSCA_ROM_RSDP_FIM = 0x000FFFFF;
constexpr uint32_t BUSCA_ROM_MP_INICIO = 0x000F0000;
constexpr uint32_t BUSCA_ROM_MP_FIM = 0x000FFFFF;
constexpr uint32_t ALINHAMENTO_ASSINATURA = 16;
constexpr int32_t QTD_REGIOES_BUSCA = 2;

// Portas e comandos do PIT (canal 2), usados para calibrar o timer do LAPIC.
constexpr uint16_t PORTA_TECLADO_DADOS = 0x60;
constexpr uint16_t PORTA_CONTROLE_SISTEMA_B = 0x61;
constexpr uint16_t PIT_PORTA_CANAL2 = 0x42;
constexpr uint16_t PIT_PORTA_COMANDO = 0x43;
constexpr uint8_t PIT_CMD_CANAL2_ONESHOT = 0xB2;
constexpr uint8_t PIT_CONTAGEM_BAIXA = 0x9B; /*!< contagem 0x2E9B, cerca de 10 ms */
constexpr uint8_t PIT_CONTAGEM_ALTA = 0x2E;
constexpr uint8_t CTRL_B_ALTOFALANTE_DESLIGADO = 0xFD;
constexpr uint8_t CTRL_B_LIMPAR_GATE = 0xFE;
constexpr uint8_t CTRL_B_GATE_CANAL2 = 0x01;
constexpr uint8_t CTRL_B_SAIDA_CANAL2 = 0x20;

// A contagem carregada no PIT vale 1/100 de segundo; o timer do LAPIC roda dividido por 16.
constexpr uint32_t PIT_JANELAS_POR_SEGUNDO = 100;
constexpr uint32_t DIVISOR_TIMER_LAPIC = 16;

// Arquivos usados para registrar o resultado da detecção de múltiplos processadores.
constexpr char MODO_ABRIR_APENDICE = 'a';
constexpr const char* CAMINHO_LOG_MP_INFO = "/dev/mpinfo";
constexpr const char* CAMINHO_LOG_IOAPIC = "/dev/ioapic.txt";
constexpr const char* CAMINHO_LOG_ACPI = "/dev/acpi";
constexpr const char* CAMINHO_LOG_MADT = "/dev/madt";
constexpr const char* CAMINHO_LOG_MP = "/dev/mp";
constexpr const char* CAMINHO_LOG_LAPIC_TIMER = "/dev/lapict";

// Bases de conversão numérica e quantidade de caracteres gravada em cada campo do log.
constexpr int32_t BASE_DECIMAL = 10;
constexpr int32_t BASE_HEXADECIMAL = 16;
constexpr uint32_t LOG_TAM_ASSINATURA = 4;
constexpr uint32_t LOG_TAM_ID = 3;
constexpr uint32_t LOG_TAM_TIPO = 5;
constexpr uint32_t LOG_TAM_NUMERO = 10;
constexpr uint32_t LOG_TAM_ENDERECO = 30;
constexpr uint32_t LOG_TAM_CAMPO = 32;

/*
 * Compara a memória apontada por dados com uma assinatura ASCII terminada em '\0'
 * (por exemplo "_MP_"). Retorna verdadeiro quando todos os caracteres conferem.
 */
bool assinatura_confere(const char* dados, const char* assinatura) {
    for (size_t i = 0; assinatura[i] != '\0'; i++) {
        if (dados[i] != assinatura[i]) {
            return false;
        }
    }

    return true;
}

/*
 * Espera ativa entre os IPIs enviados a um AP. A especificação MP exige um intervalo
 * entre o INIT e o SIPI para que o processador de destino conclua o reset.
 */
void atraso_entre_ipis() {
    for (int32_t iteracao = 0; iteracao < ITERACOES_ATRASO_IPI; iteracao++) {
        ;
    }
}

} // namespace

Multiproc multiproc;
volatile int32_t mutex = 0;

//========================================================================================================================
// Mutex

void down() {
    _down(&mutex);
}

void up() {
    mutex = 0;
}

//========================================================================================================================
// Multiproc
void Multiproc::inicializar() {
    DESCRITOR descritor_log;
    uint32_t registro_icr;
    int32_t processadores_antes;
    mutex = 0;

    // configurando variável para multiprocessamento
    multiproc_habilitado = 0;

    // configurando variável para controle de processadores iniciados
    processadores_iniciados = 1;

    // Buscando a tabela APIC dentro das estruturas ACPI.
    // A presença dela indica que existem múltiplos processadores.
    if (buscar_rsdt()) {
        multiproc_habilitado = 1;

        // alocando memória virtual para o apic
        apic = POS_INICIAL_KERNEL + DESLOCAMENTO_VIRTUAL_LAPIC;

        // mapeando a memória física do APIC na memória virtual
        mem_virtual.mapear_pagina(LAPIC_ENDERECO_FISICO_PADRAO, apic, hal::MM_FLAGS_KERNEL);

        // habilitando apic do processador (BSP)
        habilitar_apic();

        // colocando o endereço da pagedirectory para acesso em outros processadores
        uint32_t* ptr_pdir = (END_FISICO_PDIR_AP + POS_INICIAL_KERNEL);
        *ptr_pdir = mem_virtual.obter_espaco();

        // colocando endereço do código trampolim
        uint32_t* ptr_jmp = (END_FISICO_SALTO_AP + POS_INICIAL_KERNEL);
        *ptr_jmp = (trampolim - POS_INICIAL_KERNEL);

        // verificando se algum ioapic foi detectado
        if (ioapics.tamanho() > 0) {
            // alocando memória virtual para o ioapic
            ioapic = POS_INICIAL_KERNEL + DESLOCAMENTO_VIRTUAL_IOAPIC;

            // mapeando a memória física do IOAPIC na memória virtual
            mem_virtual.mapear_pagina(IOAPIC_ENDERECO_FISICO_PADRAO, ioapic, hal::MM_FLAGS_KERNEL);

            // habilitando e inicializando ioapic
            inicializar_ioapic();
        }

        // adicionando uma TSS para cada processador
        for (int32_t i = 1; i < processadores.tamanho(); i++) {
            uint32_t pilha = (uint32_t)kmalloc(TAM_PILHA_AP);
            gdt.adicionar_tss(pilha + TAM_PILHA_AP - sizeof(uint32_t));
        }

        // Escrevendo dados sobre os processador
        virtual_fs.abrir(CAMINHO_LOG_MP_INFO, MODO_ABRIR_APENDICE, &descritor_log);

        for (int32_t i = 0; i < processadores.tamanho(); i++) {
            // salva a quantidade de processadores iniciados até o momento
            processadores_antes = processadores_iniciados;

            virtual_fs.escrever(descritor_log, "id lapic: ", strlen("id lapic: "));
            virtual_fs.escrever(descritor_log, itoa(processadores[i].lapicid, BASE_DECIMAL),
                                LOG_TAM_ID);
            virtual_fs.escrever(descritor_log, "\n", 1);

            virtual_fs.escrever(descritor_log, "cpu habilitada : ", strlen("cpu habilitada : "));
            virtual_fs.escrever(
                descritor_log,
                itoa(obter_estado_bit(processadores[i].cpu_enable_bsp, BIT_CPU_HABILITADA),
                     BASE_DECIMAL),
                LOG_TAM_ID);
            virtual_fs.escrever(descritor_log, "\n", 1);

            // verificando se a CPU está habilitada e não é a BSP
            if (obter_estado_bit(processadores[i].cpu_enable_bsp, BIT_CPU_HABILITADA) &&
                obter_apicid() != processadores[i].lapicid) {
                // enviar INIT IPI para o processador
                registro_icr = processadores[i].lapicid << ICR_DESLOCAMENTO_DESTINO;
                escrever_reg_apic(LAPIC_REG_ICR_ALTO, registro_icr);

                registro_icr = ICR_ASSERT | ICR_MODO_INIT;
                escrever_reg_apic(LAPIC_REG_ICR_BAIXO, registro_icr);

                atraso_entre_ipis();

                // enviar sequência SIPI para um processador
                for (int32_t envio = 0; envio < QTD_ENVIOS_SIPI; envio++) {
                    // enviando para o apic id do processador
                    registro_icr = processadores[i].lapicid << ICR_DESLOCAMENTO_DESTINO;
                    escrever_reg_apic(LAPIC_REG_ICR_ALTO, registro_icr);

                    // enviando ponto de entrada
                    registro_icr =
                        ICR_ASSERT | ICR_MODO_STARTUP | (entrada >> ICR_DESLOCAMENTO_VETOR_SIPI);
                    escrever_reg_apic(LAPIC_REG_ICR_BAIXO, registro_icr);

                    atraso_entre_ipis();
                }

                // espera que um novo processador seja iniciado
                while (processadores_antes == processadores_iniciados) {
                    ;
                }

            } // fim do if

        } // fim do for

        virtual_fs.escrever(descritor_log, "ioapic id : ", strlen("ioapic id : "));
        virtual_fs.escrever(descritor_log, itoa(ioapics[0].iopicid, BASE_HEXADECIMAL), LOG_TAM_ID);
        virtual_fs.escrever(descritor_log, "\n", 1);

        virtual_fs.escrever(descritor_log, "ioapic habilitado: ", strlen("ioapic habilitado: "));
        virtual_fs.escrever(descritor_log, itoa(ioapics[0].iopaic_enable, BASE_HEXADECIMAL),
                            LOG_TAM_ID);
        virtual_fs.escrever(descritor_log, "\n", 1);

        virtual_fs.escrever(descritor_log, "endereco ", strlen("endereco "));
        virtual_fs.escrever(descritor_log, itoa(ioapics[0].ioapic_add, BASE_DECIMAL),
                            LOG_TAM_CAMPO);
        virtual_fs.escrever(descritor_log, "\n\n", 2);

        // Escrevendo informações sobre interrupções
        for (int32_t i = 0; i < interrupcoes.tamanho(); i++) {
            virtual_fs.escrever(descritor_log, "source_bus_irq ", strlen("source_bus_irq "));
            virtual_fs.escrever(descritor_log, itoa(interrupcoes[i].source_bus_irq, BASE_DECIMAL),
                                LOG_TAM_CAMPO);
            virtual_fs.escrever(descritor_log, "\n", 1);

            virtual_fs.escrever(descritor_log, "tipo ", strlen("tipo "));
            virtual_fs.escrever(descritor_log, itoa(interrupcoes[i].tipo_interrupcao, BASE_DECIMAL),
                                LOG_TAM_CAMPO);
            virtual_fs.escrever(descritor_log, "\n", 1);

            virtual_fs.escrever(descritor_log, "flag ", strlen("flag "));
            virtual_fs.escrever(descritor_log, itoa(interrupcoes[i].flag[0], BASE_DECIMAL),
                                LOG_TAM_CAMPO);
            virtual_fs.escrever(descritor_log, "\n", 1);

            virtual_fs.escrever(descritor_log, "flag ", strlen("flag "));
            virtual_fs.escrever(descritor_log, itoa(interrupcoes[i].flag[1], BASE_DECIMAL),
                                LOG_TAM_CAMPO);
            virtual_fs.escrever(descritor_log, "\n", 1);

            virtual_fs.escrever(descritor_log, "dest #intin ", strlen("dest #intin "));
            virtual_fs.escrever(descritor_log, itoa(interrupcoes[i].indice, BASE_DECIMAL),
                                LOG_TAM_CAMPO);
            virtual_fs.escrever(descritor_log, "\n\n", 2);
        }

        virtual_fs.fechar(descritor_log);
    }
}

void Multiproc::inicializar_ioapic() {
    uint32_t entrada_baixa, entrada_alta;
    uint32_t modo_entrega, modo_destino, polaridade_pino, modo_disparo, mascara, destino;
    DESCRITOR arq;

    // desabilitando PIC (mascarando interrupções)
    outportb(PIC_SECUNDARIO_DADOS, PIC_MASCARA_TODAS);
    outportb(PIC_PRIMARIO_DADOS, PIC_MASCARA_TODAS);

    // abrindo arquivo para salvar dados sobre configuração do ioapic
    virtual_fs.abrir(CAMINHO_LOG_IOAPIC, MODO_ABRIR_APENDICE, &arq);

    // configurando todas as interrupções
    for (int32_t i = 0; i < interrupcoes.tamanho(); i++) {
        // calculando a posição do primeiro registrador da entrada de redirecionamento da IRQ
        uint32_t registrador_irq =
            IOAPIC_REG_REDIRECIONAMENTO + (interrupcoes[i].indice * IOAPIC_REGS_POR_ENTRADA);

        // configurando modo de destino
        modo_destino = IOAPIC_DESTINO_MODO_FISICO;

        // obtendo modo de entrega (delivery mode)
        switch (interrupcoes[i].tipo_interrupcao) {
        case MP_INT_TIPO_INT:
            modo_entrega = IOAPIC_ENTREGA_FIXED;
            break;
        case MP_INT_TIPO_NMI:
            modo_entrega = IOAPIC_ENTREGA_NMI;
            break;
        case MP_INT_TIPO_SMI:
            modo_entrega = IOAPIC_ENTREGA_SMI;
            break;
        case MP_INT_TIPO_EXTINT:
            modo_entrega = IOAPIC_ENTREGA_FIXED;
            break;
        }

        // configurando polaridade do pino
        uint32_t polaridade_mp = interrupcoes[i].flag[0] & MP_INT_MASCARA_POLARIDADE;
        switch (polaridade_mp) {
        case MP_INT_PO_CONFORME_BARRAMENTO:
            polaridade_pino = IOAPIC_POLARIDADE_ATIVO_ALTO;
            break;
        case MP_INT_PO_ATIVO_ALTO:
            polaridade_pino = IOAPIC_POLARIDADE_ATIVO_ALTO;
            break;
        case MP_INT_PO_RESERVADO:
            polaridade_pino = IOAPIC_POLARIDADE_ATIVO_ALTO;
            break;
        case MP_INT_PO_ATIVO_BAIXO:
            polaridade_pino = IOAPIC_POLARIDADE_ATIVO_BAIXO;
            break;
        }

        // configurando o modo de disparo (trigger mode). A máscara preserva os bits 3:2 na
        // posição original, por isso somente o caso "conforme o barramento" é alcançado.
        uint32_t disparo_mp = interrupcoes[i].flag[0] & MP_INT_MASCARA_TRIGGER;
        switch (disparo_mp) {
        case MP_INT_EL_CONFORME_BARRAMENTO:
            modo_disparo = IOAPIC_TRIGGER_BORDA;
            break;
        case MP_INT_EL_BORDA:
            modo_disparo = IOAPIC_TRIGGER_BORDA;
            break;
        case MP_INT_EL_RESERVADO:
            modo_disparo = IOAPIC_TRIGGER_BORDA;
            break;
        case MP_INT_EL_NIVEL:
            modo_disparo = IOAPIC_TRIGGER_NIVEL;
            break;
        }

        // configurando máscara
        mascara = IOAPIC_NAO_MASCARADO;

        // definindo destino (dependendo do modo de destino)
        destino = IOAPIC_CPU_DESTINO_PADRAO;

        // configurando número do vetor e outros flags
        entrada_baixa = interrupcoes[i].source_bus_irq + VETOR_IDT_IRQ0;
        entrada_baixa = (mascara << IOAPIC_DESLOCAMENTO_MASCARA) |
                        (modo_disparo << IOAPIC_DESLOCAMENTO_TRIGGER) |
                        (polaridade_pino << IOAPIC_DESLOCAMENTO_POLARIDADE) |
                        (modo_destino << IOAPIC_DESLOCAMENTO_MODO_DESTINO) |
                        (modo_entrega << IOAPIC_DESLOCAMENTO_MODO_ENTREGA) | entrada_baixa;

        // configurando o destino da irq
        entrada_alta = (destino << IOAPIC_DESLOCAMENTO_DESTINO);

        // escrevendo dados no arquivo
        virtual_fs.escrever(arq, itoa(entrada_baixa, BASE_HEXADECIMAL), LOG_TAM_NUMERO);
        virtual_fs.escrever(arq, "\n", 1);
        virtual_fs.escrever(arq, itoa(interrupcoes[i].indice, BASE_HEXADECIMAL), LOG_TAM_NUMERO);
        virtual_fs.escrever(arq, "\n", 1);

        // escrevendo os dados nos registradores do ioapic
        escrever_reg_ioapic(registrador_irq + IOAPIC_DESLOCAMENTO_PALAVRA_ALTA, entrada_alta);
        escrever_reg_ioapic(registrador_irq, entrada_baixa);

    } // fim do for

    virtual_fs.fechar(arq);
}

void Multiproc::habilitar_apic() {
    // lendo registrador do apic
    uint32_t registro = 0;

    // setando bit para habilitar apic
    registro = registro | LAPIC_SPURIOUS_HABILITA_APIC;

    // configurando vetor da spurious interrupt
    registro = registro | LAPIC_VETOR_SPURIOUS;

    // escrevendo no registrador do apic
    escrever_reg_apic(LAPIC_REG_SPURIOUS, registro);
}

/*
 * Cada LAPIC possui um timer cuja frequência é igual à frequência do barramento da CPU.
 * Para calculá-la, é necessário contar quantos ticks (ou quantos pulsos) o timer do LAPIC
 * gera em um período de tempo determinado por outro temporizador. No caso, o outro
 * temporizador é o próprio PIT.
 */
void Multiproc::habilitar_apic_timer() {
    uint32_t frequencia;
    DESCRITOR arq;
    uint8_t controle;

    // inicializando LAPIC em um estado conhecido
    escrever_reg_apic(LAPIC_REG_DFR, LAPIC_DFR_MODELO_FLAT);
    escrever_reg_apic(LAPIC_REG_LDR, (ler_reg_apic(LAPIC_REG_LDR) & LAPIC_LDR_MASCARA_RESERVADA) |
                                         LAPIC_LDR_CPU_LOGICA_0);
    escrever_reg_apic(LAPIC_REG_LVT_TIMER, LAPIC_LVT_MASCARADO);
    escrever_reg_apic(LAPIC_REG_LVT_LINT0, LAPIC_LVT_MASCARADO);
    escrever_reg_apic(LAPIC_REG_LVT_LINT1, LAPIC_LVT_MASCARADO);
    escrever_reg_apic(LAPIC_REG_TPR, LAPIC_TPR_ACEITA_TODAS);

    // dividindo por 16 o clock do bus
    escrever_reg_apic(LAPIC_REG_TIMER_DIVISOR, LAPIC_TIMER_DIVISOR_POR_16);

    // one-shot mode para o vetor do timer do LAPIC
    escrever_reg_apic(LAPIC_REG_LVT_TIMER, LAPIC_VETOR_TIMER);

    // configurando PIT
    outportb(PORTA_CONTROLE_SISTEMA_B,
             (inportb(PORTA_CONTROLE_SISTEMA_B) & CTRL_B_ALTOFALANTE_DESLIGADO) |
                 CTRL_B_GATE_CANAL2);
    outportb(PIT_PORTA_COMANDO, PIT_CMD_CANAL2_ONESHOT);
    outportb(PIT_PORTA_CANAL2, PIT_CONTAGEM_BAIXA);
    inportb(PORTA_TECLADO_DADOS);
    outportb(PIT_PORTA_CANAL2, PIT_CONTAGEM_ALTA);
    controle = inportb(PORTA_CONTROLE_SISTEMA_B) & CTRL_B_LIMPAR_GATE;
    outportb(PORTA_CONTROLE_SISTEMA_B, controle);
    outportb(PORTA_CONTROLE_SISTEMA_B, controle | CTRL_B_GATE_CANAL2);

    // resetando contagem do TIMER APIC
    escrever_reg_apic(LAPIC_REG_TIMER_CONTAGEM, LAPIC_TIMER_CONTAGEM_MAXIMA);

    // aguardando o PIT ser zerado
    while (!(inportb(PORTA_CONTROLE_SISTEMA_B) & CTRL_B_SAIDA_CANAL2)) {
        ;
    }

    // desabilitando o LAPIC timer
    escrever_reg_apic(LAPIC_REG_LVT_TIMER, LAPIC_LVT_MASCARADO);

    // configurando número máximo de ticks
    escrever_reg_apic(LAPIC_REG_TIMER_CONTAGEM, LAPIC_TIMER_CONTAGEM_CALIBRACAO);

    // calculando a frequência da CPU: em hz, é igual a (contagem máxima - ticks do lapic)
    // multiplicada pelo divisor do timer do LAPIC e pelo número de janelas do PIT em um segundo.
    frequencia = ((LAPIC_TIMER_CONTAGEM_MAXIMA - ler_reg_apic(LAPIC_REG_TIMER_CONTAGEM)) + 1) *
                 DIVISOR_TIMER_LAPIC * PIT_JANELAS_POR_SEGUNDO;

    // configurando frequência para gerar uma interrupção
    frequencia = frequencia / PIT_JANELAS_POR_SEGUNDO / DIVISOR_TIMER_LAPIC;

    virtual_fs.abrir(CAMINHO_LOG_LAPIC_TIMER, MODO_ABRIR_APENDICE, &arq);
    virtual_fs.escrever(arq, itoa(frequencia, BASE_DECIMAL), LOG_TAM_NUMERO);
    virtual_fs.fechar(arq);

    escrever_reg_apic(LAPIC_REG_TIMER_CONTAGEM, frequencia);
    escrever_reg_apic(LAPIC_REG_LVT_TIMER, LAPIC_VETOR_TIMER | LAPIC_LVT_MODO_PERIODICO);
    escrever_reg_apic(LAPIC_REG_TIMER_DIVISOR, LAPIC_TIMER_DIVISOR_POR_16);
}

void Multiproc::carregar_codigo_trampolim(char* imagem) {
    Lista<ELF_SEG_T> secoes;

    // lendo o cabeçalho do arquivo ELF e obtendo as informações sobre as seções
    secoes = load_elf_exec(imagem, &entrada, secoes);

    // copiando os dados do heap do kernel para a nova área da memória
    for (uint32_t i = 0; i < secoes.tamanho(); i++) {
        uint8_t* pos = (uint8_t*)imagem;
        pos += secoes[i].offset;
        memcpy(secoes[i].phys_adr + POS_INICIAL_KERNEL, pos, secoes[i].disk_size);
    }
}

int32_t Multiproc::buscar_rsdt() {
    RSDT rsdt;
    RSDT_HEADER* rsdtaux;

    uint32_t end;
    DESCRITOR arq;
    char* ptr = POS_INICIAL_KERNEL + BUSCA_MEMORIA_BASE_INICIO;
    char* ptr_final = POS_INICIAL_KERNEL + BUSCA_MEMORIA_BASE_FIM;
    bool encontrado = false;
    int32_t regiao = 0;

    virtual_fs.abrir(CAMINHO_LOG_ACPI, MODO_ABRIR_APENDICE, &arq);

    do {
        // buscando no último kb da memória base
        for (; ptr < ptr_final; ptr += ALINHAMENTO_ASSINATURA) {
            // procurando pela assinatura da RSDP
            if (assinatura_confere(ptr, ASSINATURA_RSDP)) {
                virtual_fs.escrever(arq, ptr, LOG_TAM_ASSINATURA);

                RSDP rsdp;
                memcpy((char*)&rsdp, ptr, sizeof(RSDP));

                end = rsdp.rsdt_end - (rsdp.rsdt_end % FESO_TAM_PAGINA);
                mem_virtual.mapear_pagina(end, end, hal::MM_FLAGS_KERNEL);

                rsdtaux = rsdp.rsdt_end;
                memcpy((char*)&rsdt, (char*)rsdtaux, sizeof(RSDT));

                virtual_fs.escrever(arq, "\n", 1);
                virtual_fs.escrever(arq, itoa((int32_t)rsdp.rsdt_end, BASE_DECIMAL),
                                    LOG_TAM_ENDERECO);
                virtual_fs.escrever(arq, "\n", 1);
                encontrado = true;

                virtual_fs.escrever(arq, rsdt.cabecalho.assinatura, LOG_TAM_ASSINATURA);
                virtual_fs.escrever(arq, "\n", 1);
                virtual_fs.escrever(arq, itoa((int32_t)rsdt.cabecalho.tam, BASE_DECIMAL),
                                    LOG_TAM_ENDERECO);
                virtual_fs.escrever(arq, "\n", 1);

                break;
            }
        }

        // Caso a estrutura não tenha sido encontrada na memória base,
        // buscar na memória ROM da BIOS.
        if (!encontrado) {
            ptr = POS_INICIAL_KERNEL + BUSCA_ROM_RSDP_INICIO;
            ptr_final = POS_INICIAL_KERNEL + BUSCA_ROM_RSDP_FIM;
        } else {
            break;
        }

        regiao++;

    } while (regiao < QTD_REGIOES_BUSCA);

    if (encontrado) {
        int32_t qtd_registros = (rsdt.cabecalho.tam - sizeof(RSDT_HEADER)) / sizeof(uint32_t);

        for (int32_t i = 0; i < qtd_registros; i++) {
            RSDT h, *haux;
            end = rsdt.conteudo[i] - (rsdt.conteudo[i] % FESO_TAM_PAGINA);

            mem_virtual.mapear_pagina(end, end, hal::MM_FLAGS_KERNEL);
            haux = rsdt.conteudo[i];

            memcpy((char*)&h, (char*)haux, sizeof(RSDT_HEADER));

            virtual_fs.escrever(arq, h.cabecalho.assinatura, LOG_TAM_ASSINATURA);

            if (assinatura_confere(reinterpret_cast<const char*>(h.cabecalho.assinatura),
                                   ASSINATURA_MADT)) {
                analisar_madt((uint32_t*)haux);
                virtual_fs.fechar(arq);
                return 1;
            }

            virtual_fs.escrever(arq, "\n", 1);
        }

        virtual_fs.fechar(arq);
        return 0;
    } else {
        virtual_fs.fechar(arq);
        return 0;
    }
}

void Multiproc::analisar_madt(uint32_t* end) {
    MADT* madt = (MADT*)end;
    MADT_ENTRY* madt_entrada = (uint32_t)madt + sizeof(MADT_HEADER);
    uint32_t endereco, idapics = 0;

    endereco = (uint32_t)end - ((uint32_t)end % FESO_TAM_PAGINA);
    mem_virtual.mapear_pagina(endereco, endereco, hal::MM_FLAGS_KERNEL);

    DESCRITOR arq;
    virtual_fs.abrir(CAMINHO_LOG_MADT, MODO_ABRIR_APENDICE, &arq);
    virtual_fs.escrever(arq, itoa((int32_t)madt_entrada->type, BASE_DECIMAL), LOG_TAM_TIPO);
    virtual_fs.escrever(arq, "\n", 1);

    int32_t pos = sizeof(MADT_HEADER);

    // registrando as IRQs legadas do PIC antes de aplicar os overrides descritos na MADT
    for (int32_t i = 0; i < QTD_IRQS; i++) {
        MP_CONFIG_INTERRUPT mp_nova_int;

        mp_nova_int.tipo = MADT_TIPO_OVERRIDE_IRQ;
        mp_nova_int.tipo_interrupcao = MP_INT_TIPO_INT;

        // polaridade e modo de disparo conforme o barramento
        mp_nova_int.flag[0] = 0x00;
        mp_nova_int.flag[1] = 0x00;

        mp_nova_int.source_bus = 0;
        mp_nova_int.source_bus_irq = i;
        mp_nova_int.idioapicdest = 0;
        mp_nova_int.indice = i;

        interrupcoes.adicionar(mp_nova_int);
    }

    while (pos < madt->header.header.tam) {
        virtual_fs.escrever(arq, itoa((uint32_t)madt_entrada->type, BASE_DECIMAL), LOG_TAM_TIPO);
        virtual_fs.escrever(arq, " ", 1);
        virtual_fs.escrever(arq, itoa((uint32_t)madt_entrada->size, BASE_DECIMAL), LOG_TAM_TIPO);
        virtual_fs.escrever(arq, "\n", 1);

        pos += madt_entrada->size;

        if (madt_entrada->type == MADT_TIPO_LAPIC) {
            ACPI_LAPIC* novo_proc = (ACPI_LAPIC*)madt_entrada;
            MP_CONFIG_TABLE_PROC mp_novo_proc;

            mp_novo_proc.tipo = MADT_TIPO_LAPIC;
            mp_novo_proc.lapicid = novo_proc->apicid;
            mp_novo_proc.lapicver = 0;

            if (novo_proc->flags & ACPI_LAPIC_FLAG_HABILITADO) {
                setar_byte(&mp_novo_proc.cpu_enable_bsp, BIT_CPU_HABILITADA, 1);
                setar_byte(&mp_novo_proc.cpu_enable_bsp, BIT_CPU_BSP, 0);
                processadores.adicionar(mp_novo_proc);
                apics.adicionar(mp_novo_proc.lapicid, idapics++);
            } else {
                setar_byte(&mp_novo_proc.cpu_enable_bsp, BIT_CPU_HABILITADA, 0);
            }
        } else if (madt_entrada->type == MADT_TIPO_IOAPIC) {
            ACPI_IOAPIC* novo_ioapic = (ACPI_IOAPIC*)madt_entrada;
            MP_CONFIG_TABLE_IOAPIC mp_novo_ioapic;

            mp_novo_ioapic.tipo = MADT_TIPO_IOAPIC;
            mp_novo_ioapic.iopicid = novo_ioapic->ioapicid;
            mp_novo_ioapic.ioapicver = 0;
            mp_novo_ioapic.iopaic_enable = 1;
            mp_novo_ioapic.ioapic_add = novo_ioapic->ioapic_end;

            ioapics.adicionar(mp_novo_ioapic);
        } else if (madt_entrada->type == MADT_TIPO_OVERRIDE_IRQ) {
            ACPI_INTERRUPT_SOURCE* nova_int = (ACPI_INTERRUPT_SOURCE*)madt_entrada;
            MP_CONFIG_INTERRUPT mp_nova_int;

            mp_nova_int.tipo = MADT_TIPO_OVERRIDE_IRQ;
            mp_nova_int.tipo_interrupcao = MP_INT_TIPO_INT;
            mp_nova_int.flag[0] = 0x00;
            mp_nova_int.flag[1] = 0x00;
            mp_nova_int.source_bus = 0;
            mp_nova_int.source_bus_irq = nova_int->origem;
            mp_nova_int.idioapicdest = 0;
            mp_nova_int.indice = nova_int->gsi;

            interrupcoes.adicionar(mp_nova_int);
        }

        madt_entrada = (uint32_t)madt_entrada + madt_entrada->size;
    }

    virtual_fs.fechar(arq);
}

int32_t Multiproc::buscar_floating_point_struc(MP_FLOAT_POINT* mpfloatpoint) {
    char* ptr = POS_INICIAL_KERNEL + BUSCA_MEMORIA_BASE_INICIO;
    char* ptr_final = POS_INICIAL_KERNEL + BUSCA_MEMORIA_BASE_FIM;
    bool encontrado = false;
    int32_t regiao = 0;

    do {
        // buscando no último kb da memória base
        for (; ptr < ptr_final; ptr += ALINHAMENTO_ASSINATURA) {
            // procurando pela assinatura da MP Floating Point Structure
            if (assinatura_confere(ptr, ASSINATURA_MP_FLOAT_POINT)) {
                DESCRITOR arq;

                virtual_fs.abrir(CAMINHO_LOG_MP, MODO_ABRIR_APENDICE, &arq);
                virtual_fs.escrever(arq, ptr, LOG_TAM_ASSINATURA);

                memcpy((char*)mpfloatpoint, ptr, sizeof(MP_FLOAT_POINT));

                virtual_fs.escrever(arq, "\n", 1);
                virtual_fs.escrever(arq,
                                    itoa((int32_t)mpfloatpoint->config_ptr - 100, BASE_DECIMAL),
                                    LOG_TAM_ENDERECO);

                MP_CONFIG_TABLE* mpconfig =
                    (MP_CONFIG_TABLE*)(mpfloatpoint->config_ptr + POS_INICIAL_KERNEL);

                virtual_fs.escrever(arq, "\n", 1);
                virtual_fs.escrever(arq, mpconfig->assinatura, LOG_TAM_ASSINATURA);

                virtual_fs.fechar(arq);

                encontrado = true;
                break;
            }
        }

        // Caso a estrutura não tenha sido encontrada na memória base,
        // buscar na memória ROM da BIOS. Aqui a ROM é varrida pelo endereço físico.
        if (!encontrado) {
            ptr = BUSCA_ROM_MP_INICIO;
            ptr_final = BUSCA_ROM_MP_FIM;
        } else {
            break;
        }

        regiao++;

    } while (regiao < QTD_REGIOES_BUSCA);

    return encontrado;
}

void Multiproc::analisar_MPConfigTable(char* ptr) {
    MP_CONFIG_TABLE* mpconfig = (MP_CONFIG_TABLE*)(ptr + POS_INICIAL_KERNEL);

    if (assinatura_confere(reinterpret_cast<const char*>(mpconfig->assinatura),
                           ASSINATURA_MP_CONFIG_TABLE)) {
        // obtendo posição da primeira entrada na tabela
        char* entrada = (char*)ptr + POS_INICIAL_KERNEL + sizeof(MP_CONFIG_TABLE);

        // varrendo todos os itens da tabela
        for (int32_t i = 0; i < mpconfig->qtd_itens; i++) {
            // a entrada se refere a um processador
            if (entrada[0] == MP_ENTRADA_PROCESSADOR) {
                MP_CONFIG_TABLE_PROC p;
                memcpy((char*)&p, entrada, sizeof(MP_CONFIG_TABLE_PROC));
                processadores.adicionar(p);

                entrada += MP_TAM_ENTRADA_PROCESSADOR;
            }
            // a entrada se refere a um IOAPIC
            else if (entrada[0] == MP_ENTRADA_IOAPIC) {
                MP_CONFIG_TABLE_IOAPIC ioapic;
                memcpy((char*)&ioapic, entrada, sizeof(MP_CONFIG_TABLE_IOAPIC));
                ioapics.adicionar(ioapic);

                entrada += MP_TAM_ENTRADA_PADRAO;
            }
            // a entrada se refere a uma interrupção
            else if (entrada[0] == MP_ENTRADA_INTERRUPCAO) {
                MP_CONFIG_INTERRUPT interrupt;
                memcpy((char*)&interrupt, entrada, sizeof(MP_CONFIG_INTERRUPT));
                interrupcoes.adicionar(interrupt);

                entrada += MP_TAM_ENTRADA_PADRAO;
            }
            // qualquer outra entrada
            else {
                entrada += MP_TAM_ENTRADA_PADRAO;
            }
        }
    }
}

uint32_t Multiproc::ler_reg_apic(uint32_t registrador) {
    uint32_t* reg = reinterpret_cast<uint32_t*>(apic + registrador);
    return reg[0];
}

void Multiproc::escrever_reg_apic(uint32_t registrador, uint32_t dado) {
    uint32_t* reg = reinterpret_cast<uint32_t*>(apic + registrador);
    reg[0] = dado;
}

void Multiproc::escrever_reg_ioapic(uint32_t reg, uint32_t dado) {
    volatile uint32_t* ioapic_ptr = (volatile uint32_t*)ioapic;
    ioapic_ptr[IOAPIC_INDICE_IOREGSEL] = (reg & IOAPIC_MASCARA_REGISTRADOR);
    ioapic_ptr[IOAPIC_INDICE_IOWIN] = dado;
}

uint32_t Multiproc::ler_reg_ioapic(uint32_t reg) {
    // colocando o endereço do registrador no ioregsel
    volatile uint32_t* ioapic_ptr = (volatile uint32_t*)ioapic;
    ioapic_ptr[IOAPIC_INDICE_IOREGSEL] = (reg & IOAPIC_MASCARA_REGISTRADOR);

    // lendo iowin
    return ioapic_ptr[IOAPIC_INDICE_IOWIN];
}

void Multiproc::enviar_eoi_apic() {
    if (multiproc_habilitado) {
        escrever_reg_apic(LAPIC_REG_EOI, LAPIC_EOI_ESCRITA);
    }
}

int32_t Multiproc::obter_apicid() {
    if (multiproc_habilitado) {
        return (ler_reg_apic(LAPIC_REG_ID) >> LAPIC_ID_DESLOCAMENTO) & LAPIC_ID_MASCARA;
    } else {
        return 0;
    }
}

/*
 * Função trampolim executada por cada processador secundário (AP) ao ser acordado pela
 * sequência INIT/SIPI. Ela reaproveita as estruturas do BSP: page directory, GDT, IDT,
 * uma TSS por CPU e o APIC local.
 */
void trampolim() {
    // desabilitando interrupções
    __asm__ __volatile__("cli");

    // habilitando paginação (CR3 + bit PG do CR0) via HAL
    END_VIRTUAL pdir_virt = *reinterpret_cast<END_VIRTUAL*>(END_FISICO_PDIR_AP);
    hal::mm_escrever_cr3(static_cast<uint32_t>(hal::fis_de_virt(pdir_virt)));
    hal::mm_habilitar_paginacao();

    // configurando iopl para 1
    int32_t eflags;
    asm volatile("pushf");                         // Empilhando conteúdo de EFLAGS.
    asm volatile("pop %eax");                      // Salvando em EAX.
    asm volatile("movl %%eax, %0" : "=r"(eflags)); // Salvando valor de EAX em eflags.
    eflags = eflags | EFLAGS_IOPL_ANEL1;           // Setando o 12º bit.
    asm volatile("push %0" ::"r"(eflags));         // Empilhando eflags.
    asm volatile("popf");                          // Alterando o valor de EFLAGS.

    // carrega gdt original
    carregar_gdt();

    // Alterando o registrador que armazena a posição do TSS
    asm volatile(" mov %0, %%eax; ltr %%ax" ::"r"(SELETOR_PRIMEIRA_TSS +
                                                  multiproc.obter_apicid() * TAM_DESCRITOR_GDT));

    // carrega idt
    carregar_idt();

    // habilitando apic do processador
    multiproc.habilitar_apic();

    // habilitando o apic timer
    multiproc.habilitar_apic_timer();

    // configurando pilha
    uint32_t esp;
    asm volatile("mov %%esp, %0" : "=r"(esp));
    asm volatile("mov %0, %%esp" ::"r"(esp + POS_INICIAL_KERNEL -
                                       multiproc.obter_apicid() * TAM_PILHA_INICIAL_POR_AP));
    asm volatile("mov %0, %%ebp" ::"r"(esp + POS_INICIAL_KERNEL -
                                       multiproc.obter_apicid() * TAM_PILHA_INICIAL_POR_AP));

    // incrementando contagem de processadores iniciados
    multiproc.processadores_iniciados++;

    // habilitando interrupções
    asm volatile("sti");

    // aguardando interrupção
    for (;;) {
        asm("hlt");
    }
}
