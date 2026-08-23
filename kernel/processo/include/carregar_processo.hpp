#ifndef CARREGAR_PROCESSO_HPP
#define CARREGAR_PROCESSO_HPP

#include "hal/tipos.hpp"
#include "processo.hpp"

/*
 * Carrega imagem ELF no PCB: espaço de endereços, pilha, heap, argc/argv e thread inicial.
 * Retorna PROC_SUCESSO, PROC_FORMATO_INVALIDO ou PROC_SEM_MEMORIA.
 */
int32_t carregar_processo(Processo& proc, PID p, uint8_t* nome, uint8_t* imagem, int32_t ptipo,
                          int32_t argc, char* args[]);

#endif
