#ifndef THREAD_HPP
#define THREAD_HPP

#include "hal/cpu_context.hpp"
#include "hal/tipos.hpp"
#include "lista.h"
#include "mensagem.h"
#include "util.h"

/**
 * Estrutura de controle que representa uma thread no sistema.
 */
class Thread : public Recurso {
  public:
    Lista<Mensagem> mensagens;
    hal::ContextoCpu registradores;
    PID id_processo;
    PID pid;
    PID pid_pai;
    uint32_t tipo;
    uint32_t estado;
    uint32_t espaco;
    uint32_t entrada;
    uint32_t inicio_pilha;

    void iniciar(uint32_t flags);
    void alternar_para(hal::ContextoCpu* ctx);
    void adicionar_mensagem(Mensagem msg);
    void destruir();
    Mensagem& obter_mensagem(PID pid, uint32_t porta);
};

#endif
