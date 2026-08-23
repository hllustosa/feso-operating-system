#ifndef ESCALONADOR_HPP
#define ESCALONADOR_HPP

#include "hal/cpu_context.hpp"
#include "hal/tipos.hpp"
#include "lista.h"
#include "avl.h"
#include "mensagem.h"
#include "util.h"
#include "processo.hpp"
#include "thread.hpp"

/**
 * Gerência de processos: filas de prontos, criação/eliminação e troca de contexto.
 */
class Escalonador : public Recurso {
  public:
    PID prox_pid;
    PID pid_idle;
    volatile int32_t escalonamento_ativo;
    PID thread_em_execucao[16];

    Lista<PID> threads_prontas;
    Lista<PID> drivers_prontos;

    Arvore<Processo> processos;
    Arvore<Thread> threads;

    void inicializar();
    void ativar();

    /* Libera o escalonamento de threads de usuário (após console/porta pronta). */
    void liberar_usuarios();
    int32_t usuarios_estao_habilitados() const;

    void executar_prox_thread(hal::ContextoCpu* ctx);
    int32_t adicionar_processo(uint8_t* nome, uint8_t* imagem, int32_t tipo, int32_t argc,
                               char* args[]);
    int32_t adicionar_thread(Processo& p, uint32_t ponto_entrada);
    PID obter_pid_em_execucao();
    int32_t driver_em_execucao();
    void adicionar_idle(uint8_t* imagem);
    void adicionar_thread_pronta(Thread p);
    void eliminar_processo(PID pid);
    void eliminar_processo(Processo& p);
    void eliminar_thread(Thread& t);
    void notificar_exception(uint32_t, hal::ContextoCpu* ctx);

    /* Preenche saida se o processo existir; retorna 1 em sucesso, 0 caso contrário. */
    int32_t preencher_info_processo(PID pid, InfoProcesso* saida);

    void acordar_thread(PID pid);
    void colocar_thread_atual_em_espera();
    int32_t adicionar_mensagem(PID pid, Mensagem m);
    Mensagem& obter_mensagem(PID pid, uint32_t porta, PID pid_responsavel);
    Processo& obter_processo(PID);
    Thread& obter_thread(PID);

  private:
    volatile int32_t usuarios_habilitados;
};

extern Escalonador escalonador;

#endif
