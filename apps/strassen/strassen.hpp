#ifndef APPS_STRASSEN_HPP
#define APPS_STRASSEN_HPP

#include "hal/tipos.hpp"

/*
 * Multiplicação de matrizes pelo algoritmo de Strassen.
 *
 * Cada chamada divide as duas matrizes em quatro blocos, calcula sete produtos
 * intermediários (p1..p7) e recombina os blocos do resultado. A ordem da matriz
 * precisa ser potência de dois para que a divisão seja exata.
 */

// Ordem usada quando nenhum parâmetro é informado na linha de comando.
constexpr int32_t ORDEM_PADRAO = 4;

// Caso base da recursão: matriz de um único elemento.
constexpr int32_t ORDEM_CASO_BASE = 1;

// Faixa dos valores sorteados no preenchimento das matrizes.
constexpr int32_t LIMITE_VALOR_ALEATORIO = 100;

// Conteúdo inicial de uma matriz recém-alocada.
enum class InicializacaoMatriz : int8_t {
    NENHUMA, // deixa a memória como veio do alocador
    ZEROS,
    ALEATORIA
};

void strassen(double** a, double** b, double** c, int32_t ordem);
void somar(double** a, double** b, double** resultado, int32_t ordem);
void subtrair(double** a, double** b, double** resultado, int32_t ordem);

double** alocar_matriz(int32_t ordem, InicializacaoMatriz inicializacao);
double** liberar_matriz(double** matriz, int32_t ordem);
void imprimir_matriz(double** matriz, int32_t ordem);

#endif
