#include "matrizes.hpp"
#include "sistema.h"
#include "util.h"
#include "io.h"
#include "sistimer.h"

static int32_t ordem_matriz = ORDEM_PADRAO;
static int32_t qtd_threads = QTD_THREADS_PADRAO;

static int32_t** matriz_a;
static int32_t** matriz_b;
static int32_t** matriz_resultado;

static uint8_t tecla;

int32_t main(int32_t argc, char** args) {
    printf("ARGC: %d\n", argc);
    getchar(&tecla);

    if (argc > 1) {
        qtd_threads = atoi(args[0]);
        ordem_matriz = atoi(args[1]);
        printf("ARGV: %d , %d \n", atoi(args[0]), atoi(args[1]));
    }

    printf("QUANT_THREADS: %d\n\n", qtd_threads);
    printf("TAMANHO: %d\n\n", ordem_matriz);
    getchar(&tecla);

    matriz_a = alocar_matriz(ordem_matriz, InicializacaoMatriz::ALEATORIA);
    printf("matrize 'a' alocada");
    getchar(&tecla);
    matriz_b = alocar_matriz(ordem_matriz, InicializacaoMatriz::ALEATORIA);
    printf("matrize 'b' alocada");
    getchar(&tecla);
    matriz_resultado = alocar_matriz(ordem_matriz, InicializacaoMatriz::ZEROS);

    printf("matrizes alocadas");
    getchar(&tecla);

    Relogio relogio;
    obter_relogio(relogio);
    int32_t t_inicial = relogio.ms_dia;

    uint8_t dados_thread[TAM_MSG];

    // cada thread recebe o seu número e o PID de quem deve avisar no fim
    for (int32_t thread = 0; thread < qtd_threads; thread++) {
        printf("Thread: %d\n", thread);
        printf("inicio da matriz: %d\n", thread * (ordem_matriz / qtd_threads));
        printf("fim da matriz: %d\n",
               (thread * (ordem_matriz / qtd_threads) + (ordem_matriz / qtd_threads)) - 1);
        printf("\n\n");

        dados_thread[MSG_INDICE_THREAD] = static_cast<uint8_t>(thread);
        dados_thread[MSG_INDICE_PID] = static_cast<uint8_t>(obter_pid());

        PID pid_thread = static_cast<PID>(criar_thread(multiplicar_faixa));
        enviar_msg_pid(pid_thread, dados_thread);
    }

    // só continuar depois que todas as threads terminarem
    for (int32_t thread = 0; thread < qtd_threads; thread++) {
        receber_msg(dados_thread, MSG_QLQR_PORTA);
    }

    obter_relogio(relogio);
    int32_t t_final = relogio.ms_dia;

    printf("Tempo final %d ms", (t_final - t_inicial));

    liberar_matriz(matriz_a, ordem_matriz);
    liberar_matriz(matriz_b, ordem_matriz);
    liberar_matriz(matriz_resultado, ordem_matriz);

    // segura a tela até o usuário pressionar uma tecla
    getchar(&tecla);
    sair();
}

// Multiplica a faixa de linhas que couber a esta thread.
void multiplicar_faixa() {
    uint8_t dados_thread[TAM_MSG];
    receber_msg(dados_thread, MSG_QLQR_PORTA);

    int32_t numero_thread = dados_thread[MSG_INDICE_THREAD];
    int32_t linha_inicial = numero_thread * (ordem_matriz / qtd_threads);
    int32_t linha_final;

    /*
     * A divisão pode não ser exata: a última thread fica com as linhas que
     * sobraram.
     */
    if (numero_thread == qtd_threads - 1) {
        linha_final = ordem_matriz;
    } else {
        linha_final = (linha_inicial + (ordem_matriz / qtd_threads)) - 1;
    }

    for (int32_t i = linha_inicial; i < linha_final; i++) {
        for (int32_t j = 0; j < ordem_matriz; j++) {
            for (int32_t k = 0; k < ordem_matriz; k++) {
                matriz_resultado[i][j] += matriz_a[i][k] * matriz_b[j][k];
            }
        }
    }

    PID pid_solicitante = static_cast<PID>(dados_thread[MSG_INDICE_PID]);
    enviar_msg_pid(pid_solicitante, dados_thread);

    sair();
}

/*
 * Aloca uma matriz quadrada como vetor de ponteiros de linha. Devolve NULL, já
 * liberando o que tinha sido alocado, quando falta memória.
 */
int32_t** alocar_matriz(int32_t ordem, InicializacaoMatriz inicializacao) {
    int32_t** matriz = (int32_t**)malloc(ordem * sizeof(int32_t*));

    if (matriz == NULL) {
        printf("** Erro: memoria insuficiente para as linhas da matriz **");
        getchar(&tecla);
        return NULL;
    }

    for (int32_t i = 0; i < ordem; i++) {
        matriz[i] = (int32_t*)malloc(ordem * sizeof(int32_t));

        if (matriz[i] == NULL) {
            printf("** Erro: memoria insuficiente para uma linha da matriz **");
            getchar(&tecla);
            liberar_matriz(matriz, ordem);
            return NULL;
        }

        if (inicializacao == InicializacaoMatriz::ZEROS) {
            for (int32_t j = 0; j < ordem; j++) {
                matriz[i][j] = 0;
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
int32_t** liberar_matriz(int32_t** matriz, int32_t ordem) {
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
