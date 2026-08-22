#include "smp.h"
#include "processo.h"
#include "memoria.h"
#include "util.h"
#include "vfs.h"
#include "idt.h"
#include "gdt.h"

#define DELAY_200                                                                                  \
    for (int32_t delay = 0; delay < 1000000; delay++)                                                  \
        ;

volatile Multiproc multiproc;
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
    DESCRITOR desc, reg, _processadores_iniciados;
    MP_FLOAT_POINT mpfloatpoint;
    mutex = 0;

    // configurando variável para multiprocessamento
    multiproc_habilitado = 0;

    // configurando variável para controle de processadores iniciados
    processadores_iniciados = 1;

    /*
        Buscando tabela APIC dentro das estruturas ACPI.
        Indica a presença de multiplos processadores.
    */
    if (buscar_rsdt()) {
        multiproc_habilitado = 1;

        // alocando memória virtual para o apic
        apic = POS_INICIAL_KERNEL + 0x4B000;

        // mapeando a memória física do APIC na memória virtual
        mem_virtual.mapear_page_table(0xFEE00000, apic, 0x03);

        // habilitando apic do processador (BSP)
        habilitar_apic();

        // colocando o endereço da pagedirectory para acesso em outros processadores
        uint32_t* ptr_pdir = (0x7D008 + POS_INICIAL_KERNEL);
        *ptr_pdir = mem_virtual.obter_pdir();

        // colocando endereço do código trampolim
        uint32_t* ptr_jmp = (0x7D000 + POS_INICIAL_KERNEL);
        *ptr_jmp = (trampolim - POS_INICIAL_KERNEL);

        // verificando se algum ioapic foi detectado
        if (ioapics.tamanho() > 0) {
            // alocando memória virtual para o ioapic
            ioapic = POS_INICIAL_KERNEL + 0x4C000;

            // mapeando a memória física do IOAPIC na memória virtual
            mem_virtual.mapear_page_table(0xFEC00000, ioapic, 0x03);

            // habilitando e inicializando ioapic
            inicializar_ioapic();
        }

        // adicionando uma TSS para cada processador
        for (int32_t i = 1; i < processadores.tamanho(); i++) {
            uint32_t pilha = (uint32_t)kmalloc(4096);
            gdt.adicionar_tss(pilha + 4092);
        }

        // Escrevendo dados sobre os processador
        vfs.abrir("/dev/mpinfo", 'a', &desc);

        for (int32_t i = 0; i < processadores.tamanho(); i++) {
            // salva a quantidade de processadores iniciados até o momento
            _processadores_iniciados = processadores_iniciados;

            vfs.escrever(desc, "id lapic: ", strlen("id lapic: "));
            vfs.escrever(desc, itoa(processadores[i].lapicid, 10), 3);
            vfs.escrever(desc, "\n", 1);

            vfs.escrever(desc, "cpu habilitada : ", strlen("cpu habilitada : "));
            vfs.escrever(desc, itoa(obter_estado_bit(processadores[i].cpu_enable_bsp, 0), 10), 3);
            vfs.escrever(desc, "\n", 1);

            // verificando se a CPU está habilitada e não é a BSP
            if (obter_estado_bit(processadores[i].cpu_enable_bsp, 0) &&
                obter_apicid() != processadores[i].lapicid) {
                // enviar INIT IPI para o processador
                reg = 0 | (processadores[i].lapicid << 24);
                escrever_reg_apic(0x310, reg);

                reg = 0 | (0x01 << 14) | (0x05 << 8) | 0x00 >> 12;
                escrever_reg_apic(0x300, reg);

                DELAY_200;

                // enviar sequência SIPI-SIPI para um processador
                for (int32_t cont = 0; cont < 1; cont++) {
                    // enviando para o apic id do processador
                    reg = 0 | (processadores[i].lapicid << 24);
                    escrever_reg_apic(0x310, reg);

                    // enviando ponto de entrada
                    reg = 0 | (0x01 << 14) | (0x06 << 8) | entrada >> 12;
                    escrever_reg_apic(0x300, reg);

                    DELAY_200;
                }

                // espera que um novo processador seja iniciado
                while (_processadores_iniciados == processadores_iniciados) {
                    ;
                }

            } // fim do if

        } // fim do for

        vfs.escrever(desc, "ioapic id : ", strlen("ioapic id : "));
        vfs.escrever(desc, itoa(ioapics[0].iopicid, 16), 3);
        vfs.escrever(desc, "\n", 1);

        vfs.escrever(desc, "ioapic habilitado: ", strlen("ioapic habilitado: "));
        vfs.escrever(desc, itoa(ioapics[0].iopaic_enable, 16), 3);
        vfs.escrever(desc, "\n", 1);

        vfs.escrever(desc, "endereco ", strlen("endereco "));
        vfs.escrever(desc, itoa(ioapics[0].ioapic_add, 10), 32);
        vfs.escrever(desc, "\n\n", 2);

        // Escrevendo informações sobre interrupções
        for (int32_t i = 0; i < interrupcoes.tamanho(); i++) {
            vfs.escrever(desc, "source_bus_irq ", strlen("source_bus_irq "));
            vfs.escrever(desc, itoa(interrupcoes[i].source_bus_irq, 10), 32);
            vfs.escrever(desc, "\n", 1);

            vfs.escrever(desc, "tipo ", strlen("tipo "));
            vfs.escrever(desc, itoa(interrupcoes[i].tipo_interrupcao, 10), 32);
            vfs.escrever(desc, "\n", 1);

            vfs.escrever(desc, "flag ", strlen("flag "));
            vfs.escrever(desc, itoa(interrupcoes[i].flag[0], 10), 32);
            vfs.escrever(desc, "\n", 1);

            vfs.escrever(desc, "flag ", strlen("flag "));
            vfs.escrever(desc, itoa(interrupcoes[i].flag[1], 10), 32);
            vfs.escrever(desc, "\n", 1);

            vfs.escrever(desc, "dest #intin ", strlen("dest #intin "));
            vfs.escrever(desc, itoa(interrupcoes[i].indice, 10), 32);
            vfs.escrever(desc, "\n\n", 2);
        }

        vfs.fechar(desc);
    }
}

void Multiproc::inicializar_ioapic() {
    uint32_t dados1, dados2, arq;
    uint32_t deliverymode, destinationmode, pinpolarity, triggermode, mask, destino;

    // desabilitando PIC (mascarando interrupções)
    outportb(0xa1, 0xff);
    outportb(0x21, 0xff);

    // abrindo arquivo para salvar dados sobre configuração do ioapic
    vfs.abrir("/dev/ioapic.txt", 'a', &arq);

    // configurando todas as interrupções
    for (int32_t i = 0; i < interrupcoes.tamanho(); i++) {
        // calculando posição do primeiro registrador para a IRQ i
        uint32_t registrador_irq = 0x10 + (interrupcoes[i].indice * 2);

        // configurando modo de destino
        destinationmode = 0x00; //(0x00 physical mode | 0x01 logical mode)

        // obtendo modo de entrega(delivery mode)
        switch (interrupcoes[i].tipo_interrupcao) {
        case 0:
            deliverymode = 0x00;
            break; //(modo fixed)
        case 1:
            deliverymode = 0x04;
            break; //(modo nmi)
        case 2:
            deliverymode = 0x02;
            break; //(modo smi)
        case 3:
            deliverymode = 0x00;
            break; //(modo extint)
        }

        // configurando polaridade do pino
        uint32_t po = interrupcoes[i].flag[0] & 0x03;
        switch (po) {
        case 0:
            pinpolarity = 0x00;
            break; //(conforme especificação)
        case 1:
            pinpolarity = 0x00;
            break; //(active high)
        case 2:
            pinpolarity = 0x00;
            break; //(reserved)
        case 3:
            pinpolarity = 0x01;
            break; //(active low)
        }

        // configurando trigger mode
        uint32_t el = interrupcoes[i].flag[0] & 0x0C;
        switch (el) {
        case 0:
            triggermode = 0x00;
            break; //(conforme especificação)
        case 1:
            triggermode = 0x00;
            break; //(edge trigger)
        case 2:
            triggermode = 0x00;
            break; //(reserved)
        case 3:
            triggermode = 0x01;
            break; //(level trigger)
        }

        // configurando méscara
        mask = 0x00;

        // definindo destino (dependendo do destination mode)
        destino = 0x00; // cpu 0

        // configurando número do vetor e outros flags
        dados1 = interrupcoes[i].source_bus_irq + 32;
        dados1 = (mask << 16) | (triggermode << 15) | (pinpolarity << 13) |
                 (destinationmode << 11) | (deliverymode << 8) | dados1;

        // configurando o destino da irq
        dados2 = (destino << 24);

        // escrevendo dados no arquivo
        vfs.escrever(arq, itoa(dados1, 16), 10);
        vfs.escrever(arq, "\n", 1);
        vfs.escrever(arq, itoa(interrupcoes[i].indice, 16), 10);
        vfs.escrever(arq, "\n", 1);

        // escrevendo os dados nos registradores do ioapic
        escrever_reg_ioapic(registrador_irq + 0x01, dados2);
        escrever_reg_ioapic(registrador_irq, dados1);

    } // fim do for

    vfs.fechar(arq);
}

void Multiproc::habilitar_apic() {
    // lendo registrador do apic
    uint32_t reg = 0;

    // setando bit para habilitar apic
    reg = reg | 0x100;

    // configurando vetor da spurious interrupt
    reg = reg | 0xFF;

    // escrevendo no registrador do apic
    escrever_reg_apic(0xf0, reg);
}

/*
    Cada LAPIC possui um timer. A frequência desse timer
    é igual a frequência do barramento da CPU. Para calcular a frequência,
    é necessário contar quantos ticks (ou quantos pulsos) são gerados
    pelo timer do LAPIC em um peréodo de tempo determinado por outro temporizador.
    No caso, o outro temporizador é o próprio PIT.
*/
void Multiproc::habilitar_apic_timer() {
    uint32_t frequencia, arq;
    uint8_t aux;

    // inicializando LAPIC em um estado conhecido
    escrever_reg_apic(0xE0, 0xFFFFFFFF);
    escrever_reg_apic(0xD0, (ler_reg_apic(0xD0) & 0x00FFFFFF) | 1);
    escrever_reg_apic(0x320, 0x10000);
    escrever_reg_apic(0x350, 0x10000);
    escrever_reg_apic(0x360, 0x10000);
    escrever_reg_apic(0x80, 0x00);

    // dividindo por 16 o clock do bus
    escrever_reg_apic(0x03E0, 0x03);

    // one-shot mode para interrupção 0x22 ou 34d
    escrever_reg_apic(0x320, 0x22);

    // configurando PIT
    outportb(0x61, (inportb(0x61) & 0xFD) | 1);
    outportb(0x43, 0xB2);
    outportb(0x42, 0x9B);
    inportb(0x60);
    outportb(0x42, 0x2E);
    aux = inportb(0x61) & 0xFE;
    outportb(0x61, aux);
    outportb(0x61, aux | 1);

    // resetando contagem do TIMER APIC
    escrever_reg_apic(0x380, 0xFFFFFFFF);

    // aguarando o PIT ser zerado
    while (!(inportb(0x61) & 0x20)) {
        ;
    }

    // desabilitando o LAPIC timer
    escrever_reg_apic(0x320, 0x10000);

    // configurando número máximo de tics
    escrever_reg_apic(0x380, 0xFFFFFF);

    /*
        calculando frequencia da CPU
        (Frequéncia em hz é igual a (0xFFFFFFFF - qtd de ticks do lapic) * 16 * 100)
        16 é o divisor da frequência do timer do LAPIC configurando anteriomente
        100 é o tempo em ms esperado até que o PIT zerasse seu contador
    */
    frequencia = ((0xFFFFFFFF - ler_reg_apic(0x380)) + 1) * 16 * 100;

    // Configurando frequência para gerar uma interrupção
    frequencia = frequencia / 100 / 16;

    vfs.abrir("/dev/lapict", 'a', &arq);
    vfs.escrever(arq, itoa(frequencia, 10), 10);
    vfs.fechar(arq);

    escrever_reg_apic(0x380, frequencia);
    escrever_reg_apic(0x320, 0x22 | 0x20000);
    escrever_reg_apic(0x03E0, 0x03);
}

void Multiproc::carregar_codigo_trampolim(char* imagem) {
    Lista<ELF_SEG_T> secoes;

    // carregando alterando ponteiro para posição do código
    char* ptr = (POS_INICIAL_KERNEL + 0x64000);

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

    uint32_t end, arq;
    char* ptr = POS_INICIAL_KERNEL + 639 * 1024;
    char* ptr_final = POS_INICIAL_KERNEL + 640 * 1024;
    char encontrado = 0;
    char cont = 0;

    vfs.abrir("/dev/acpi", 'a', &arq);

    do {
        // buscando né ultimo kb do memória base
        for (; ptr < ptr_final; ptr += 16) {
            /*
                procurando pela string RSD PTR
                é assinatura da RSDP
            */
            if (ptr[0] == 'R') {
                if (ptr[1] == 'S' && ptr[2] == 'D' && ptr[3] == ' ' && ptr[4] == 'P' &&
                    ptr[5] == 'T' && ptr[6] == 'R') {
                    vfs.escrever(arq, ptr, 4);

                    RSDP rsdp;
                    memcpy((char*)&rsdp, ptr, sizeof(RSDP));

                    end = rsdp.rsdt_end - (rsdp.rsdt_end % 4096);
                    mem_virtual.mapear_page_table(end, end, 0x03);

                    rsdtaux = rsdp.rsdt_end;
                    memcpy((char*)&rsdt, (char*)rsdtaux, sizeof(RSDT));

                    vfs.escrever(arq, "\n", 1);
                    vfs.escrever(arq, itoa((int32_t)rsdp.rsdt_end, 10), 30);
                    vfs.escrever(arq, "\n", 1);
                    encontrado = 1;

                    vfs.escrever(arq, rsdt.cabecalho.assinatura, 4);
                    vfs.escrever(arq, "\n", 1);
                    vfs.escrever(arq, itoa((int32_t)rsdt.cabecalho.tam, 10), 30);
                    vfs.escrever(arq, "\n", 1);

                    break;
                }
            }
        }

        // Caso a estrutura não tenha sido encontrada na memória base,
        // buscar na memória ROM da BIOS.
        if (!encontrado) {
            ptr = POS_INICIAL_KERNEL + 0x000E0000;
            ptr_final = POS_INICIAL_KERNEL + 0x000FFFFF;
        } else {
            break;
        }

        cont++;

    } while (cont < 2);

    if (encontrado) {
        int32_t qtd_registros = (rsdt.cabecalho.tam - sizeof(RSDT_HEADER)) / 4;

        for (int32_t i = 0; i < qtd_registros; i++) {
            RSDT h, *haux;
            end = (RSDT*)(rsdt.conteudo[i] - (rsdt.conteudo[i] % 4096));

            mem_virtual.mapear_page_table(end, end, 0x03);
            haux = rsdt.conteudo[i];

            memcpy((char*)&h, (char*)haux, sizeof(RSDT_HEADER));

            vfs.escrever(arq, h.cabecalho.assinatura, 4);

            if (h.cabecalho.assinatura[0] == 'A' && h.cabecalho.assinatura[1] == 'P' &&
                h.cabecalho.assinatura[2] == 'I' && h.cabecalho.assinatura[3] == 'C') {
                analisar_madt((uint32_t*)haux);
                vfs.fechar(arq);
                return 1;
            }

            vfs.escrever(arq, "\n", 1);
        }

        vfs.fechar(arq);
        return 0;
    } else {
        vfs.fechar(arq);
        return 0;
    }
}

void Multiproc::analisar_madt(uint32_t* end) {
    MADT* madt = (MADT*)end;
    MADT_ENTRY* madt_entrada = (uint32_t)madt + sizeof(MADT_HEADER);
    uint32_t endereco, idapics = 0;

    endereco = (uint32_t)end - ((uint32_t)end % 4096);
    mem_virtual.mapear_page_table(endereco, endereco, 0x03);

    int32_t qtd_itens = (madt->header.header.tam - sizeof(MADT_HEADER)) / 4;

    uint32_t arq;
    vfs.abrir("/dev/madt", 'a', &arq);
    vfs.escrever(arq, itoa((int32_t)madt_entrada->type, 10), 5);
    vfs.escrever(arq, "\n", 1);

    int32_t pos = sizeof(MADT_HEADER);

    for (int32_t i = 0; i < 16; i++) {
        MP_CONFIG_INTERRUPT mp_nova_int;

        mp_nova_int.tipo = 2;
        mp_nova_int.tipo_interrupcao = 0;
        mp_nova_int.flag[0] = 0x00;
        mp_nova_int.flag[1] = 0x00;
        mp_nova_int.source_bus = 0;
        mp_nova_int.source_bus_irq = i;
        mp_nova_int.idioapicdest = 0;
        mp_nova_int.indice = i;

        interrupcoes.adicionar(mp_nova_int);
    }

    while (pos < madt->header.header.tam) {
        vfs.escrever(arq, itoa((uint32_t)madt_entrada->type, 10), 5);
        vfs.escrever(arq, " ", 1);
        vfs.escrever(arq, itoa((uint32_t)madt_entrada->size, 10), 5);
        vfs.escrever(arq, "\n", 1);

        pos += madt_entrada->size;

        if (madt_entrada->type == 0) // lapic
        {
            ACPI_LAPIC* novo_proc = (ACPI_LAPIC*)madt_entrada;
            MP_CONFIG_TABLE_PROC mp_novo_proc;

            mp_novo_proc.tipo = 0;
            mp_novo_proc.lapicid = novo_proc->apicid;
            mp_novo_proc.lapicver = 0;

            if (novo_proc->flags & 0x01) {
                setar_byte(&mp_novo_proc.cpu_enable_bsp, 0, 1);
                setar_byte(&mp_novo_proc.cpu_enable_bsp, 1, 0);
                processadores.adicionar(mp_novo_proc);
                apics.adicionar(mp_novo_proc.lapicid, idapics++);
            } else {
                setar_byte(&mp_novo_proc.cpu_enable_bsp, 0, 0);
            }
        } else if (madt_entrada->type == 1) // ioapic
        {
            ACPI_IOAPIC* novo_ioapic = (ACPI_IOAPIC*)madt_entrada;
            MP_CONFIG_TABLE_IOAPIC mp_novo_ioapic;

            mp_novo_ioapic.tipo = 1;
            mp_novo_ioapic.iopicid = novo_ioapic->ioapicid;
            mp_novo_ioapic.ioapicver = 0;
            mp_novo_ioapic.iopaic_enable = 1;
            mp_novo_ioapic.ioapic_add = novo_ioapic->ioapic_end;

            ioapics.adicionar(mp_novo_ioapic);
        } else if (madt_entrada->type == 2) // interrupt
        {
            ACPI_INTERRUPT_SOURCE* nova_int = (ACPI_INTERRUPT_SOURCE*)madt_entrada;
            MP_CONFIG_INTERRUPT mp_nova_int;

            mp_nova_int.tipo = 2;
            mp_nova_int.tipo_interrupcao = 0;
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

    vfs.fechar(arq);
}

int32_t Multiproc::buscar_floating_point_struc(MP_FLOAT_POINT* mpfloatpoint) {
    char* ptr = POS_INICIAL_KERNEL + 639 * 1024;
    char* ptr_final = POS_INICIAL_KERNEL + 640 * 1024;
    char encontrado = 0;
    char cont = 0;

    do {
        // buscando né ultimo kb do memória base
        for (; ptr < ptr_final; ptr += 16) {
            /*
                procurando pela string _MP_
                é assinatura a Floating Point Structure
            */
            if (ptr[0] == '_') {
                uint32_t arq;

                if (ptr[1] == 'M' && ptr[2] == 'P' && ptr[3] == '_') {
                    vfs.abrir("/dev/mp", 'a', &arq);
                    vfs.escrever(arq, ptr, 4);

                    memcpy((char*)mpfloatpoint, ptr, sizeof(MP_FLOAT_POINT));

                    vfs.escrever(arq, "\n", 1);
                    vfs.escrever(arq, itoa((int32_t)mpfloatpoint->config_ptr - 100, 10), 30);

                    MP_CONFIG_TABLE* mpconfig =
                        (MP_CONFIG_TABLE*)(mpfloatpoint->config_ptr + POS_INICIAL_KERNEL);

                    vfs.escrever(arq, "\n", 1);
                    vfs.escrever(arq, mpconfig->assinatura, 4);

                    vfs.fechar(arq);

                    encontrado = 1;
                    break;
                }
            }
        }

        // Caso a estrutura não tenha sido encontrada na memória base,
        // buscar na memória ROM da BIOS.
        if (!encontrado) {
            ptr = 0x0F0000;
            ptr_final = 0x0FFFFF;
        } else {
            break;
        }

        cont++;

    } while (cont < 2);

    return encontrado;
}

void Multiproc::analisar_MPConfigTable(char* ptr) {
    MP_CONFIG_TABLE* mpconfig = (MP_CONFIG_TABLE*)(ptr + POS_INICIAL_KERNEL);

    if (mpconfig->assinatura[0] == 'P' && mpconfig->assinatura[1] == 'C' &&
        mpconfig->assinatura[2] == 'M' && mpconfig->assinatura[3] == 'P') {
        // obtendo posição da primeira entrada na tabela
        char* entrada = (char*)ptr + POS_INICIAL_KERNEL + sizeof(MP_CONFIG_TABLE);

        // varrendo todos os itens da tabela
        for (int32_t i = 0; i < mpconfig->qtd_itens; i++) {
            // se o primeiro valor da entrada for 0, então a entrada se refere a um processador
            if (entrada[0] == 0) {
                MP_CONFIG_TABLE_PROC p;
                memcpy((char*)&p, entrada, sizeof(MP_CONFIG_TABLE_PROC));
                processadores.adicionar(p);

                entrada += 20;
            }
            // se o primeiro valor da entrada for 2, então a entrada se refere a um IOAPIC
            else if (entrada[0] == 2) {
                MP_CONFIG_TABLE_IOAPIC ioapic;
                memcpy((char*)&ioapic, entrada, sizeof(MP_CONFIG_TABLE_IOAPIC));
                ioapics.adicionar(ioapic);

                entrada += 8;
            } else if (entrada[0] == 3) {
                MP_CONFIG_INTERRUPT interrupt;
                memcpy((char*)&interrupt, entrada, sizeof(MP_CONFIG_INTERRUPT));
                interrupcoes.adicionar(interrupt);

                entrada += 8;
            } else // senão, qualquer outra entrada
            {
                entrada += 8;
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
    ioapic_ptr[0] = (reg & 0xff);
    ioapic_ptr[4] = dado;
}

uint32_t Multiproc::ler_reg_ioapic(uint32_t reg) {
    // colocando o endereço do registrador no ioregsel
    volatile uint32_t* ioapic_ptr = (volatile uint32_t*)ioapic;
    ioapic_ptr[0] = (reg & 0xff);

    // lendo iowin
    return ioapic_ptr[4];
}

void Multiproc::enviar_eoi_apic() {
    if (multiproc_habilitado) {
        escrever_reg_apic(0x0B0, 0x00);
    }
}

int32_t Multiproc::obter_apicid() {
    if (multiproc_habilitado) {
        return (ler_reg_apic(0x20) >> 24) & 0x0f;
    } else {
        return 0;
    }
}

// FUNÇÃO TRAMPOLIM UTILIZADA PARA CONFIGURAR OS APs (OUTROS PROCESSADORES)
void trampolim() {
    // desabilitando interrupções
    __asm__ __volatile__("cli");

    // habilitando paginação. colocando endereço da Page directory no registrador cr3
    asm volatile("mov %0, %%cr3" ::"b"(*((uint32_t*)0x7D008) - POS_INICIAL_KERNEL));

    // recarregando o valor do registrador cr0 para ativar a paginação
    uint32_t cr0;
    asm volatile("mov %%cr0, %0" : "=b"(cr0));
    cr0 |= 0x80000000;
    asm volatile("mov %0, %%cr0" ::"b"(cr0));

    // configurando iopl para 1
    int32_t val;
    asm volatile("pushf");                      // Empilhando conteúdo de EFLAGS.
    asm volatile("pop %eax");                   // Salvando em EAX.
    asm volatile("movl %%eax, %0" : "=r"(val)); // Salvando valor de EAX em val.
    val = val | 0x1000;                         // Setando o 12º bits.
    asm volatile("push %0" ::"r"(val));         // Empilhando VAL.
    asm volatile("popf");                       // Alterando o valor de EFLAGS.

    // carrega gdt original
    carregar_gdt();

    // Alterando o registrador que armazena a posição do TSS
    asm volatile(" mov %0, %%eax; ltr %%ax" ::"r"(
        0x38 + multiproc.obter_apicid() * 0x08)); // asm volatile(" mov $0x2B, %ax; ltr %ax");

    // carrega idt
    carregar_idt();

    // habilitando apic do processador
    multiproc.habilitar_apic();

    // habilitando o apic timer
    multiproc.habilitar_apic_timer();

    // configurando pilha
    uint32_t esp;
    asm volatile("mov %%esp, %0" : "=r"(esp));
    asm volatile("mov %0, %%esp" ::"r"(esp + POS_INICIAL_KERNEL - multiproc.obter_apicid() * 512));
    asm volatile("mov %0, %%ebp" ::"r"(esp + POS_INICIAL_KERNEL - multiproc.obter_apicid() * 512));

    // incrementando contagem de processadores iniciados
    multiproc.processadores_iniciados++;

    // habilitando interrupções
    asm volatile("sti");

    // aguardando interrupção
    for (;;) {
        asm("hlt");
    }
}
