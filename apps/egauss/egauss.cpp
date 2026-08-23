#include "egauss.hpp"
#include "sistema.h"
#include "util.h"
#include "io.h"
#include "sistimer.h"

// Sistema em forma aumentada e vetor solução.
static float matriz[ORDEM_SISTEMA][COLUNA_RESULTADO + 1];
static float solucao[ORDEM_SISTEMA];

static void escrever_texto(DESCRITOR arq, const char* texto);

int32_t main(int32_t argc, char** args) {
    DESCRITOR saida = abrir(ARQUIVO_SAIDA, VFS_MODO_CRIAR);
    Relogio relogio;

    // sorteia os coeficientes e registra a matriz gerada
    escrever_texto(saida, "Escrevendo os dados iniciais\n");
    for (int32_t i = 0; i < ORDEM_SISTEMA; i++) {
        matriz[i][COLUNA_RESULTADO] = 0;

        for (int32_t j = 0; j < ORDEM_SISTEMA; j++) {
            obter_relogio(relogio);
            printf("%d\n", sortear(LIMITE_COEFICIENTE));
            matriz[i][j] = (sortear(relogio.ms_dia) % LIMITE_COEFICIENTE + 1) * FATOR_COEFICIENTE;
            escrever_texto(saida, itoa(matriz[i][j], BASE_DECIMAL));
        }

        escrever_texto(saida, "\n");
    }
    escrever_texto(saida, "Fim da escrita\n\n");

    // termo independente de cada equação: a soma dos seus coeficientes
    for (int32_t i = 0; i < ORDEM_SISTEMA; i++) {
        for (int32_t j = 0; j < ORDEM_SISTEMA; j++) {
            matriz[i][COLUNA_RESULTADO] = matriz[i][j] + matriz[i][COLUNA_RESULTADO];
        }
    }

    obter_relogio(relogio);
    double t_inicial = relogio.ms_dia;

    // eliminação: zera a coluna do pivô nas linhas abaixo dele
    for (int32_t k = 0; k < ORDEM_SISTEMA - 1; k++) {
        for (int32_t i = k + 1; i < ORDEM_SISTEMA; i++) {
            float fator = matriz[i][k] / matriz[k][k];
            matriz[i][k] = 0;

            for (int32_t j = k + 1; j <= ORDEM_SISTEMA - 1; j++) {
                matriz[i][j] = matriz[i][j] - (fator * matriz[k][j]);
            }

            matriz[i][COLUNA_RESULTADO] =
                matriz[i][COLUNA_RESULTADO] - (fator * matriz[k][COLUNA_RESULTADO]);
        }
    }

    obter_relogio(relogio);
    double t_final = relogio.ms_dia;
    double delta_t = t_final - t_inicial;
    printf("Fim da execucao!");

    // substituição regressiva
    solucao[ORDEM_SISTEMA - 1] =
        matriz[ORDEM_SISTEMA - 1][COLUNA_RESULTADO] / matriz[ORDEM_SISTEMA - 1][ORDEM_SISTEMA - 1];

    for (int32_t k = (ORDEM_SISTEMA - 1); k >= 0; k--) {
        float soma = 0;

        for (int32_t j = k + 1; j < ORDEM_SISTEMA; j++) {
            soma = soma + (matriz[k][j] * solucao[j]);
            solucao[k] = (matriz[k][COLUNA_RESULTADO] - soma) / matriz[k][k];
        }
    }

    char* texto_numero = NULL;

    escrever_texto(saida, "A - Matriz Gerada ----------\n\n");
    for (int32_t k = 0; k < ORDEM_SISTEMA; k++) {
        for (int32_t l = 0; l < ORDEM_SISTEMA; l++) {
            texto_numero = itoa(matriz[k][l], BASE_DECIMAL);
            escrever_texto(saida, texto_numero);
            escrever_texto(saida, " ");
        }
        escrever_texto(saida, "\n");
    }

    escrever_texto(saida, "Vetor B ----------\n\n");
    for (int32_t k = 0; k < ORDEM_SISTEMA; k++) {
        texto_numero = itoa(matriz[k][COLUNA_RESULTADO], BASE_DECIMAL);
        escrever_texto(saida, texto_numero);
        escrever_texto(saida, "\n");
    }

    escrever_texto(saida, "Resolução ----------\n\n");
    for (int32_t k = 0; k < ORDEM_SISTEMA; k++) {
        texto_numero = itoa(solucao[k], BASE_DECIMAL);
        escrever_texto(saida, texto_numero);
        escrever_texto(saida, "\n");
    }

    char linha_tempo[TAM_LINHA_SAIDA];
    memset(linha_tempo, '\0', TAM_LINHA_SAIDA);
    strcat(linha_tempo, "\nTempo = ");
    strcat(linha_tempo, texto_numero);
    escrever_texto(saida, linha_tempo);

    fechar(saida);

    printf("\nTempo = ");
    printf("%f", delta_t);

    uint8_t tecla;
    getchar(&tecla);
    sair();
}

/*
 * Elimina a coluna de um pivô em paralelo. A mensagem recebida traz o índice do
 * pivô, a faixa de linhas desta thread e o PID de quem deve ser avisado no fim.
 */
void eliminar_paralelo() {
    uint8_t dados_thread[TAM_MSG];
    receber_msg(dados_thread, MSG_QLQR_PORTA);

    int32_t pivo = dados_thread[MSG_INDICE_PIVO];
    int32_t posicao_thread = dados_thread[MSG_INDICE_POSICAO];
    int32_t limite_thread = posicao_thread + (ORDEM_SISTEMA / QTD_THREADS);

    for (int32_t i = pivo + 1; i < ORDEM_SISTEMA; i++) {
        // pivô nulo: incrementa e repete a linha, evitando divisão por zero
        if (matriz[pivo][pivo] == 0) {
            matriz[pivo][pivo]++;
            i--;
            continue;
        }

        float fator = matriz[i][pivo] / matriz[pivo][pivo];
        matriz[i][pivo] = 0;

        for (int32_t j = pivo + 1; j <= ORDEM_SISTEMA - 1; j++) {
            matriz[i][j] = matriz[i][j] - (fator * matriz[pivo][j]);
        }

        matriz[i][COLUNA_RESULTADO] =
            matriz[i][COLUNA_RESULTADO] - (fator * matriz[pivo][COLUNA_RESULTADO]);
    }

    PID pid_solicitante = static_cast<PID>(dados_thread[MSG_INDICE_PID]);
    enviar_msg_pid(pid_solicitante, dados_thread);

    sair();
}

// Sorteia um valor entre 1 e limite.
int32_t sortear(uint32_t limite) {
    static int32_t estado = 3;
    estado = (((estado * MULTIPLICADOR_LCG + INCREMENTO_LCG) >> DESLOC_LCG) & MASCARA_LCG);
    return ((estado % limite) + 1);
}

static void escrever_texto(DESCRITOR arq, const char* texto) {
    escrever(arq, (uint8_t*)texto, strlen(texto));
}
