#ifndef APPS_MATRIZES_HPP
#define APPS_MATRIZES_HPP

#include "hal/tipos.hpp"

/*
 * Multiplicação de matrizes quadradas com uma thread por faixa de linhas.
 *
 * O processo principal aloca as matrizes, cria as threads e espera a mensagem
 * de término de cada uma antes de medir o tempo total.
 */

// Ordem da matriz e quantidade de threads usadas sem parâmetros na linha de comando.
constexpr int32_t ORDEM_PADRAO = 2048;
constexpr int32_t QTD_THREADS_PADRAO = 1;

// Faixa dos valores sorteados no preenchimento das matrizes.
constexpr int32_t LIMITE_VALOR_ALEATORIO = 100;

constexpr size_t TAM_MSG = 100;

// Posição de cada campo dentro da mensagem enviada a uma thread.
constexpr size_t MSG_INDICE_THREAD = 0;
constexpr size_t MSG_INDICE_PID = 1;

// Conteúdo inicial de uma matriz recém-alocada.
enum class InicializacaoMatriz : int8_t {
    NENHUMA, // deixa a memória como veio do alocador
    ZEROS,
    ALEATORIA
};

void multiplicar_faixa();

int32_t** alocar_matriz(int32_t ordem, InicializacaoMatriz inicializacao);
int32_t** liberar_matriz(int32_t** matriz, int32_t ordem);

#endif
