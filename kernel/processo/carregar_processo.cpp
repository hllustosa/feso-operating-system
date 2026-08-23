#include "carregar_processo.hpp"
#include "loader.h"
#include "memoria.h"
#include "util.h"
#include "hal/mm.hpp"

using hal::MM_ENTRADAS_TABELA;
using hal::MM_FLAGS_USUARIO;
using hal::MM_TAM_PAGINA;
using hal::POS_INICIAL_KERNEL;

static void clonar_espaco_processo(Processo& proc, uint32_t* fonte) {
    mem_virtual.clonar_espaco(mem_virtual.janela_aux, fonte, (END_FISICO)proc.espaco,
                              MM_FLAGS_USUARIO);
}

int32_t carregar_processo(Processo& proc, PID p, uint8_t* n, uint8_t* imagem, int32_t ptipo,
                          int32_t argc, char* args[]) {
    Lista<ELF_SEG_T> secoes;
    uint32_t mem_a_alocar = 0;
    uint32_t backup_espaco = 0;
    uint32_t blocos_a_alocar;
    uint32_t espaco_virtual;

    proc.mutex = 0;
    proc.id_dono = -1;
    proc.tipo = ptipo;
    memcpy(proc.nome, n, strlen(n) + 1);

    backup_espaco = hal::mm_ler_page_directory();

    proc.pid = p;
    proc.estado = 0;
    proc.end_virtual = 0;

    secoes = load_elf_exec(imagem, &proc.entrada, secoes);

    if (secoes.tamanho() == 0) {
        free(imagem);
        return PROC_FORMATO_INVALIDO;
    }

    uint32_t end_max = 0;
    for (uint32_t i = 0; i < secoes.tamanho(); i++) {
        mem_a_alocar += secoes[i].mem_size;
        uint32_t fim = (uint32_t)secoes[i].virt_adr + secoes[i].mem_size;
        if (fim > end_max) {
            end_max = fim;
        }
    }

    blocos_a_alocar = end_max / MM_TAM_PAGINA + 1;
    if (blocos_a_alocar < (mem_a_alocar / MM_TAM_PAGINA + 1)) {
        blocos_a_alocar = mem_a_alocar / MM_TAM_PAGINA + 1;
    }

    proc.espaco = mem_fisica.alocar(1);
    if (proc.espaco == 0) {
        return PROC_SEM_MEMORIA;
    }

    mem_virtual.mapear_pagina(proc.espaco, mem_virtual.janela_aux, MM_FLAGS_USUARIO);
    memset((uint8_t*)mem_virtual.janela_aux, 0, sizeof(uint32_t) * MM_ENTRADAS_TABELA);
    clonar_espaco_processo(proc, mem_virtual.obter_espaco());
    mem_virtual.ativar_espaco(proc.espaco);

    for (uint32_t i = 0; i < blocos_a_alocar; i++) {
        uint32_t end_fisico = mem_fisica.alocar(1);
        if (end_fisico == 0) {
            return PROC_SEM_MEMORIA;
        }
        proc.enderecos_fisicos.adicionar(end_fisico);

        uint32_t end_pt = (uint32_t)mem_virtual.mapear_pagina_em(
            end_fisico, proc.end_virtual, MM_FLAGS_USUARIO, mem_virtual.janela_aux);
        proc.enderecos_fisicos.adicionar(end_pt);
        proc.end_virtual += MM_TAM_PAGINA;
    }

    uint32_t end_pt;
    espaco_virtual = proc.end_virtual;
    end_pt = (uint32_t)mem_virtual.mapear_pagina_em(proc.espaco, espaco_virtual, MM_FLAGS_USUARIO,
                                                    mem_virtual.janela_aux);
    proc.end_virtual += MM_TAM_PAGINA;

    for (int32_t i = 1; i <= QTD_FRAMES_PILHA; i++) {
        uint32_t stack = mem_fisica.alocar(1);
        if (stack == 0) {
            return PROC_SEM_MEMORIA;
        }
        end_pt =
            (uint32_t)mem_virtual.mapear_pagina_em(stack, POS_INICIAL_KERNEL - (MM_TAM_PAGINA * i),
                                                   MM_FLAGS_USUARIO, mem_virtual.janela_aux);
        proc.enderecos_fisicos.adicionar(stack);
        proc.enderecos_fisicos.adicionar(end_pt);
    }

    proc.registradores.esp = POS_INICIAL_KERNEL - 4;
    proc.registradores.ebp = POS_INICIAL_KERNEL - 4;
    proc.proxima_pilha = POS_INICIAL_KERNEL - QTD_FRAMES_PILHA * MM_TAM_PAGINA;

    uint32_t inicio_heap = mem_fisica.alocar(1);
    end_pt = (uint32_t)mem_virtual.mapear_pagina_em(inicio_heap, proc.end_virtual, MM_FLAGS_USUARIO,
                                                    mem_virtual.janela_aux);
    proc.enderecos_fisicos.adicionar(end_pt);
    proc.enderecos_fisicos.adicionar(inicio_heap);

    proc.heap = 0;
    proc.ult_end_ret = proc.end_virtual;
    memset((uint8_t*)proc.ult_end_ret, 0, MM_TAM_PAGINA);

    uint8_t** end_args = (uint8_t**)proc.end_virtual;
    uint8_t* inicio_parametros = (uint8_t*)(proc.end_virtual + sizeof(char*) * argc);

    for (int32_t i = 0; i < argc; i++) {
        size_t tam = strlen(args[i]) + 1;
        end_args[i] = (uint8_t*)((uint32_t)inicio_parametros + proc.heap);
        memcpy((uint8_t*)((uint32_t)inicio_parametros + proc.heap), args[i], tam);
        proc.heap += tam;
    }

    int32_t* ptr_pilha = (int32_t*)(uint32_t)proc.registradores.esp;
    proc.registradores.esp -= 4;
    *ptr_pilha = (int32_t)end_args;

    ptr_pilha = (int32_t*)(uint32_t)proc.registradores.esp;
    proc.registradores.esp -= 4;
    *ptr_pilha = argc;
    proc.registradores.ebp = proc.registradores.esp;
    proc.ult_end_ret += proc.heap;
    proc.end_virtual += MM_TAM_PAGINA;

    for (uint32_t i = 0; i < secoes.tamanho(); i++) {
        uint8_t* pos = (uint8_t*)imagem;
        pos += secoes[i].offset;

        if (secoes[i].mem_size > secoes[i].disk_size) {
            memset(secoes[i].virt_adr, 0, secoes[i].mem_size);
        }

        memcpy(secoes[i].virt_adr, pos, secoes[i].disk_size);
    }

    secoes.limpar();
    mem_virtual.ativar_espaco(backup_espaco);
    free(imagem);

    proc.thread_inicial = proc.criar_thread(p, proc.entrada, proc.registradores.esp);

    return PROC_SUCESSO;
}
