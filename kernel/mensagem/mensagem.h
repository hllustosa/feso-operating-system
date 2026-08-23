#ifndef _MENSAGEM
#define _MENSAGEM

#include "hal/cpu_context.hpp"
#include "hal/tipos.hpp"
#include "avl.h"
#include "lista.h"
#include "util.h"

#define PROC_CRIADO 0
#define PROC_DESTRUIDO 1

#define KERNEL_MSG 0
#define KERNEL_PORTA_LIM_INF 20
#define KERNEL_PORTA_LIM_SUP 40

#define KERNEL_PORTA_PROC_CRIADO 20
#define KERNEL_PORTA_PROC_DESTRUIDO 21
#define KERNEL_PORTA_ALOCADA 22
#define KERNEL_PORTA_DESALOCADA 23
#define KERNEL_PORTA_VFS 24
#define KERNEL_PORTA_EXCEPTION 25

/* Porta do servidor de console; ao ser alocada, libera threads de usuário. */
constexpr uint32_t PORTA_CONSOLE = 80;

/**
 * Constantes para os tipos de mensagens.
 */
constexpr int32_t MSG_COMUM = -1;
constexpr int32_t MSG_IRQ = -2;
constexpr int32_t MSG_EVT = -3;
constexpr int32_t MSG_QLQR_PORTA = -1;
constexpr int32_t NAO_HA_MSGS = 0;
constexpr int32_t MSG_SUCESSO = 1;
constexpr int32_t MSG_ERR_PROC_NAO_EXISTE = 5;
constexpr int32_t MSG_ERR_PORTA_NAO_ATIVA = 6;
constexpr int32_t MSG_ERR_PORTA_OCUPADA = 7;

#define TAM_MAX_MSG 100
#define TAM_BUFFER_EVENTO 80

/**
 * Struct que representa eventos do sistema operacional.
 */
struct Evento {
    char num;                      /*!<Número do evento. */
    int32_t param1;                /*!<Parâmetro 1 do evento. */
    int32_t param2;                /*!<Parâmetro 2 do evento. */
    char dados[TAM_BUFFER_EVENTO]; /*!<Buffer com os dados. */
};

/**
 * Struct que representa uma porta para a troca de mensagens.
 */
struct Porta {
    uint32_t numero;     /*!<Número da porta. */
    PID pid_responsavel; /*!<Pid do processo servidor que alocou a porta. */
};

/**
 * Struct que representa uma mensagem .
 */
struct Mensagem {
    int32_t sinalizar_recebimento; /*!<Valor lógico para indicar se o recebimento da mensagem deve
                                   ser sinalizado ao emissor. */
    int32_t tipo;           /*!<Tipo da mensagem dada pelas constantes no começo do arquivo. */
    PID pid_remetente;      /*!<PID do processo de origem.. */
    uint32_t porta_destino; /*!<Número da porta de destino. */
    uint8_t conteudo[TAM_MAX_MSG]; /*!<Buffer com conteúdo da mensagem. */
};

/**
 * Esta classe é responsável pelo sistema de troca de mensagens. Através dela ocorrem os envios e
 * recebimentos de mensagens entre threads e processos. É ela a responsável por notificar os
 * processos listeners dos eventos do Kernel. E também por informar aos processos que interrupções
 * ocorreram.
 */
class Entregador : public Recurso {
    Lista<PID> kernel_listeners; /*!<Lista de processos listeners de todos os eventos do kernel. */
    Lista<PID> kernel_listeners_evt_proc_criado;      /*!<Lista de processos listeners do evento de
                                                          criação de processos. */
    Lista<PID> kernel_listeners_evt_proc_destruido;   /*!<Lista de processos listeners do evento de
                                                          remoção de processos. */
    Lista<PID> kernel_listeners_evt_porta_alocada;    /*!<Lista de processos listeners do evento de
                                                          porta alocada. */
    Lista<PID> kernel_listeners_evt_porta_desalocada; /*!<Lista de processos listeners do evento de
                                                          porta desalocada. */
    Lista<PID>
        kernel_listeners_evt_vfs; /*!<Lista de processos listeners de eventos relativos ao VFS. */
    Lista<PID> kernel_listeners_exception; /*!<Lista de processos listeners de evetos relativos à
                                               exceções. */
    Arvore<Porta> portas;                  /*!<Estrutura contendo dados sobre as portas alocadas. */
    Lista<uint32_t> portas_alocadas;       /*!<Lista de portas alocadas atualmente. */

  public:
    /**
     * Inicializa o sistema de troca de mensagens e registra o manipulador de IRQ
     * global para notificar as portas 0–15.
     */
    void inicializar();

    /**
     *Método executado sempre que uma IRQ ocorre.  As portas com números entre 0 e 15 são reservadas
     *para IRQs, de forma que o processo (obrigatoriamente um servidor) que alocou portas dentro
     **dessa faixa recebem uma mensagem sempre que a IRQ com o número da porta alocada ocorre. Esse
     *método verifica se existe uma thread que tenha alocado a porta e envia uma mensagem para essa
     **thread.
     */
    void notificar_irq(hal::ContextoCpu* ctx, NUMERO_IRQ irq_num);

    /**
     *Método executado sempre que algum evento ocorre do Kernel ocorre.  O método consulta as listas
     *de listeners e envia uma mensagem para cada processo contido na lista de listeners referente
     *ao 	 *evento ocorrido.
     */
    void notificar_evento(char* dados, int32_t evt_num);

    /**
     *Obtém os dados da porta com base em seu número.
     */
    Porta& obter_porta(uint32_t num);

    /**
     *Aloca a porta cujo número é indicado pelo parâmetro porta para thread indicada pelo parâmetro
     *PID. Apenas processos servidores podem alocar portas abaixo do número 1000.
     */
    int32_t adicionar_listener(PID pid, uint32_t porta);

    /**
     *Desaloca a porta cujo número é especificado pelo parâmetro porta.
     */
    void remover_listener(uint32_t porta);

    /**
     *Envia uma mensagem com o conteúdo da cadeia indicada pelo parâmetro msg da thread especificada
     *pelo parâmetro pid_origem, para a thread especificada pelo parâmetro pid_destino. O envio de
     **mensagens diretamente para um PID é não bloqueante, de forma que o processo que envia a
     *mensagem não tem seu estado alterado para em espera. Já a thread de destino tem seu estado
     *alterado 		*para pronto, caso ela esteja em estado de espera. O parâmetro indica se a
     *mensagem é uma IRQ, evento do Kernel, ou mensagem convencional.
     */
    int32_t tratar_envio_pid(PID pid_origem, PID pid_destino, int32_t tipo,
                             uint8_t msg[TAM_MAX_MSG]);

    /**
     *Envia uma mensagem contida no parâmetro msg, da thread especificada pelo parâmetro pid, para a
     *porta cujo número é indicado pelo parâmetro porta. O método encaminha a mensagem para a thread
     **responsável pela porta de destino. A thread remetente da mensagem é bloqueada, e entra em
     *estado de espera, e uma nova thread é executada. A thread de destino é acordada tendo seu
     *estado 		*alterado para pronto. A variável sinalizar indica se a thread remetente deve
     *ser acordada no momento em que thread de destino executada uma chamada "receber" ao sistema
     *operacional.
     */
    int32_t tratar_envio(hal::ContextoCpu* ctx, PID pid, uint32_t porta, int32_t sinalizar,
                         uint8_t msg[TAM_MAX_MSG]);

    /**
     *Verifica se a thread especificada pelo parâmetro pid possui em sua lista de mensagens alguma
     *mensagem provinda da porta indicada pelo parâmetro porta. Caso haja, o conteúdo da mensagem é
     **copiada para posição de memória especificado pelo parâmetro mensagem. Caso não existam
     *mensagens, o estado da thread é alterado para em espera.
     */
    int32_t tratar_recebimento(hal::ContextoCpu* ctx, PID pid, uint8_t* msg, int32_t porta);

    /**
     *Armazena no arquivo especificado pelo parâmetro arq, uma lista contendo as portas alocadas, e
     *suas respectivas threads.
     */
    void obter_info(char* arq);
};

/**
 * Variável global para o módulo entregador.
 */
extern Entregador entregador;

#endif
