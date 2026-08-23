#ifndef _SISTEMA
#define _SISTEMA

#include "hal/tipos.hpp"

#define NULL 0

#define INFO_PROCESSOS 1
#define INFO_MENSAGENS 2
#define INFO_MEMORIA 3
#define INFO_VFS 4

/*
 * Tamanho máximo do nome de um arquivo no VFS. Casa com MAX_TAM_ARQ em
 * kernel/virtual_fs/virtual_fs.h: InfoArquivo é preenchida pelo kernel.
 */
constexpr size_t TAM_MAX_NOME_ARQUIVO = 15;

/*
 * Enchimento que completa InfoArquivo até o tamanho que o kernel escreve
 * (ver ArqInfo em kernel/virtual_fs/virtual_fs.h).
 */
constexpr size_t TAM_ENCHIMENTO_INFO_ARQUIVO = 60;

/*
 * Tamanho dos campos de texto (caminhos, nomes e mensagens) dentro dos blocos
 * que viajam na área de mensagem do IPC.
 */
constexpr size_t TAM_TEXTO_BLOCO = 80;

// constantes sistema de troca de mensagems
const int32_t MSG_COMUM = -1;
const int32_t MSG_IRQ = -2;
const int32_t MSG_EVT = -3;
const int32_t MSG_QLQR_PORTA = -1;
const int32_t NAO_HA_MSGS = 0;
const int32_t MSG_SUCESSO = 1;
const int32_t MSG_ERR_PROC_NAO_EXISTE = 5;
const int32_t MSG_ERR_PORTA_NAO_ATIVA = 6;
const int32_t MSG_ERR_PORTA_OCUPADA = 7;

// porta para mensagens do kernel
const int32_t KERNEL_PORTA_PROC_CRIADO = 20;
const int32_t KERNEL_PORTA_PROC_DESTRUIDO = 21;
const int32_t KERNEL_PORTA_ALOCADA = 22;
const int32_t KERNEL_PORTA_DESALOCADA = 23;
const int32_t KERNEL_PORTA_VFS = 24;
const int32_t KERNEL_PORTA_EXCEPTION = 25;

// constantes do sistem de arquivos
const int32_t VFS_SUCESSO = 1;
const int32_t VFS_ARQUIVO_EXTERNO = -2;
const int32_t VFS_EOF = -2;
const int32_t VFS_POSICAO_INVALIDA = -5;
const int32_t VFS_ARQUIVO_FECHADO = -6;
const int32_t VFS_ARQUIVO_ABERTO = -7;
const int32_t VFS_DIR_NAO_ENCONTRADO = -8;
const int32_t VFS_SEM_PERMISSAO = -9;
const int32_t VFS_ERR_TAM_MAX_DIR = -10;
const int32_t VFS_ERR_ARQ_NAO_ENCONTRADO = -11;
const int32_t VFS_NOME_INVALIDO = -12;
const int32_t VFS_TENTATIVA_ESCREVER_PASTA = -13;

const int32_t VFS_BLOCO_ABRIR = 1;
const int32_t VFS_BLOCO_LER = 2;
const int32_t VFS_BLOCO_ESCREVER = 3;
const int32_t VFS_BLOCO_EXCLUIR = 4;
const int32_t VFS_BLOCO_FECHAR = 5;

const int32_t VFS_ARQ = 0;
const int32_t VFS_DIR = 1;
const int32_t VFS_MNT = 2;
const int32_t VFS_MNT_DIR = 3;
const int32_t VFS_MNT_ABERTO = 4;

// constantes da gerência de processos
const int32_t PROC_SUCESSO = 1;
const int32_t PROC_FORMATO_INVALIDO = 2;
const int32_t PROC_SEM_MEMORIA = 3;

// struct de eventos do sistema operacional
struct Evento {
    char num;
    int32_t param1;
    int32_t param2;
    char dados[TAM_TEXTO_BLOCO];
};

/*
 * Metadados de um nó do VFS devolvidos por obter_info_arq(). O layout é
 * compartilhado com o kernel (ver Arquivo em kernel/virtual_fs/virtual_fs.h) e por isso é
 * empacotado: não reordenar campos nem trocar as larguras.
 */
struct InfoArquivo {
    uint8_t nome[TAM_MAX_NOME_ARQUIVO];
    uint32_t offset;
    uint32_t tamanho;
    uint32_t tamanho_em_disco;
    DESCRITOR pai;
    uint32_t tipo;
    DESCRITOR descritor;
    uint32_t porta_servidor;
    uint32_t flags;
    PID aberto_por;
    char enchimento[TAM_ENCHIMENTO_INFO_ARQUIVO];
} __attribute__((packed));

/*
 * Solicitação enviada ao servidor do sistema de arquivos que atende um nó
 * montado. Empacotado porque viaja dentro da área de mensagem do IPC.
 */
struct BlocoVfs {
    uint32_t cod;
    PID pid;
    DESCRITOR descritor;
    uint8_t param1;
    uint8_t param2;
    uint8_t nome[TAM_TEXTO_BLOCO];

} __attribute__((packed));

// para comunicação com o servidor do shell
struct BlocoShell {
    PID pid;
    char arquivo[TAM_TEXTO_BLOCO];
};

struct BlocoResposta {
    int32_t retorno;
    char msg[TAM_TEXTO_BLOCO];
};

// informação do kernel
extern "C" void obter_info_kernel(uint8_t* arquivo, int32_t codigo);

// executar operações do sistema
void sistema(char* comando, BlocoResposta* br);

// gerência de memória
extern "C" int32_t sbk(uint32_t tam);
void* kmalloc(size_t nbytes);
void free(void* ap);

// sistema de troca de mensagens
extern "C" int32_t enviar_msg(uint32_t porta, uint8_t* mensagem);
extern "C" int32_t enviar_msg_pid(PID pid, uint8_t* mensagem);
extern "C" int32_t enviar_receber_msg(uint32_t porta, uint8_t* mensagem);
extern "C" int32_t escutar_porta(uint32_t porta);
extern "C" int32_t receber_msg(uint8_t mensagem[100], int32_t porta);

/*
 * Modos aceitos por abrir(). Os códigos são interpretados por Vfs::_abrir()
 * em kernel/virtual_fs/virtual_fs.cpp.
 */
constexpr char VFS_MODO_CRIAR = 'a';           // cria o arquivo, ou zera o existente
constexpr char VFS_MODO_ABRIR_EXISTENTE = 'b'; // abre; falha se o arquivo não existir
constexpr char VFS_MODO_ABRIR_OU_CRIAR = 'A';  // abre; cria o arquivo se não existir
constexpr char VFS_MODO_DIRETORIO = 'd';       // abre; falha se o diretório não existir
constexpr char VFS_MODO_CRIAR_DIRETORIO = 'D'; // cria o diretório

// sistema de arquivos
extern "C" int32_t _abrir(uint8_t* caminho, char modo, uint32_t* servidor);
extern "C" int32_t _ler(DESCRITOR descritor, uint8_t* buffer, uint32_t tam);
extern "C" int32_t _escrever(DESCRITOR descritor, uint8_t* buffer, uint32_t tam);
extern "C" int32_t _buscar(DESCRITOR descritor, uint32_t pos);
extern "C" int32_t _excluir(DESCRITOR descritor);
extern "C" int32_t _fechar(DESCRITOR descritor);
extern "C" int32_t _obter_info_arq(DESCRITOR descritor, uint8_t* dados);
extern "C" int32_t _adicionar_no(uint8_t* nome, uint32_t tamanho, DESCRITOR* novo_descritor,
                                 int32_t porta_servidor);
extern "C" int32_t _montar_no(DESCRITOR novo_descritor);
extern "C" int32_t _remover_no(DESCRITOR novo_descritor);

// wrappers em c++
int32_t abrir(uint8_t* caminho, char modo);
int32_t ler(DESCRITOR descritor, uint8_t* buffer, uint32_t tam);
int32_t escrever(DESCRITOR descritor, uint8_t* buffer, uint32_t tam);
int32_t buscar(DESCRITOR descritor, uint32_t pos);
int32_t excluir(DESCRITOR descritor);
int32_t fechar(DESCRITOR descritor);
int32_t obter_info_arq(DESCRITOR descritor, uint8_t* dados);
int32_t adicionar_no(uint8_t* nome, uint32_t tamanho, DESCRITOR* novo_descritor,
                     int32_t porta_servidor);
int32_t montar_no(DESCRITOR novo_descritor);
int32_t remover_no(DESCRITOR novo_descritor);

// processos
extern "C" int32_t _executar(uint8_t* nome, uint32_t argc, uint8_t* args, DESCRITOR descritor);
extern "C" int32_t _obter_pid(PID pid_thread);
extern "C" void sair(void);
extern "C" void finalizar_proceso(PID pid);
extern "C" int32_t criar_thread(uint32_t entrada);
int32_t executar(uint8_t* caminho, uint32_t argc, uint8_t* args);
int32_t obter_pid(void);
int32_t obter_pid(PID pid_thread);

#endif