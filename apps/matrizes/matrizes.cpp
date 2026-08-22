#include "sistema.h"
#include "util.h"
#include "lista.h"
#include "io.h"
#include "sistimer.h"
#include "ide.h"

int32_t TAM = 2048;        // tamanho da matriz quadrada
int32_t QUANT_THREADS = 1; // numero de threads geradas
int32_t** m_a;
int32_t** m_b;
int32_t** m_final;
uint8_t tecla;

int32_t** allocate_real_matrix(int32_t tam, int32_t random);
int32_t** free_real_matrix(int32_t** v, int32_t tam);

void paralelo() {
    uint8_t thread_data[100];
    int32_t thread_num, inicio_matriz, fim_matriz, i, j, k;
    receber_msg(thread_data, MSG_QLQR_PORTA);

    thread_num = thread_data[0];
    inicio_matriz = thread_num * (TAM / QUANT_THREADS);
    /*
        se esta for a thread final, paso todos os valores restante para ela
        pois a divisao pode nao ser inteira
    */
    if (thread_num == QUANT_THREADS - 1) {
        fim_matriz = TAM;
    } else {
        fim_matriz = (inicio_matriz + (TAM / QUANT_THREADS)) - 1;
    }

    for (i = inicio_matriz; i < fim_matriz; i++) {
        for (j = 0; j < TAM; j++) {
            for (k = 0; k < TAM; k++) {
                m_final[i][j] += m_a[i][k] * m_b[j][k];
            }
        }
    }
    enviar_msg_pid(thread_data[1], thread_data);

    sair();
}

main(int32_t argc, char** args) {
    printf("ARGC: %d\n", argc);
    getchar(&tecla);
    if (argc > 1) {
        QUANT_THREADS = atoi(args[0]);
        TAM = atoi(args[1]);
        printf("ARGV: %d , %d \n", atoi(args[0]), atoi(args[1]));
    }

    printf("QUANT_THREADS: %d\n\n", QUANT_THREADS);
    printf("QUANT_THREADS: %d\n\n", TAM);
    getchar(&tecla);

    int32_t i, j, k;
    uint8_t thread_data[100];

    // criando e preenchendo a matriz
    m_a = allocate_real_matrix(TAM, 1);
    printf("matrize 'a' alocada");
    getchar(&tecla);
    m_b = allocate_real_matrix(TAM, 1);
    printf("matrize 'b' alocada");
    getchar(&tecla);
    m_final = allocate_real_matrix(TAM, 0);

    printf("matrizes alocadas");
    getchar(&tecla);
    Relogio r;
    obter_relogio(r);
    int32_t t_inicial = r.ms_dia;

    // paralelizando
    int32_t threads, pid;
    for (threads = 0; threads < QUANT_THREADS; threads++) {
        printf("Thread: %d\n", threads);
        printf("inicio da matriz: %d\n", threads * (TAM / QUANT_THREADS));
        printf("fim da matriz: %d\n",
               (threads * (TAM / QUANT_THREADS) + (TAM / QUANT_THREADS)) - 1);
        printf("\n\n");
        thread_data[0] = threads; // para saber a posicao na matriz dentro da thread
        thread_data[1] = obter_pid();
        pid = criar_thread(paralelo);
        enviar_msg_pid(pid, thread_data);
    }
    // para garantir que as threads terminaram antes de continuar
    for (threads = 0; threads < QUANT_THREADS; threads++) {
        receber_msg(thread_data, MSG_QLQR_PORTA);
    }

    // fim paralelizacao

    obter_relogio(r);
    int32_t t_final = r.ms_dia;

    printf("Tempo final %d ms", (t_final - t_inicial));

    // impressao da matriz para conferencia, utlizar com matrizes pequenas
    /*for (i=0;i<TAM;i++)
    {
        for(j=0;j<TAM;j++)
        {
            printf("%d ", m_final[i][j]);
        }
        printf("\n");
    }*/

    free_real_matrix(m_a, TAM);
    free_real_matrix(m_b, TAM);
    free_real_matrix(m_final, TAM);
    // travando a execucao
    getchar(&tecla);
    sair();
}

int32_t** allocate_real_matrix(int32_t tam, int32_t random) {
    int32_t i, j, n = tam, m = tam;
    int32_t **v, a; // ponteiro para o vetor
    int32_t* aux;

    v = (int32_t**)malloc(n * sizeof(int32_t*));

    if (v == NULL) {
        printf("** Erro: memoria insuficiente (L232)**");
        getchar(&tecla);
        return (NULL);
    }

    // alocando cada linha da matriz
    for (i = 0; i < n; i++) {
        // v[i] = (double*) malloc(m * sizeof(double));
        aux = (int32_t*)malloc(m * sizeof(int32_t));
        v[i] = aux;

        printf("%d %d\n ", aux, v[i]);
        for (;;) {
            ;
        }

        if (aux == NULL) {
            printf("** Erro: memoria insuficiente (L242)**");
            getchar(&tecla);
            free_real_matrix(v, n);
            return (NULL);
        }

        // inicializa a matriz com zeros
        if (random == 0) {
            for (j = 0; j < m; j++) {
                v[i][j] = 0.0;
            }
        }

        // inicializa a matriz com valores aleatorios
        else {
            if (random == 1) {
                for (j = 0; j < m; j++) {
                    a = rand() % 100; // % MATRIX_LENGTH;
                    v[i][j] = a;
                }
            }
        }
    }

    return (v);
}

int32_t** free_real_matrix(int32_t** v, int32_t tam) {
    int32_t i;

    if (v == NULL) {
        return (NULL);
    }

    for (i = 0; i < tam; i++) {
        if (v[i]) {
            free(v[i]); // libera a matriz linha por linha
            v[i] = NULL;
        }
    }

    free(v); // liberando o ponteiro /
    v = NULL;

    return (NULL); // retornando um ponteiro nulo /
}