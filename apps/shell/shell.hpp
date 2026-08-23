#ifndef APPS_SHELL_HPP
#define APPS_SHELL_HPP

#include "hal/tipos.hpp"

/*
 * Shell do feSO: lê uma linha do teclado, separa comando e parâmetros nos
 * espaços em branco e chama a função correspondente.
 */

// Quantidade de comandos reconhecidos (ver lista_comandos em shell.cpp).
constexpr int32_t QTD_COMANDOS = 15;

// Comando + parâmetros de uma linha já separada, e tamanho de cada pedaço.
constexpr int32_t QTD_PARAM = 10;
constexpr int32_t TAM_PARAM = 100;

// O comando "ajuda" não descreve a si mesmo, por isso uma linha a menos.
constexpr int32_t QTD_LINHAS_AJUDA = QTD_COMANDOS - 1;

// Caminhos e linhas de texto manipulados pelos comandos.
constexpr size_t TAM_CAMINHO = 100;
constexpr size_t TAM_LINHA = 512;
constexpr size_t TAM_NOME_EXECUTAVEL = 256;
constexpr size_t TAM_PARAMETROS = 512;

// Linha de texto lida de /dev/info_kernel.
constexpr size_t TAM_LINHA_INFO = 100;

// Bloco usado na leitura de arquivos e de listagens de diretório.
constexpr size_t TAM_BLOCO_DISCO = 512;

// Largura reservada ao nome do arquivo na saída de "listar".
constexpr int32_t COLUNA_TAMANHO_ARQUIVO = 20;

// Base usada nas conversões de número para texto.
constexpr int32_t BASE_DECIMAL = 10;

// A partir deste tamanho, "listar" mostra o arquivo em kB em vez de bytes.
constexpr uint32_t BYTES_POR_KB = 1024;

// Arquivo virtual em que o kernel publica as informações pedidas.
constexpr const char* CAMINHO_INFO_KERNEL = "/dev/info_kernel";

// Diretório em que o shell começa.
constexpr const char* DIRETORIO_RAIZ = "/";

enum class CodigoComando : int32_t {
    DESCONHECIDO = -1,
    EXEC,
    NOVO,
    NOVA_PASTA,
    LISTAR,
    REMOVER,
    COPIAR,
    IR,
    VOLTAR,
    RENOMEAR,
    PROC,
    PORTAS,
    MEM,
    AJUDA,
    LIMPAR,
    FINALIZAR
};

/*
 * Registro de processo lido de /dev/info_kernel. O layout é o que o kernel
 * escreve (ver INFO_PROCESSOS em kernel/), por isso não reordenar campos.
 */
constexpr size_t TAM_NOME_PROCESSO = 40;

struct InfoProcesso {
    PID pid;
    char nome[TAM_NOME_PROCESSO];
    int32_t threads;
    int32_t tamanho;
};

// Registro de porta de mensagens lido de /dev/info_kernel.
struct InfoPorta {
    PID pid;
    int32_t porta;
};

enum class ResultadoCopia : int8_t { SUCESSO, FALHA };

// Interpretação da linha digitada
void analisar_comando(char* comando);
void executar_comando(char cmd[QTD_PARAM][TAM_PARAM]);

// Comandos
void exec(char cmd[QTD_PARAM][TAM_PARAM]);
void novo(char cmd[QTD_PARAM][TAM_PARAM]);
void nova_pasta(char cmd[QTD_PARAM][TAM_PARAM]);
void listar(char cmd[QTD_PARAM][TAM_PARAM]);
void remover(char cmd[QTD_PARAM][TAM_PARAM]);
ResultadoCopia copiar(char cmd[QTD_PARAM][TAM_PARAM]);
void ir(char cmd[QTD_PARAM][TAM_PARAM]);
void voltar(char cmd[QTD_PARAM][TAM_PARAM]);
void renomear(char cmd[QTD_PARAM][TAM_PARAM]);
void proc(char cmd[QTD_PARAM][TAM_PARAM]);
void portas(char cmd[QTD_PARAM][TAM_PARAM]);
void mem(char cmd[QTD_PARAM][TAM_PARAM]);
void ajuda(char cmd[QTD_PARAM][TAM_PARAM]);
void limpar(char cmd[QTD_PARAM][TAM_PARAM]);
void finalizar(char cmd[QTD_PARAM][TAM_PARAM]);

#endif
