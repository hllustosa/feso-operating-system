#include "escalonador.hpp"
#include "carregar_processo.hpp"
#include "mensagem.h"
#include "util.h"
#include "hal/cpu.hpp"

Escalonador escalonador;

void Escalonador::inicializar() {
    mutex = 0;
    id_dono = -1;
    prox_pid = 1;
    rec_num = 8;
    threads.rec_num = 1;
    processos.rec_num = 2;
    usuarios_habilitados = 0;

    memset((char*)thread_em_execucao, 0, sizeof(int32_t) * 16);
    escalonamento_ativo = 0;

    hal::cpu_habilitar_io_anel1();
}

void Escalonador::ativar() {
    escalonamento_ativo = 1;
}

void Escalonador::liberar_usuarios() {
    usuarios_habilitados = 1;
}

int32_t Escalonador::usuarios_estao_habilitados() const {
    return usuarios_habilitados;
}

int32_t Escalonador::adicionar_processo(uint8_t* nome, uint8_t* imagem, int32_t tipo, int32_t argc,
                                       char* args[]) {
    Processo novo_processo;

    int32_t retorno = carregar_processo(novo_processo, prox_pid, nome, imagem, tipo, argc, args);
    prox_pid++;

    if (retorno == PROC_SUCESSO) {
        novo_processo.pid_pai = obter_pid_em_execucao();
        processos.adicionar(novo_processo.pid, novo_processo);
        threads.adicionar(novo_processo.thread_inicial.pid, novo_processo.thread_inicial);

        if (novo_processo.tipo == Processo::USUARIO) {
            threads_prontas.adicionar(novo_processo.thread_inicial.pid);
        } else if (novo_processo.tipo == Processo::DRIVER) {
            drivers_prontos.adicionar(novo_processo.thread_inicial.pid);
        }

        if (escalonamento_ativo) {
            Evento evt;
            evt.num = KERNEL_PORTA_PROC_CRIADO;
            evt.param1 = novo_processo.pid;

            char msg[100];
            memcpy(msg, (char*)&evt, sizeof(Evento));
            entregador.notificar_evento(msg, KERNEL_PORTA_PROC_CRIADO);
        }
    }

    return retorno;
}

int32_t Escalonador::adicionar_thread(Processo& p, uint32_t ponto_entrada) {
    if (&p != NULL) {
        Thread nova_thread = p.criar_thread(prox_pid++, ponto_entrada, p.obter_nova_pilha());
        threads.adicionar(nova_thread.pid, nova_thread);

        if (nova_thread.tipo == Processo::USUARIO) {
            threads_prontas.adicionar(nova_thread.pid);
        } else if (nova_thread.tipo == Processo::DRIVER) {
            drivers_prontos.adicionar(nova_thread.pid);
        }

        return nova_thread.pid;
    }

    return 0;
}

void Escalonador::adicionar_idle(uint8_t* imagem) {
    Processo novo_processo;

    int32_t retorno =
        carregar_processo(novo_processo, prox_pid++, (uint8_t*)"idle", imagem, Processo::IDLE, 0,
                          NULL);

    if (retorno == PROC_SUCESSO) {
        processos.adicionar(novo_processo.pid, novo_processo);
        threads.adicionar(novo_processo.thread_inicial.pid, novo_processo.thread_inicial);
    }

    pid_idle = novo_processo.pid;
}

void Escalonador::eliminar_processo(PID pid) {
    eliminar_processo(processos[pid]);
}

void Escalonador::eliminar_processo(Processo& p) {
    if (&p != NULL) {
        Lista<PID> threads_tmp;
        PID pid = p.pid;

        for (uint32_t i = 0; i < p.threads.tamanho(); i++) {
            threads_tmp.adicionar(p.threads[i]);
        }

        for (uint32_t i = 0; i < threads_tmp.tamanho(); i++) {
            Thread& t = obter_thread(threads_tmp[i]);

            if (&t != NULL) {
                t.estado = Processo::FINALIZADO;
                eliminar_thread(t);
            }
        }

        threads_tmp.limpar();
        p.destruir();
        processos.remover(pid);
        up();

        Evento evt;
        evt.num = KERNEL_PORTA_PROC_DESTRUIDO;
        evt.param1 = pid;

        char msg[100];
        memcpy(msg, (char*)&evt, sizeof(Evento));
        entregador.notificar_evento(msg, KERNEL_PORTA_PROC_DESTRUIDO);
    }
}

void Escalonador::eliminar_thread(Thread& t) {
    if (&t != NULL) {
        Processo& p = processos[t.id_processo];
        if (&p != NULL) {
            for (int32_t i = 0; i < p.threads.tamanho(); i++) {
                if (p.threads[i] == t.pid) {
                    p.threads.remover(i);
                    break;
                }
            }
            p.pilhas_livres.adicionar(t.inicio_pilha);
        }

        t.destruir();
        threads.remover(t.pid);
    }
}

void Escalonador::executar_prox_thread(hal::ContextoCpu* ctx) {
    uint32_t id_processador = hal::cpu_obter_id();
    Thread& atual = threads[thread_em_execucao[id_processador]];

    if (!((thread_em_execucao[id_processador] == pid_idle) && (drivers_prontos.tamanho() == 0) &&
          (threads_prontas.tamanho() == 0) && (atual.estado == Processo::PRONTO))) {
        if (&atual != NULL) {
            if (atual.estado == Processo::PRONTO) {
                memcpy((uint8_t*)&atual.registradores, (uint8_t*)ctx, sizeof(hal::ContextoCpu));

                if (atual.tipo == Processo::USUARIO) {
                    threads_prontas.adicionar(atual.pid);
                } else if (atual.tipo == Processo::DRIVER) {
                    drivers_prontos.adicionar(atual.pid);
                }
            } else if (atual.estado == Processo::ESPERANDO) {
                memcpy((uint8_t*)&atual.registradores, (uint8_t*)ctx, sizeof(hal::ContextoCpu));
            }
        }

        Thread* prox;
        static uint32_t sched_rodada = 0;
        sched_rodada++;

        do {
            const int32_t tem_driver = drivers_prontos.tamanho() > 0;
            const int32_t tem_user =
                threads_prontas.tamanho() > 0 && usuarios_estao_habilitados();
            const int32_t prefer_user = tem_user && (!tem_driver || (sched_rodada % 2) == 0);

            if (tem_driver && !prefer_user) {
                thread_em_execucao[id_processador] = drivers_prontos[0];
                drivers_prontos.remover(0);
            } else if (tem_user) {
                thread_em_execucao[id_processador] = threads_prontas[0];
                threads_prontas.remover(0);
            } else {
                thread_em_execucao[id_processador] = pid_idle;
            }

            prox = &threads[thread_em_execucao[id_processador]];
        } while (prox == NULL);

        if ((prox->estado != Processo::PRONTO) && (prox->estado != Processo::FINALIZADO)) {
            prox->iniciar(ctx->eflags);
        }

        prox->alternar_para(ctx);
    }
}

void Escalonador::adicionar_thread_pronta(Thread t) {
    if (t.tipo == Processo::DRIVER) {
        drivers_prontos.adicionar(t.pid);
    } else {
        threads_prontas.adicionar(t.pid);
    }
}

void Escalonador::acordar_thread(PID pid) {
    down();

    Thread& t = threads[pid];

    if (&t != NULL) {
        if (t.estado == Processo::ESPERANDO) {
            t.estado = Processo::PRONTO;
            adicionar_thread_pronta(t);
        }
    }

    up();
}

void Escalonador::colocar_thread_atual_em_espera() {
    Thread& t_atual = threads[obter_pid_em_execucao()];
    t_atual.estado = Processo::ESPERANDO;
}

int32_t Escalonador::adicionar_mensagem(PID pid, Mensagem m) {
    int32_t ret = 0;

    down();

    Thread& t = threads[pid];

    if (&t != NULL) {
        t.adicionar_mensagem(m);

        if (t.estado == Processo::ESPERANDO) {
            t.estado = Processo::PRONTO;
            adicionar_thread_pronta(t);
        }

        ret = true;
    }

    up();

    return ret;
}

Mensagem& Escalonador::obter_mensagem(PID pid, uint32_t porta, PID pid_responsavel) {
    Thread& t = threads[pid];

    if (&t != NULL) {
        if (porta == MSG_QLQR_PORTA) {
            pid_responsavel = 0;
        }

        return t.obter_mensagem(pid_responsavel, porta);
    }
}

Processo& Escalonador::obter_processo(PID pid) {
    return processos[pid];
}

Thread& Escalonador::obter_thread(PID pid) {
    return threads[pid];
}

PID Escalonador::obter_pid_em_execucao() {
    return thread_em_execucao[hal::cpu_obter_id()];
}

void Escalonador::notificar_exception(uint32_t int_no, hal::ContextoCpu* ctx) {
    Thread& thread = threads[thread_em_execucao[hal::cpu_obter_id()]];
    Processo& atual = processos[thread.id_processo];
    eliminar_processo(atual);
    executar_prox_thread(ctx);
}

int32_t Escalonador::driver_em_execucao() {
    return threads[thread_em_execucao[hal::cpu_obter_id()]].tipo == Processo::DRIVER;
}

int32_t Escalonador::preencher_info_processo(PID pid, InfoProcesso* saida) {
    Processo& proc = processos[pid];

    if (&proc == NULL || saida == NULL) {
        return 0;
    }

    saida->pid = proc.pid;
    saida->threads = proc.threads.tamanho();

    memset(saida->nome, ' ', 40);
    saida->nome[39] = '\0';
    memcpy(saida->nome, proc.nome, strlen(proc.nome));

    saida->tamanho = 0;
    for (int32_t cont = 0; cont < proc.enderecos_fisicos.tamanho(); cont++) {
        if (proc.enderecos_fisicos[cont] != 0) {
            saida->tamanho += 4;
        }
    }

    return 1;
}
