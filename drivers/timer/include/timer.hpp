#ifndef FESO_DRIVERS_TIMER_HPP
#define FESO_DRIVERS_TIMER_HPP

#include "hal/tipos.hpp"

/*
 * PIT (Programmable Interval Timer, 8253/8254).
 * A frequência base do oscilador é ~1,193180 MHz. A frequência de interrupção
 * é essa base dividida pelo divisor programado no canal 0.
 */
constexpr uint32_t PIT_FREQ_MAX = 1193180;

/* Portas de I/O do PIT: canal 0 (contador) e registrador de comando. */
constexpr uint16_t PIT_PORTA_CANAL0 = 0x40;
constexpr uint16_t PIT_PORTA_COMANDO = 0x43;

/*
 * Comando 0x34: canal 0, acesso lobyte/hibyte, modo 2 (rate generator),
 * contagem binária. Comando 0x00: latch da contagem atual do canal 0.
 */
constexpr uint8_t PIT_CMD_CANAL0_MODO2 = 0x34;
constexpr uint8_t PIT_CMD_LATCH_CANAL0 = 0x00;

/*
 * Divisor máximo (16 bits). 1193180 / 65535 ≈ 18,2 Hz, ou seja uma
 * interrupção a cada ~55 ms.
 */
constexpr uint16_t PIT_DIVISOR = 0xFFFF;
constexpr uint32_t TIMER_TICK_MS = 55;

/* Portas de I/O do CMOS/RTC: registrador de índice e registrador de dados. */
constexpr uint16_t CMOS_PORTA_INDICE = 0x70;
constexpr uint16_t CMOS_PORTA_DADOS = 0x71;

/* Bit 7 do índice desabilita a NMI enquanto o CMOS é acessado. */
constexpr uint8_t CMOS_NMI_DESABILITADA = 0x80;

/* Registradores do RTC (MC146818 e compatíveis). */
constexpr uint8_t CMOS_REG_SEGUNDOS = 0x00;
constexpr uint8_t CMOS_REG_MINUTOS = 0x02;
constexpr uint8_t CMOS_REG_HORAS = 0x04;
constexpr uint8_t CMOS_REG_STATUS_A = 0x0A;
constexpr uint8_t CMOS_REG_STATUS_B = 0x0B;

/* Status A, bit 7: atualização em progresso (a hora lida seria inconsistente). */
constexpr uint8_t CMOS_STATUS_A_ATUALIZANDO = 0x80;

/* Status B, bit 1: modo 24 horas. Bit 2: dados em binário (senão, em BCD). */
constexpr uint8_t CMOS_STATUS_B_MODO_24H = 0x02;
constexpr uint8_t CMOS_STATUS_B_MODO_BINARIO = 0x04;

/* Conversão de BCD empacotado para binário: dezena no nibble alto. */
constexpr uint32_t BCD_PESO_NIBBLE = 16;
constexpr uint32_t BCD_BASE_DECIMAL = 10;
constexpr uint32_t BCD_MASCARA_UNIDADE = 0x0F;

/* Conversões de tempo. */
constexpr uint32_t MS_POR_SEGUNDO = 1000;
constexpr uint32_t SEGUNDOS_POR_MINUTO = 60;
constexpr uint32_t MINUTOS_POR_HORA = 60;
constexpr uint32_t HORAS_POR_DIA = 24;
constexpr uint32_t MS_POR_MINUTO = MS_POR_SEGUNDO * SEGUNDOS_POR_MINUTO;
constexpr uint32_t MS_POR_HORA = MS_POR_MINUTO * MINUTOS_POR_HORA;

/* Manipulação do contador de 16 bits do PIT em duas leituras de 8 bits. */
constexpr uint32_t BITS_POR_BYTE = 8;
constexpr uint32_t MASCARA_BYTE = 0xFF;

/* Portas de mensagem: IRQ 0 do PIT e canal de pedidos dos clientes. */
constexpr uint32_t TIMER_PORTA_IRQ = 0;
constexpr uint32_t TIMER_PORTA_MENSAGENS = 81;

/* Tamanho fixo das mensagens trocadas com o kernel. */
constexpr size_t TIMER_TAM_MSG = 100;

/* Códigos de solicitação no BlocoTimer. */
constexpr int32_t TIMER_COD_ESPERAR = 1;
constexpr int32_t TIMER_COD_OBTER_RELOGIO = 2;
constexpr int32_t TIMER_COD_OBTER_PIT = 3;

/*
 * Pedido enviado ao driver por mensagem (layout fixo na ABI com lib/sistimer).
 * Em TIMER_COD_ESPERAR, param1 é o tempo restante em milissegundos e é
 * decrementado a cada IRQ; param2 não é usado hoje.
 */
struct BlocoTimer {
    int32_t codigo;
    PID pid;
    int32_t param1;
    int32_t param2;
};

/*
 * Hora corrente mantida pelo driver (layout fixo na ABI com lib/sistimer).
 * ms_dia é o total de milissegundos desde a meia-noite; bcd e hora24 guardam
 * o formato relatado pelo RTC na leitura inicial.
 */
struct Relogio {
    uint32_t hora;
    uint32_t min;
    uint32_t seg;
    uint32_t ms;
    uint32_t ms_dia;
    int32_t bcd;
    int32_t hora24;
};

void tim_inicializar();
void tim_tratar_irq();
void tim_tratar_solicitacao(uint8_t* msg);
void tim_obter_valor_pit(const BlocoTimer* bloco);
void tim_obter_hora_cmos();
void tim_atualizar_relogio();

#endif
