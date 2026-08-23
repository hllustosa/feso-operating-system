#include "strassen.hpp"
#include "sistema.h"
#include "util.h"
#include "io.h"
#include "sistimer.h"

static int32_t ordem_matriz = ORDEM_PADRAO;
static uint8_t tecla;

int32_t main(int32_t argc, char** argv) {
    if (argc > 0) {
        ordem_matriz = atoi(argv[0]);
    }

    printf("Tamanho da matriz: %d\n\n\n", ordem_matriz);
    srand((uint32_t)pit());

    double** matriz_a = alocar_matriz(ordem_matriz, InicializacaoMatriz::ALEATORIA);
    double** matriz_b = alocar_matriz(ordem_matriz, InicializacaoMatriz::ALEATORIA);
    double** matriz_c = alocar_matriz(ordem_matriz, InicializacaoMatriz::ZEROS);

    Relogio relogio;
    obter_relogio(relogio);
    int32_t t_inicial = relogio.ms_dia;

    strassen(matriz_a, matriz_b, matriz_c, ordem_matriz);

    printf("Fim do algo\n");
    obter_relogio(relogio);
    int32_t t_final = relogio.ms_dia;
    printf("Tempo final %d ms", (t_final - t_inicial));

    matriz_a = liberar_matriz(matriz_a, ordem_matriz);
    matriz_b = liberar_matriz(matriz_b, ordem_matriz);
    matriz_c = liberar_matriz(matriz_c, ordem_matriz);

    // segura a tela até o usuário pressionar uma tecla
    getchar(&tecla);
    sair();
}

void strassen(double** a, double** b, double** c, int32_t ordem) {
    if (ordem == ORDEM_CASO_BASE) {
        c[0][0] = a[0][0] * b[0][0];
        return;
    }

    int32_t meia_ordem = ordem / 2;

    double **a11, **a12, **a21, **a22;
    double **b11, **b12, **b21, **b22;
    double **c11, **c12, **c21, **c22;
    double **p1, **p2, **p3, **p4, **p5, **p6, **p7;

    a11 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    a12 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    a21 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    a22 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);

    b11 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    b12 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    b21 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    b22 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);

    c11 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    c12 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    c21 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    c22 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);

    p1 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    p2 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    p3 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    p4 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    p5 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    p6 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    p7 = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);

    double** resultado_a = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);
    double** resultado_b = alocar_matriz(meia_ordem, InicializacaoMatriz::NENHUMA);

    int32_t i, j;

    // divide as duas matrizes em quatro blocos cada
    for (i = 0; i < meia_ordem; i++) {
        for (j = 0; j < meia_ordem; j++) {
            a11[i][j] = a[i][j];
            a12[i][j] = a[i][j + meia_ordem];
            a21[i][j] = a[i + meia_ordem][j];
            a22[i][j] = a[i + meia_ordem][j + meia_ordem];

            b11[i][j] = b[i][j];
            b12[i][j] = b[i][j + meia_ordem];
            b21[i][j] = b[i + meia_ordem][j];
            b22[i][j] = b[i + meia_ordem][j + meia_ordem];
        }
    }

    // os sete produtos intermediários de Strassen
    somar(a11, a22, resultado_a, meia_ordem);
    somar(b11, b22, resultado_b, meia_ordem);
    strassen(resultado_a, resultado_b, p1, meia_ordem); // p1 = (a11+a22) * (b11+b22)

    somar(a21, a22, resultado_a, meia_ordem);
    strassen(resultado_a, b11, p2, meia_ordem); // p2 = (a21+a22) * b11

    subtrair(b12, b22, resultado_b, meia_ordem);
    strassen(a11, resultado_b, p3, meia_ordem); // p3 = a11 * (b12-b22)

    subtrair(b21, b11, resultado_b, meia_ordem);
    strassen(a22, resultado_b, p4, meia_ordem); // p4 = a22 * (b21-b11)

    somar(a11, a12, resultado_a, meia_ordem);
    strassen(resultado_a, b22, p5, meia_ordem); // p5 = (a11+a12) * b22

    subtrair(a21, a11, resultado_a, meia_ordem);
    somar(b11, b12, resultado_b, meia_ordem);
    strassen(resultado_a, resultado_b, p6, meia_ordem); // p6 = (a21-a11) * (b11+b12)

    subtrair(a12, a22, resultado_a, meia_ordem);
    somar(b21, b22, resultado_b, meia_ordem);
    strassen(resultado_a, resultado_b, p7, meia_ordem); // p7 = (a12-a22) * (b21+b22)

    // recombina os blocos do resultado
    somar(p3, p5, c12, meia_ordem); // c12 = p3 + p5
    somar(p2, p4, c21, meia_ordem); // c21 = p2 + p4

    somar(p1, p4, resultado_a, meia_ordem);
    somar(resultado_a, p7, resultado_b, meia_ordem);
    subtrair(resultado_b, p5, c11, meia_ordem); // c11 = p1 + p4 - p5 + p7

    somar(p1, p3, resultado_a, meia_ordem);
    somar(resultado_a, p6, resultado_b, meia_ordem);
    subtrair(resultado_b, p2, c22, meia_ordem); // c22 = p1 + p3 - p2 + p6

    // junta os quatro blocos em uma única matriz
    for (i = 0; i < meia_ordem; i++) {
        for (j = 0; j < meia_ordem; j++) {
            c[i][j] = c11[i][j];
            c[i][j + meia_ordem] = c12[i][j];
            c[i + meia_ordem][j] = c21[i][j];
            c[i + meia_ordem][j + meia_ordem] = c22[i][j];
        }
    }

    a11 = liberar_matriz(a11, meia_ordem);
    a12 = liberar_matriz(a12, meia_ordem);
    a21 = liberar_matriz(a21, meia_ordem);
    a22 = liberar_matriz(a22, meia_ordem);

    b11 = liberar_matriz(b11, meia_ordem);
    b12 = liberar_matriz(b12, meia_ordem);
    b21 = liberar_matriz(b21, meia_ordem);
    b22 = liberar_matriz(b22, meia_ordem);

    c11 = liberar_matriz(c11, meia_ordem);
    c12 = liberar_matriz(c12, meia_ordem);
    c21 = liberar_matriz(c21, meia_ordem);
    c22 = liberar_matriz(c22, meia_ordem);

    p1 = liberar_matriz(p1, meia_ordem);
    p2 = liberar_matriz(p2, meia_ordem);
    p3 = liberar_matriz(p3, meia_ordem);
    p4 = liberar_matriz(p4, meia_ordem);
    p5 = liberar_matriz(p5, meia_ordem);
    p6 = liberar_matriz(p6, meia_ordem);
    p7 = liberar_matriz(p7, meia_ordem);

    resultado_a = liberar_matriz(resultado_a, meia_ordem);
    resultado_b = liberar_matriz(resultado_b, meia_ordem);
}

void somar(double** a, double** b, double** resultado, int32_t ordem) {
    for (int32_t i = 0; i < ordem; i++) {
        for (int32_t j = 0; j < ordem; j++) {
            resultado[i][j] = a[i][j] + b[i][j];
        }
    }
}

void subtrair(double** a, double** b, double** resultado, int32_t ordem) {
    for (int32_t i = 0; i < ordem; i++) {
        for (int32_t j = 0; j < ordem; j++) {
            resultado[i][j] = a[i][j] - b[i][j];
        }
    }
}

/*
 * Aloca uma matriz quadrada como vetor de ponteiros de linha. Devolve NULL, já
 * liberando o que tinha sido alocado, quando falta memória.
 */
double** alocar_matriz(int32_t ordem, InicializacaoMatriz inicializacao) {
    double** matriz = (double**)malloc(ordem * sizeof(double*));

    if (matriz == NULL) {
        printf("** Erro: memoria insuficiente para as linhas da matriz **");
        getchar(&tecla);
        return NULL;
    }

    for (int32_t i = 0; i < ordem; i++) {
        matriz[i] = (double*)malloc(ordem * sizeof(double));

        if (matriz[i] == NULL) {
            printf("** Erro: memoria insuficiente para uma linha da matriz **");
            getchar(&tecla);
            liberar_matriz(matriz, ordem);
            return NULL;
        }

        if (inicializacao == InicializacaoMatriz::ZEROS) {
            for (int32_t j = 0; j < ordem; j++) {
                matriz[i][j] = 0.0;
            }
        } else if (inicializacao == InicializacaoMatriz::ALEATORIA) {
            for (int32_t j = 0; j < ordem; j++) {
                matriz[i][j] = rand() % LIMITE_VALOR_ALEATORIO;
            }
        }
    }

    return matriz;
}

// Libera a matriz linha por linha. Devolve NULL para quem chamou zerar o ponteiro.
double** liberar_matriz(double** matriz, int32_t ordem) {
    if (matriz == NULL) {
        return NULL;
    }

    for (int32_t i = 0; i < ordem; i++) {
        if (matriz[i]) {
            free(matriz[i]);
            matriz[i] = NULL;
        }
    }

    free(matriz);

    return NULL;
}

void imprimir_matriz(double** matriz, int32_t ordem) {
    for (int32_t i = 0; i < ordem; i++) {
        for (int32_t j = 0; j < ordem; j++) {
            printf("%f\t", matriz[i][j]);
        }
        printf("\n");
    }
    printf("\n\n\n");
}
