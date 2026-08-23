#include "thread.hpp"
#include "processo.hpp"
#include "memoria.h"
#include "util.h"
#include "hal/cpu_context.hpp"

using hal::AnelPrivilegio;

void Thread::iniciar(uint32_t flags) {
    mutex = 0;
    id_dono = -1;

    estado = Processo::PRONTO;

    AnelPrivilegio anel = AnelPrivilegio::Usuario;
    if (tipo == Processo::DRIVER) {
        anel = AnelPrivilegio::Driver;
    } else if (tipo == Processo::IDLE) {
        anel = AnelPrivilegio::Kernel;
    }

    hal::contexto_preparar_thread(&registradores, anel, entrada, registradores.esp, flags);
    inicio_pilha = registradores.useresp;
}

void Thread::alternar_para(hal::ContextoCpu* ctx) {
    mem_virtual.ativar_espaco(espaco);
    memcpy((uint8_t*)ctx, (uint8_t*)&registradores, sizeof(hal::ContextoCpu));
}

void Thread::adicionar_mensagem(Mensagem msg) {
    mensagens.adicionar(msg);
}

Mensagem& Thread::obter_mensagem(PID pid, uint32_t porta) {
    static Mensagem copia;

    if (mensagens.tamanho() == 0) {
        Mensagem* ret = NULL;
        return *ret;
    }

    if (pid == 0) {
        copia = mensagens[0];
        mensagens.remover(0);
        return copia;
    }

    for (int32_t i = 0; i < mensagens.tamanho(); i++) {
        Mensagem& m = mensagens[i];

        if (m.pid_remetente == pid || m.porta_destino == porta) {
            copia = m;
            mensagens.remover(i);
            return copia;
        }
    }

    Mensagem* ret = NULL;
    return *ret;
}

void Thread::destruir() {
    mensagens.limpar();
}
