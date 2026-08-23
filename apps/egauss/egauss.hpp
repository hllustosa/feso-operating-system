#ifndef APPS_EGAUSS_HPP
#define APPS_EGAUSS_HPP

#include "hal/tipos.hpp"

/*
 * Eliminação de Gauss: resolve um sistema linear de ORDEM_SISTEMA equações.
 *
 * A matriz é armazenada na forma aumentada: as ORDEM_SISTEMA primeiras colunas
 * guardam os coeficientes e a coluna COLUNA_RESULTADO guarda o termo
 * independente de cada equação.
 */

constexpr int32_t ORDEM_SISTEMA = 5;
constexpr int32_t COLUNA_RESULTADO = ORDEM_SISTEMA;

// Threads usadas na versão paralela da eliminação.
constexpr int32_t QTD_THREADS = 1;

// Faixa dos coeficientes sorteados para montar o sistema.
constexpr uint32_t LIMITE_COEFICIENTE = 8;
constexpr int32_t FATOR_COEFICIENTE = 4;

/*
 * Sorteio dos coeficientes: gerador congruente linear com as constantes usadas
 * pela implementação de rand() da Microsoft C Runtime.
 */
constexpr int32_t MULTIPLICADOR_LCG = 214013;
constexpr int32_t INCREMENTO_LCG = 2531011;
constexpr int32_t DESLOC_LCG = 16;
constexpr int32_t MASCARA_LCG = 32768;

// Arquivo em que a matriz gerada e a solução são registradas.
constexpr const char* ARQUIVO_SAIDA = "/egauss.txt";

constexpr size_t TAM_MSG = 100;
constexpr size_t TAM_LINHA_SAIDA = 100;
constexpr int32_t BASE_DECIMAL = 10;

// Posição de cada campo dentro da mensagem enviada às threads.
constexpr size_t MSG_INDICE_PIVO = 0;
constexpr size_t MSG_INDICE_POSICAO = 1;
constexpr size_t MSG_INDICE_PID = 2;

int32_t sortear(uint32_t limite);
void eliminar_paralelo();

#endif
