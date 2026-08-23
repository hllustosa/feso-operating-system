#ifndef CONSOLE_HPP
#define CONSOLE_HPP

#include "hal/tipos.hpp"
#include "teclado.h"
#include "video.h"

// Portas de mensagem em que o servidor do console escuta
constexpr uint32_t CONSOLE_IRQ_TECLADO = 1;
constexpr uint32_t CONSOLE_PORTA_SERVIDOR = 80;

/*
 * Tamanho da área de mensagem do sistema de troca de mensagens.
 * Fixado pelo kernel: ver receber_msg() em lib/include/sistema.h.
 */
constexpr size_t TAM_MSG_IPC = 100;

/*
 * Tamanho dos caminhos dentro de BlocoConsole. Faz parte do layout enviado
 * pelos clientes: qualquer mudança precisa acompanhar lib/io.cpp.
 */
constexpr size_t BLOCO_TAM_CAMINHO = 35;

// Tamanho dos caminhos guardados no registro de cada cliente
constexpr size_t CLIENTE_TAM_CAMINHO = 50;

// Prefixo dos arquivos de backup de terminal (um por cliente)
constexpr const char* CONSOLE_PREFIXO_TERMINAL = "/dev/tty";

// Base usada na conversão de números para texto
constexpr int32_t BASE_DECIMAL = 10;

/*
 * Bloco de solicitação enviado pelos clientes na porta do servidor.
 * O layout é compartilhado com a biblioteca de usuário (lib/io.cpp) e por isso
 * é empacotado: não reordenar nem trocar as larguras dos campos.
 */
struct BlocoConsole {
    uint32_t codigo;
    PID pid;
    uint32_t param1, param2;
    uint32_t tam;
    uint8_t in[BLOCO_TAM_CAMINHO];
    uint8_t out[BLOCO_TAM_CAMINHO];

} __attribute__((packed));

/*
 * Registro interno de um cliente do console. Guarda os arquivos de entrada e
 * saída e o estado de vídeo e de teclado usado quando o cliente está em
 * foreground.
 */
struct Cliente {
    PID pid;
    uint8_t in[CLIENTE_TAM_CAMINHO];
    uint8_t out[CLIENTE_TAM_CAMINHO];
    uint8_t ativo;
    uint8_t atualizado;
    StatusVideo* status;
    StatusTeclado* tec_status;
};

void alterar_processo_foreground();
void adicionar_solicitacao(char* msg, int32_t id_msg);
void remover_cliente(char* msg);
void tratar_solicitacao();

#endif
