#include "tetris.hpp"
#include "sistema.h"
#include "util.h"
#include "io.h"
#include "sistimer.h"

/*
 * Moldes das sete peças clássicas (a barra aparece nas duas orientações
 * iniciais). A cor identifica a peça na tela; a quantidade de orientações
 * define como ela reage à rotação.
 */
static FormaPeca formas_peca[QTD_FORMAS_PECA] = {
    {{7, 8, 7, 8}, {0, 0, 1, 1}, VID_COLOR_VERMELHO, Orientacoes::FIXA},
    {{6, 7, 8, 9}, {0, 0, 0, 0}, VID_COLOR_VED_CLARO, Orientacoes::ALTERNADA},
    {{7, 7, 7, 7}, {0, 1, 2, 3}, VID_COLOR_MARRON, Orientacoes::ALTERNADA},
    {{7, 8, 9, 8}, {0, 0, 0, 1}, VID_COLOR_CIA_CLARO, Orientacoes::LIVRE},
    {{7, 8, 8, 9}, {0, 0, 1, 1}, VID_COLOR_AZUL, Orientacoes::ALTERNADA},
    {{7, 8, 8, 9}, {1, 1, 0, 0}, VID_COLOR_MRO_CLARO, Orientacoes::ALTERNADA},
    {{7, 8, 7, 9}, {1, 0, 0, 0}, VID_COLOR_VERDE, Orientacoes::LIVRE},
    {{7, 8, 9, 9}, {0, 0, 0, 1}, VID_COLOR_CIANO, Orientacoes::LIVRE},
};

/*
 * Identificação que cada thread coloca na mensagem enviada ao laço principal,
 * para que ele saiba a quem responder.
 */
static const char* const MSG_THREAD_TECLADO = "thread1";
static const char* const MSG_THREAD_QUEDA = "thread2";

static Frame frame;
static int16_t buffer_video[TAM_BUFFER_VIDEO];
static Peca peca_atual;

static volatile int32_t jogo_em_pausa = 0;
static volatile int32_t jogo_em_progresso = 0;
static volatile int32_t finalizar = 0;

void tratar_teclado();
void aplicar_queda();

int32_t main(int32_t argc, char** args) {
    posicionar_cursor(TITULO_X, TITULO_Y);
    printf("FESO TETRIS");

    PID pid_teclado = static_cast<PID>(criar_thread(tratar_teclado));
    PID pid_queda = static_cast<PID>(criar_thread(aplicar_queda));

    char msg[TAM_MSG];
    escutar_porta(PORTA_TETRIS);

    while (!finalizar) {
        frame.criar_frame(FRAME_POS_X, FRAME_POS_Y, VID_COLOR_CZA_CLARO, VID_COLOR_CZA_CLARO,
                          FRAME_COLUNAS, FRAME_LINHAS, buffer_video);
        peca_atual = frame.gerar_peca();
        posicionar_cursor(AVISO_INICIO_X, AVISO_Y);
        printf("Pressione ENTER para comecar!");
        uint32_t ultima_pontuacao = frame.pontuacao;

        while ((jogo_em_progresso || jogo_em_pausa) && !finalizar) {
            frame.atualizar();
            receber_msg(msg, MSG_QLQR_PORTA);

            // devolve a mensagem à thread que a enviou, liberando-a para seguir
            if (!strcmp(msg, MSG_THREAD_TECLADO)) {
                enviar_msg_pid(pid_teclado, msg);
            } else {
                enviar_msg_pid(pid_queda, msg);
            }

            if (ultima_pontuacao != frame.pontuacao) {
                ultima_pontuacao = frame.pontuacao;
                frame.imprimir_pontuacao();
            }

            if (jogo_em_pausa) {
                posicionar_cursor(AVISO_PAUSA_X, AVISO_Y);
                printf("Jogo Pausado!");
            }
        }
    }

    sair();
}

/*
 * Thread de entrada: traduz teclas em movimentos da peça e nos comandos de
 * iniciar, pausar e sair.
 */
void tratar_teclado() {
    char msg[TAM_MSG];
    memcpy(msg, MSG_THREAD_TECLADO, strlen(MSG_THREAD_TECLADO) + 1);

    uint8_t tecla;
    while (true) {
        getchar(&tecla);

        if (jogo_em_progresso) {
            if (tecla == SETA_ESQ) {
                frame.mover(&peca_atual, Direcao::ESQUERDA);
            } else if (tecla == SETA_DIR) {
                frame.mover(&peca_atual, Direcao::DIREITA);
            } else if (tecla == SETA_PARA_BAIXO) {
                frame.mover(&peca_atual, Direcao::ABAIXO);
            } else if (tecla == SETA_PARA_CIMA) {
                frame.rotacionar(&peca_atual);
            }
            enviar_receber_msg(PORTA_TETRIS, msg);
        }

        if (tecla == ENTER) {
            jogo_em_progresso = 1;
        }

        if (tecla == ESC) {
            finalizar = 1;
        }

        if (tecla == TAB) {
            jogo_em_pausa = 1 - jogo_em_pausa;
            jogo_em_progresso = 1 - jogo_em_progresso;
        }
    }
}

/*
 * Thread de gravidade: desce a peça no ritmo do nível atual, assenta a peça que
 * não pode mais descer e sorteia a próxima. O jogo termina quando a peça nova
 * já nasce em posição inválida.
 */
void aplicar_queda() {
    char msg[TAM_MSG];
    memcpy(msg, MSG_THREAD_QUEDA, strlen(MSG_THREAD_QUEDA) + 1);

    while (true) {
        while (jogo_em_progresso) {
            if (!frame.mover(&peca_atual, Direcao::ABAIXO)) {
                frame.adicionar_blocos(peca_atual);
                frame.verificar_linhas_completas();
                peca_atual = frame.gerar_peca();

                if (!frame.validar_posicao(peca_atual)) {
                    frame.pintar(peca_atual);
                    esperar(MS_ESPERA_FIM_JOGO);
                    jogo_em_progresso = 0;
                }
            }

            enviar_receber_msg(PORTA_TETRIS, msg);

            esperar(MS_QUEDA_NIVEL_1 - frame.nivel * MS_QUEDA_POR_NIVEL);
        }
    }

    sair();
}

//------------------------------------------------------------------
/* Definições da classe Frame */

void Frame::criar_frame(int32_t x, int32_t y, uint8_t cor_fundo, uint8_t cor_margem,
                        int32_t tam_colunas, int32_t tam_linhas, int16_t* buffer) {
    fundo = cor_fundo;
    cor = cor_margem;
    pos_x = x;
    pos_y = y;
    qtd_linhas = tam_linhas;
    qtd_colunas = tam_colunas;
    qtd_colunas_duplas = tam_colunas / 2;
    ult_linha = qtd_linhas - 1;
    ult_coluna = qtd_colunas - 1;
    dados = buffer;
    pontuacao = 0;
    nivel = NIVEL_INICIAL;

    // a hora do dia serve de semente para o sorteio das peças
    Relogio relogio;
    obter_relogio(relogio);
    semear_aleatorio(relogio.ms_dia);

    for (int32_t coluna = 0; coluna < qtd_colunas_duplas; coluna++) {
        for (int32_t linha = 0; linha < qtd_linhas; linha++) {
            blocos[coluna][linha] = cor_fundo;
        }
    }

    imprimir_pontuacao();

    int16_t celula = (fundo << DESLOC_COR_FUNDO) | (cor << DESLOC_COR_TEXTO) | CARACTERE_VAZIO;
    memsetw(dados, celula, TAM_BUFFER_VIDEO);

    esc_mem_video(dados, x, y, x + qtd_colunas - 1, y + qtd_linhas - 1);
}

void Frame::atualizar() {
    esc_mem_video(dados, pos_x, pos_y, pos_x + qtd_colunas - 1, pos_y + qtd_linhas - 1);
}

/*
 * Tenta deslocar a peça um bloco na direção pedida. Devolve false quando a nova
 * posição é inválida; nesse caso a peça não sai do lugar.
 */
bool Frame::mover(Peca* peca, Direcao direcao) {
    Peca destino;
    destino.copiar(*peca);

    if (direcao == Direcao::ESQUERDA) {
        for (int32_t i = 0; i < TAM_PECA; i++) {
            destino.x[i]--;
        }
    } else if (direcao == Direcao::DIREITA) {
        for (int32_t i = 0; i < TAM_PECA; i++) {
            destino.x[i]++;
        }
    } else if (direcao == Direcao::ABAIXO) {
        for (int32_t i = 0; i < TAM_PECA; i++) {
            destino.y[i]++;
        }
    }

    if (!validar_posicao(destino)) {
        return false;
    }

    apagar(*peca);
    peca->copiar(destino);
    pintar(*peca);
    return true;
}

/*
 * Gira a peça em torno do quadrado de índice 1. Formas de orientação alternada
 * invertem o sentido a cada rotação; o quadrado não gira.
 */
bool Frame::rotacionar(Peca* peca) {
    if (peca->orientacoes == Orientacoes::FIXA) {
        return true;
    }

    Peca destino;
    destino.copiar(*peca);

    for (int32_t i = 0; i < TAM_PECA; i++) {
        if (i == 1) {
            continue;
        }

        int32_t x_relativo = destino.x[i] - destino.x[1];
        int32_t y_relativo = destino.y[i] - destino.y[1];

        if (destino.rotacao == 1) {
            destino.x[i] = (-1) * y_relativo;
            destino.y[i] = x_relativo;
        } else {
            destino.x[i] = y_relativo;
            destino.y[i] = (-1) * x_relativo;
        }

        destino.x[i] += destino.x[1];
        destino.y[i] += destino.y[1];
    }

    if (destino.orientacoes == Orientacoes::ALTERNADA) {
        destino.rotacao = 1 - destino.rotacao;
    }

    if (!validar_posicao(destino)) {
        return false;
    }

    apagar(*peca);
    peca->copiar(destino);
    pintar(*peca);
    return true;
}

// A posição é válida quando cabe no tabuleiro e não encosta em bloco assentado.
bool Frame::validar_posicao(const Peca& peca) {
    for (int32_t i = 0; i < TAM_PECA; i++) {
        if ((peca.y[i] < LINHA_MIN) || (peca.y[i] > LINHA_MAX)) {
            return false;
        }

        if ((peca.x[i] < COLUNA_MIN) || (peca.x[i] > COLUNA_MAX)) {
            return false;
        }

        if (blocos[peca.x[i]][peca.y[i]] != fundo) {
            return false;
        }
    }

    return true;
}

Peca Frame::gerar_peca() {
    Peca nova_peca;
    nova_peca.criar_peca(formas_peca[proximo_aleatorio() % QTD_FORMAS_PECA]);
    return nova_peca;
}

void Frame::adicionar_blocos(const Peca& peca) {
    for (int32_t i = 0; i < TAM_PECA; i++) {
        blocos[peca.x[i]][peca.y[i]] = peca.cor;
    }
}

void Frame::verificar_linhas_completas() {
    for (int32_t linha = ult_linha; linha >= 0; linha--) {
        bool tem_vazio = false;
        bool tem_bloco = false;

        for (int32_t coluna = 0; coluna < qtd_colunas_duplas; coluna++) {
            if (blocos[coluna][linha] == fundo) {
                tem_vazio = true;
            } else {
                tem_bloco = true;
            }
        }

        // linha cheia: some e a mesma linha precisa ser reavaliada
        if (tem_bloco && !tem_vazio) {
            remover_linha(linha);
            linha++;
        }
    }
}

void Frame::pintar(Peca peca) {
    for (int32_t i = 0; i < TAM_PECA; i++) {
        // cada bloco lógico ocupa duas células de texto lado a lado
        int32_t pos_esquerda = peca.y[i] * qtd_colunas + (peca.x[i] * 2);
        int32_t pos_direita = pos_esquerda + 1;
        dados[pos_esquerda] = dados[pos_direita] =
            (peca.cor << DESLOC_COR_FUNDO) | (cor << DESLOC_COR_TEXTO) | CARACTERE_VAZIO;
    }
}

void Frame::apagar(Peca peca) {
    peca.cor = fundo;
    pintar(peca);
}

void Frame::imprimir_pontuacao() {
    posicionar_cursor(PLACAR_X, PLACAR_Y_ROTULO_PONTOS);
    printf("SCORE");
    posicionar_cursor(PLACAR_X, PLACAR_Y_PONTOS);
    printf("%d\n", pontuacao);

    posicionar_cursor(PLACAR_X, PLACAR_Y_ROTULO_NIVEL);
    printf("LEVEL\n");
    posicionar_cursor(PLACAR_X, PLACAR_Y_NIVEL);
    printf("%d\n", nivel);
}

// Faz a linha desaparecer, puxando tudo o que está acima dela um bloco abaixo.
void Frame::remover_linha(int32_t linha) {
    for (int32_t y = linha; y > 0; y--) {
        for (int32_t x = 0; x < qtd_colunas_duplas; x++) {
            blocos[x][y] = blocos[x][y - 1];
        }
    }

    for (int32_t y = linha; y > 0; y--) {
        int32_t pos_origem = (y - 1) * qtd_colunas;
        int32_t pos_destino = y * qtd_colunas;
        memcpy((char*)&dados[pos_destino], (char*)&dados[pos_origem],
               sizeof(int16_t) * qtd_colunas);
    }

    for (int32_t i = 0; i < qtd_colunas; i++) {
        dados[i] = (fundo << DESLOC_COR_FUNDO) | (cor << DESLOC_COR_TEXTO) | CARACTERE_VAZIO;
    }

    marcar_pontos();
}

void Frame::marcar_pontos() {
    pontuacao += nivel * PONTOS_POR_LINHA;

    if (nivel < NIVEL_MAX) {
        if (pontuacao >= (nivel * nivel * FATOR_PONTOS_NIVEL)) {
            nivel++;
        }
    }
}

//------------------------------------------------------------------
/* Definições da classe Peca */

void Peca::criar_peca(const FormaPeca& forma) {
    for (int32_t i = 0; i < TAM_PECA; i++) {
        x[i] = forma.x[i];
        y[i] = forma.y[i];
    }

    cor = forma.cor;
    orientacoes = forma.orientacoes;
    rotacao = 1;
}

void Peca::copiar(const Peca& origem) {
    for (int32_t i = 0; i < TAM_PECA; i++) {
        x[i] = origem.x[i];
        y[i] = origem.y[i];
    }

    cor = origem.cor;
    orientacoes = origem.orientacoes;
    rotacao = origem.rotacao;
}

//------------------------------------------------------------------
/* Sorteio de peças: gerador congruente linear local ao jogo */

static uint32_t semente_aleatoria = 1;

int32_t proximo_aleatorio() {
    semente_aleatoria = semente_aleatoria * MULTIPLICADOR_LCG + INCREMENTO_LCG;
    return (semente_aleatoria / DIVISOR_LCG) % MODULO_LCG;
}

void semear_aleatorio(uint32_t semente) {
    semente_aleatoria = semente;
}
