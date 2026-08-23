#include "processo.hpp"
#include "memoria.h"
#include "util.h"
#include "hal/mm.hpp"

using hal::MM_FLAGS_USUARIO;
using hal::MM_TAM_PAGINA;

Thread Processo::criar_thread(PID id, uint32_t ponto_entrada, uint32_t pilha) {
    Thread thread;

    thread.id_processo = pid;
    thread.pid = id;
    memset((uint8_t*)&thread.registradores, 0, sizeof(hal::ContextoCpu));
    thread.tipo = tipo;
    thread.estado = estado;
    thread.espaco = espaco;
    thread.entrada = ponto_entrada;
    thread.registradores.esp = pilha;
    thread.registradores.ebp = pilha;
    threads.adicionar(id);

    return thread;
}

void Processo::aumentar_heap(uint32_t* end, uint32_t tam) {
    mem_virtual.mapear_pagina(espaco, mem_virtual.janela_aux, MM_FLAGS_USUARIO);

    const uint32_t start = ult_end_ret;
    const uint32_t break_end = start + tam;
    const uint32_t old_end_virtual = end_virtual;

    // Não chamar kmalloc/Lista aqui: morecore ainda não fez free() deste bloco.
    while (end_virtual < break_end) {
        uint32_t frame = mem_fisica.alocar(1);
        if (frame == 0) {
            *end = 0;
            return;
        }

        mem_virtual.mapear_pagina_em(frame, end_virtual, MM_FLAGS_USUARIO, mem_virtual.janela_aux);
        end_virtual += MM_TAM_PAGINA;
    }

    heap += tam;
    ult_end_ret += tam;

    if (heap >= MM_TAM_PAGINA) {
        heap %= MM_TAM_PAGINA;
    }

    for (uint32_t addr = old_end_virtual; addr < end_virtual; addr += MM_TAM_PAGINA) {
        memset((uint8_t*)addr, 0, MM_TAM_PAGINA);
    }

    *end = start;
}

int32_t Processo::obter_nova_pilha() {
    uint32_t aux;

    if (pilhas_livres.tamanho() > 0) {
        aux = pilhas_livres[0];
        pilhas_livres.remover(0);
    } else {
        aux = proxima_pilha;

        mem_virtual.mapear_pagina(espaco, mem_virtual.janela_aux, MM_FLAGS_USUARIO);

        for (int32_t i = 1; i <= QTD_FRAMES_PILHA; i++) {
            uint32_t stack = mem_fisica.alocar(1);
            if (stack == 0) {
                return PROC_SEM_MEMORIA;
            }
            mem_virtual.mapear_pagina_em(stack, aux - (MM_TAM_PAGINA * i), MM_FLAGS_USUARIO,
                                         mem_virtual.janela_aux);
        }

        proxima_pilha = proxima_pilha - QTD_FRAMES_PILHA * MM_TAM_PAGINA;
        return aux - 4;
    }

    return aux;
}

void Processo::destruir() {
    for (uint32_t i = 0; i < enderecos_fisicos.tamanho(); i++) {
        uint32_t end = enderecos_fisicos[i];
        mem_fisica.desalocar(end, 1);
    }

    mem_fisica.desalocar(espaco, 1);
    enderecos_fisicos.limpar();
    pilhas_livres.limpar();
    threads.limpar();
}
