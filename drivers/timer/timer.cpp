#include "timer.hpp"
#include "sistema.h"
#include "util.h"
#include "lista.h"
#include "io.h"

Relogio relogio;
Lista<BlocoTimer> solicitacoes;

int32_t main(int32_t argc, char* args[]) {
    (void)argc;
    (void)args;

    uint8_t mensagem[TIMER_TAM_MSG];

    // porta 0: IRQ do PIT; porta 81: pedidos dos clientes
    escutar_porta(TIMER_PORTA_IRQ);
    escutar_porta(TIMER_PORTA_MENSAGENS);

    tim_inicializar();

    // a leitura do RTC espera o fim de uma atualização em curso, por isso roda
    // em thread separada e não bloqueia o laço de mensagens
    criar_thread(reinterpret_cast<uint32_t>(&tim_obter_hora_cmos));

    while (TRUE) {
        int32_t tipo = receber_msg(mensagem, MSG_QLQR_PORTA);

        if (tipo == MSG_IRQ) {
            tim_tratar_irq();
        } else {
            tim_tratar_solicitacao(mensagem);
        }
    }
}

/*
 * Programa o canal 0 do PIT com o divisor máximo, gerando uma interrupção a
 * cada ~55 ms. O contador é escrito em duas metades: LSB e depois MSB.
 */
void tim_inicializar() {
    outportb(PIT_PORTA_COMANDO, PIT_CMD_CANAL0_MODO2);
    outportb(PIT_PORTA_CANAL0, static_cast<uint8_t>(PIT_DIVISOR & MASCARA_BYTE));
    outportb(PIT_PORTA_CANAL0, static_cast<uint8_t>(PIT_DIVISOR >> BITS_POR_BYTE));
}

/*
 * Trata uma interrupção do PIT: avança o relógio e acorda os processos cujo
 * tempo de espera terminou.
 */
void tim_tratar_irq() {
    tim_atualizar_relogio();

    Lista<size_t> a_acordar;
    for (size_t i = 0; i < solicitacoes.tamanho(); i++) {
        BlocoTimer& bloco = solicitacoes[i];
        bloco.param1 -= static_cast<int32_t>(TIMER_TICK_MS);

        // inserir no início mantém a lista em ordem decrescente de índice, o
        // que permite remover de solicitacoes sem invalidar as posições seguintes
        if (bloco.param1 <= 0) {
            a_acordar.adicionar_em(0, i);
        }
    }

    uint8_t msg[TIMER_TAM_MSG] = "acordar";

    for (size_t i = 0; i < a_acordar.tamanho(); i++) {
        size_t pos = a_acordar[i];
        BlocoTimer bloco = solicitacoes[pos];
        enviar_msg_pid(bloco.pid, msg);
        solicitacoes.remover(pos);
    }

    a_acordar.limpar();
}

/*
 * Interpreta uma mensagem recebida na porta de clientes como um BlocoTimer e
 * executa a operação pedida.
 */
void tim_tratar_solicitacao(uint8_t* msg) {
    BlocoTimer* bloco = reinterpret_cast<BlocoTimer*>(msg);

    if (bloco->codigo == TIMER_COD_ESPERAR) {
        solicitacoes.adicionar(*bloco);
    } else if (bloco->codigo == TIMER_COD_OBTER_RELOGIO) {
        uint8_t resposta[TIMER_TAM_MSG];
        memcpy(resposta, reinterpret_cast<uint8_t*>(&relogio), sizeof(Relogio));
        enviar_msg_pid(bloco->pid, resposta);
    } else if (bloco->codigo == TIMER_COD_OBTER_PIT) {
        tim_obter_valor_pit(bloco);
    }
}

/*
 * Lê a contagem atual do canal 0 do PIT e devolve o valor ao solicitante.
 * O valor vai na mensagem como double, formato esperado por lib/sistimer.
 */
void tim_obter_valor_pit(const BlocoTimer* bloco) {
    uint8_t resposta[TIMER_TAM_MSG];

    outportb(PIT_PORTA_COMANDO, PIT_CMD_LATCH_CANAL0);
    uint8_t byte_baixo = inportb(PIT_PORTA_CANAL0);
    uint8_t byte_alto = inportb(PIT_PORTA_CANAL0);

    uint32_t contagem = (static_cast<uint32_t>(byte_alto) << BITS_POR_BYTE) | byte_baixo;
    double retorno = contagem;

    memcpy(resposta, reinterpret_cast<uint8_t*>(&retorno), sizeof(double));
    enviar_msg_pid(bloco->pid, resposta);
}

/*
 * Carrega a hora inicial a partir do RTC no CMOS e encerra a thread.
 * A leitura só é confiável fora de uma atualização do RTC, por isso espera-se
 * o bit "update in progress" subir e descer antes de ler os registradores.
 */
void tim_obter_hora_cmos() {
    // esperando o relógio começar a ser atualizado
    while (true) {
        outportb(CMOS_PORTA_INDICE, CMOS_NMI_DESABILITADA | CMOS_REG_STATUS_A);
        uint8_t status_a = inportb(CMOS_PORTA_DADOS);

        if (status_a & CMOS_STATUS_A_ATUALIZANDO) {
            break;
        }
    }

    // esperando o relógio terminar a atualização
    while (true) {
        outportb(CMOS_PORTA_INDICE, CMOS_NMI_DESABILITADA | CMOS_REG_STATUS_A);
        uint8_t status_a = inportb(CMOS_PORTA_DADOS);

        if (!(status_a & CMOS_STATUS_A_ATUALIZANDO)) {
            break;
        }
    }

    outportb(CMOS_PORTA_INDICE, CMOS_NMI_DESABILITADA | CMOS_REG_SEGUNDOS);
    relogio.seg = inportb(CMOS_PORTA_DADOS);

    outportb(CMOS_PORTA_INDICE, CMOS_NMI_DESABILITADA | CMOS_REG_MINUTOS);
    relogio.min = inportb(CMOS_PORTA_DADOS);

    outportb(CMOS_PORTA_INDICE, CMOS_NMI_DESABILITADA | CMOS_REG_HORAS);
    relogio.hora = inportb(CMOS_PORTA_DADOS);

    outportb(CMOS_PORTA_INDICE, CMOS_NMI_DESABILITADA | CMOS_REG_STATUS_B);
    uint8_t status_b = inportb(CMOS_PORTA_DADOS);

    relogio.hora24 = status_b & CMOS_STATUS_B_MODO_24H;

    // sem o bit de modo binário, os registradores vêm em BCD
    relogio.bcd = !(status_b & CMOS_STATUS_B_MODO_BINARIO);
    relogio.ms = 0;

    if (relogio.bcd) {
        relogio.seg = ((relogio.seg / BCD_PESO_NIBBLE) * BCD_BASE_DECIMAL) +
                      (relogio.seg & BCD_MASCARA_UNIDADE);
        relogio.min = ((relogio.min / BCD_PESO_NIBBLE) * BCD_BASE_DECIMAL) +
                      (relogio.min & BCD_MASCARA_UNIDADE);
        relogio.hora = ((relogio.hora / BCD_PESO_NIBBLE) * BCD_BASE_DECIMAL) +
                       (relogio.hora & BCD_MASCARA_UNIDADE);
    }

    relogio.ms_dia =
        relogio.seg * MS_POR_SEGUNDO + relogio.min * MS_POR_MINUTO + relogio.hora * MS_POR_HORA;

    sair();
}

/* Avança o relógio em um tick do PIT (~55 ms), propagando os transbordos. */
void tim_atualizar_relogio() {
    relogio.ms += TIMER_TICK_MS;
    relogio.ms_dia += TIMER_TICK_MS;

    if (relogio.ms >= MS_POR_SEGUNDO) {
        relogio.ms = relogio.ms - MS_POR_SEGUNDO;
        relogio.seg++;
    }

    if (relogio.seg == SEGUNDOS_POR_MINUTO) {
        relogio.seg = 0;
        relogio.min++;
    }

    if (relogio.min == MINUTOS_POR_HORA) {
        relogio.min = 0;
        relogio.hora++;
    }

    if (relogio.hora == HORAS_POR_DIA) {
        relogio.hora = 0;
        relogio.ms_dia = 0;
    }
}
