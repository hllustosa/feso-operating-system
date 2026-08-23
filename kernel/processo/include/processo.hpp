#ifndef PROCESSO_HPP
#define PROCESSO_HPP

#include "hal/cpu_context.hpp"
#include "hal/tipos.hpp"
#include "lista.h"
#include "util.h"
#include "thread.hpp"

constexpr uint32_t QTD_FRAMES_PILHA = 10;

constexpr int32_t PROC_SUCESSO = 1;
constexpr int32_t PROC_FORMATO_INVALIDO = 2;
constexpr int32_t PROC_SEM_MEMORIA = 3;

/**
 * Resumo de um processo para listagem (syscall de info do kernel).
 */
struct InfoProcesso {
    PID pid;
    char nome[40];
    int32_t threads;
    int32_t tamanho;
};

/**
 * PCB: tipo, threads, frames e heap. Criação a partir de ELF fica em carregar_processo.
 */
class Processo : public Recurso {
  public:
    static const int32_t NAO_INICIADO = 0;
    static const int32_t PRONTO = 1;
    static const int32_t ESPERANDO = 2;
    static const int32_t EXECUTANDO = 3;
    static const int32_t FINALIZADO = 4;

    static const int32_t DRIVER = 0;
    static const int32_t USUARIO = 1;
    static const int32_t IDLE = 2;

    char nome[15];
    Thread thread_inicial;

    Lista<uint32_t> enderecos_fisicos;
    Lista<PID> threads;
    Lista<uint32_t> pilhas_livres;
    hal::ContextoCpu registradores;

    PID pid;
    PID pid_pai;
    uint32_t tipo;
    uint32_t estado;
    uint32_t end_virtual;
    uint32_t espaco;
    uint32_t heap;
    uint32_t ult_end_ret;
    uint32_t proxima_pilha;
    uint32_t entrada;

    Thread criar_thread(PID id, uint32_t ponto_entrada, uint32_t pilha);
    int32_t obter_nova_pilha();
    void aumentar_heap(uint32_t* end, uint32_t tam);
    void destruir();
};

#endif
