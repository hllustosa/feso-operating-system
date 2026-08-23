#include "mensagem.h"
#include "processo.h"
#include "memoria.h"
#include "smp.h"
#include "virtual_fs.h"
#include "util.h"
#include "hal/cpu_context.hpp"
#include "hal/interrupt.hpp"

// declaração da instância global da classe entregador
Entregador entregador;

// função para notificar o entregador das IRQS
extern "C" void notificar(hal::ContextoCpu* ctx) {
    entregador.notificar_irq(ctx, hal::irq_de_contexto(ctx));
}

// Inicializa o entregador
void Entregador::inicializar() {
    mutex = 0;
    id_dono = -1;
    rec_num = 6;
    portas.rec_num = 7;
    portas_alocadas.rec_num = 8;

    // instalando função para notificar IRQ
    for (NUMERO_IRQ i = 0; i < hal::QTD_IRQS; i++) {
        hal::irq_instalar(i, notificar);
    }
}

uint32_t cpu = 0;

// Método que serve para notificar o entregador em caso de IRQ
void Entregador::notificar_irq(hal::ContextoCpu* ctx, NUMERO_IRQ irq_num) {
    // Obtendo porta referente a IRQ
    Porta& p = portas[irq_num];

    // Verificando a ser a porta foi alocada por algum processo
    if (&p != NULL) {
        // Criando Mensagem com conteúdo IRQ
        uint8_t msg[TAM_MAX_MSG] = "IRQ";

        // Enviando uma mensagem para o processo
        tratar_envio_pid(KERNEL_MSG, p.pid_responsavel, MSG_IRQ, msg);

        // Executado nova thread
        escalonador.executar_prox_thread(ctx);
    } else if ((irq_num == 0 || irq_num == 2) && escalonador.escalonamento_ativo) {
        // IRQ 0 (Timer), executar o escalonador
        escalonador.executar_prox_thread(ctx);
    }
}

// Método que serve para notificar o entregador em caso de evento do kernel
void Entregador::notificar_evento(char* dados, int32_t evt_num) {
    Lista<PID> pids_remover;

    // Adicionando a Lista de listeners correspondente a porta
    switch (evt_num) {
    case KERNEL_PORTA_PROC_CRIADO:
        kernel_listeners = kernel_listeners_evt_proc_criado;
        break;
    case KERNEL_PORTA_PROC_DESTRUIDO:
        kernel_listeners = kernel_listeners_evt_proc_destruido;
        break;
    case KERNEL_PORTA_ALOCADA:
        kernel_listeners = kernel_listeners_evt_porta_alocada;
        break;
    case KERNEL_PORTA_DESALOCADA:
        kernel_listeners = kernel_listeners_evt_porta_desalocada;
        break;
    case KERNEL_PORTA_VFS:
        kernel_listeners = kernel_listeners_evt_vfs;
        break;
    case KERNEL_PORTA_EXCEPTION:
        kernel_listeners = kernel_listeners_exception;
        break;
    }

    // Varrendo lista de listeners para o evento
    for (size_t i = 0; i < kernel_listeners.tamanho(); i++) {
        tratar_envio_pid(KERNEL_MSG, kernel_listeners[i], MSG_EVT,
                         reinterpret_cast<uint8_t*>(dados));
    }

    // Removendo Listeners, caso seja necessário
    for (size_t i = 0; i < pids_remover.tamanho(); i++) {
        kernel_listeners.remover(pids_remover[i]);
    }

    pids_remover.limpar();
}

// Método para acessar os dados de uma porta
Porta& Entregador::obter_porta(uint32_t num) {
    return portas[num];
}

// Método para adicionar listener de evento do kernel
int32_t Entregador::adicionar_listener(PID pid, uint32_t porta) {
    // Verificando se não é uma porta utilizada pelo kernel
    if ((porta < KERNEL_PORTA_LIM_INF) || (porta > KERNEL_PORTA_LIM_SUP)) {
        Porta& _p = portas[porta];

        // caso já exista algum processo escutando a porta
        if (&_p != NULL) {
            Thread& t = escalonador.obter_thread(_p.pid_responsavel);

            if (&t != NULL) {
                return MSG_ERR_PORTA_OCUPADA;
            } else {
                _p.pid_responsavel = pid;
                if (porta == PORTA_CONSOLE) {
                    escalonador.liberar_usuarios();
                }
                return MSG_SUCESSO;
            }

        } else {
            // declarando nova porta
            Porta p;
            p.numero = porta;
            p.pid_responsavel = pid;

            // adicionando a lista
            portas.adicionar(p.numero, p);

            // criando evento
            Evento evt;
            evt.num = KERNEL_PORTA_ALOCADA;
            evt.param1 = pid;
            evt.param2 = porta;

            // notificando execução
            char msg[100];
            memcpy(msg, (char*)&evt, sizeof(Evento));
            notificar_evento(msg, KERNEL_PORTA_ALOCADA);
            portas_alocadas.adicionar(porta);

            if (porta == PORTA_CONSOLE) {
                escalonador.liberar_usuarios();
            }

            return MSG_SUCESSO;
        }
    } else {
        // Adicionando a Lista de listeners correspondente a porta
        switch (porta) {
        case KERNEL_PORTA_PROC_CRIADO:
            kernel_listeners_evt_proc_criado.adicionar(pid);
            break;
        case KERNEL_PORTA_PROC_DESTRUIDO:
            kernel_listeners_evt_proc_destruido.adicionar(pid);
            break;
        case KERNEL_PORTA_ALOCADA:
            kernel_listeners_evt_porta_alocada.adicionar(pid);
            break;
        case KERNEL_PORTA_DESALOCADA:
            kernel_listeners_evt_porta_desalocada.adicionar(pid);
            break;
        case KERNEL_PORTA_VFS:
            kernel_listeners_evt_vfs.adicionar(pid);
            break;
        case KERNEL_PORTA_EXCEPTION:
            kernel_listeners_exception.adicionar(pid);
            break;
        }

        return MSG_SUCESSO;
    }
}

// Remove listener de uma determinada porta
void Entregador::remover_listener(uint32_t porta) {
    // criando evento
    Evento evt;
    evt.num = KERNEL_PORTA_DESALOCADA;
    evt.param1 = porta;

    // notificando exceção
    char msg[100];
    memcpy(msg, (char*)&evt, sizeof(Evento));
    notificar_evento(msg, KERNEL_PORTA_DESALOCADA);

    // removendo listener da porta
    portas.remover(porta);
}

// envio de mensagem assíncrona para um pid
int32_t Entregador::tratar_envio_pid(PID pid_origem, PID pid_destino, int32_t tipo,
                                     uint8_t msg[TAM_MAX_MSG]) {
    // enviar mensagem
    Mensagem m;
    m.pid_remetente = pid_origem;
    m.tipo = tipo;
    m.sinalizar_recebimento = 0;
    memcpy(m.conteudo, msg, sizeof(char) * TAM_MAX_MSG);

    // adicionando mensagem
    if (escalonador.adicionar_mensagem(pid_destino, m)) {
        return MSG_SUCESSO;
    } else {
        return MSG_ERR_PROC_NAO_EXISTE;
    }
}

// Envio de Mensagem Síncrona para uma porta
int32_t Entregador::tratar_envio(hal::ContextoCpu* ctx, PID pid, uint32_t porta, int32_t sinalizar,
                                 uint8_t msg[TAM_MAX_MSG]) {
    // obtendo porta
    Porta& p = portas[porta];

    // Verificando se a porta já foi alocada
    if (&p != NULL) {
        // criando uma nova mensagem
        Mensagem m;
        m.pid_remetente = pid;
        m.tipo = MSG_COMUM;
        m.sinalizar_recebimento = sinalizar;
        memcpy(m.conteudo, msg, sizeof(char) * TAM_MAX_MSG);
        m.porta_destino = porta;

        // adicionando mensagem a fila de mensagens da thread
        if (escalonador.adicionar_mensagem(p.pid_responsavel, m)) {
            // se a mensagem não for originária do KERNEL
            if (pid != KERNEL_MSG) {
                // colocando thread atual em espera
                escalonador.colocar_thread_atual_em_espera();
            }

            // alternar thread
            escalonador.executar_prox_thread(ctx);

            // retorando sucesso
            return MSG_SUCESSO;
        } else {
            // removendo porta
            portas.remover(p.numero);
            return MSG_ERR_PROC_NAO_EXISTE;
        }
    } else {
        return MSG_ERR_PORTA_NAO_ATIVA;
    }
}

// Recebimento de Mensagem Síncrona em uma porta
int32_t Entregador::tratar_recebimento(hal::ContextoCpu* ctx, PID pid, uint8_t* msg,
                                       int32_t porta) {
    PID pid_resp = -1;

    // Obtendo thread atual
    Porta& p = portas[porta];

    // verificando se a porta é válida
    if (&p != NULL) {
        pid_resp = p.pid_responsavel;
    }

    // Obtendo última mensagem
    Mensagem& m = escalonador.obter_mensagem(pid, porta, pid_resp);

    // Se a referência for nula, não há mensagens
    if (&m != NULL) {
        // acordando processo que emitiu a mensagem, caso este tenha solicitado
        if (m.sinalizar_recebimento && m.pid_remetente != 0) {
            escalonador.acordar_thread(m.pid_remetente);
        }

        // copiando mensagem para espaço de endereçamento do processo
        memcpy(msg, m.conteudo, 100);

        if (m.tipo != MSG_COMUM) {
            hal::contexto_definir_retorno(ctx, static_cast<uint32_t>(m.tipo));
        } else {
            hal::contexto_definir_retorno(ctx, m.pid_remetente);
        }

        return m.tipo;
    } else {
        // colocando processo atual em espera
        escalonador.colocar_thread_atual_em_espera();

        hal::contexto_definir_retorno(ctx, 0);

        // alternar processo
        escalonador.executar_prox_thread(ctx);

        return NAO_HA_MSGS;
    }
}

// Obtém lista de Portas e seus respectivos processos responsóveis
void Entregador::obter_info(char* arq) {
    DESCRITOR descritor;
    char linha[150];

    virtual_fs.abrir(arq, 'a', &descritor);

    struct Port {
        PID pid;
        uint32_t porta;
    };

    for (size_t i = 0; i < portas_alocadas.tamanho(); i++) {
        Porta& p = portas[portas_alocadas[i]];

        if (&p != NULL) {
            Port info_porta;
            info_porta.pid = p.pid_responsavel;
            info_porta.porta = p.numero;

            virtual_fs.escrever(descritor, (char*)&info_porta, sizeof(Port));
        }
    }

    virtual_fs.fechar(descritor);
}
