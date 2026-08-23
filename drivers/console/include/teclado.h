#ifndef _TECLADO
#define _TECLADO

#include "hal/tipos.hpp"
#include "lista.h"

#define ESC 0x1B
#define F1 0xE0
#define F2 0xE1
#define F3 0xE2
#define F4 0xE3
#define F5 0xE4
#define F6 0xE5
#define F7 0xE6
#define F8 0xE7
#define F9 0xE8
#define F10 0xE9
#define F11 0xEA
#define F12 0xEB
#define BACKSPACE 0x08
#define CAPS 0xEC
#define TAB 0x09
#define ALT 0xED
#define ALT_GR 0xEE
#define CTRL_ESQ 0xEF
#define CTRL_DIR 0xF0
#define SHIFT 0xF1
#define ENTER 0x0A
#define BARRA_ESPACO 0x20
#define HOME 0xF3
#define END 0xF4
#define PG_UP 0xF5
#define PG_DW 0xF6
#define SETA_PARA_CIMA 0xF7
#define SETA_PARA_BAIXO 0xF8
#define SETA_ESQ 0xF9
#define SETA_DIR 0xFA
#define AGUDO 0x7F
#define TIL 0x7E
#define CRASE 0x60
#define CIRCUNFLEXO 0x5E
#define TREMA 0xA8
#define CCEDILHA_MIN 0x87
#define CCEDILHA_MAI 0x80
#define NUM_LOCK 0xFB
#define SCR_LOCK 0xFC
#define PRT_SCR 0xFD
#define DEL 0xFE
#define PAUSE 0xFF
#define INSERT 0xDF

#define ALTERAR_CONF_TECLADO 3
#define LER_TECLAS 2

/*
 * Portas do controlador PS/2 (8042). A porta 0x64 é de status na leitura e de
 * comando na escrita; por isso os dois nomes com o mesmo valor.
 */
constexpr uint16_t TECLADO_PORTA_DADOS = 0x60;
constexpr uint16_t TECLADO_PORTA_STATUS = 0x64;
constexpr uint16_t TECLADO_PORTA_COMANDO = 0x64;

// Bits do registrador de status do 8042
constexpr uint8_t TECLADO_STATUS_SAIDA_CHEIA = 0x01;
constexpr uint8_t TECLADO_STATUS_ENTRADA_CHEIA = 0x02;

// Comandos e parâmetros aceitos pelo teclado
constexpr uint8_t TECLADO_CMD_DEFINIR_LEDS = 0xED;
constexpr uint8_t TECLADO_CMD_TAXA_REPETICAO = 0xF3;
constexpr uint8_t TECLADO_LED_CAPS_LOCK = 0x04;
constexpr uint8_t TECLADO_LEDS_APAGADOS = 0x00;
constexpr uint8_t TECLADO_TAXA_REPETICAO_PADRAO = 0x00;

/*
 * Scancodes do conjunto 1: o bit mais significativo indica tecla liberada e os
 * sete bits restantes identificam a tecla.
 */
constexpr uint8_t TECLADO_BIT_LIBERACAO = 0x80;
constexpr uint8_t TECLADO_MASCARA_SCANCODE = 0x7F;
constexpr size_t TECLADO_TOTAL_SCANCODES = 128;

// Faixa de caracteres que o console consegue imprimir direto na tela
constexpr uint8_t ASCII_IMPRIMIVEL_MIN = ' ';
constexpr uint8_t ASCII_IMPRIMIVEL_MAX = 127;

// Tamanho dos caminhos de arquivo guardados no estado do teclado
constexpr size_t TECLADO_TAM_CAMINHO = 50;

/*
 * Letras acentuadas na code page 437, usada pela VGA em modo texto.
 * Referência: IBM PC code page 437.
 */
constexpr uint8_t CP437_A_AGUDO = 0xA0;       // á
constexpr uint8_t CP437_E_AGUDO = 0x82;       // é
constexpr uint8_t CP437_A_CRASE = 0x85;       // à
constexpr uint8_t CP437_I_CRASE = 0x8D;       // ì
constexpr uint8_t CP437_O_CRASE = 0x95;       // ò
constexpr uint8_t CP437_U_CRASE = 0x97;       // ù
constexpr uint8_t CP437_A_CIRCUNFLEXO = 0x83; // â
constexpr uint8_t CP437_E_CIRCUNFLEXO = 0x88; // ê
constexpr uint8_t CP437_I_CIRCUNFLEXO = 0x8C; // î
constexpr uint8_t CP437_O_CIRCUNFLEXO = 0x93; // ô
constexpr uint8_t CP437_U_CIRCUNFLEXO = 0x96; // û
constexpr uint8_t CP437_A_TREMA = 0x84;       // ä
constexpr uint8_t CP437_E_TREMA = 0x89;       // ë
constexpr uint8_t CP437_I_TREMA = 0x8B;       // ï
constexpr uint8_t CP437_O_TREMA = 0x94;       // ö
constexpr uint8_t CP437_U_TREMA = 0x81;       // ü

/*
 * Estado do teclado de um cliente do console. É salvo quando o processo sai de
 * foreground e restaurado quando ele volta.
 */
struct StatusTeclado {
    Lista<uint8_t> lista1;
    Lista<uint8_t> lista2;
    int32_t teclado_ativado;
    int32_t ecoamento;
    int32_t modo_canonico;
    PID tec_pid_foreground;
    char arquivo[TECLADO_TAM_CAMINHO];
};

extern PID tec_pid_foreground;

void tec_inicializar();
int32_t tec_tratar_pressionamento();
void evento_teclado(uint8_t tecla, int32_t ctrl, int32_t alt, int32_t shift);
void tec_atender_solicitacao(PID pid, char* arq);
void tec_alterar_estado(PID pid, int32_t novo_ecoamento, int32_t novo_modo_canonico);
void tec_alterar_processo_foreground(StatusTeclado* status);
void tec_recuperar_status(StatusTeclado* status);

#endif
