#ifndef APPS_TETRIS_HPP
#define APPS_TETRIS_HPP

#include "hal/tipos.hpp"

/*
 * Tetris do feSO.
 *
 * O tabuleiro é desenhado no modo texto do VGA. Cada bloco lógico do jogo
 * ocupa duas colunas de caractere na tela (por isso "colunas duplas"), o que
 * deixa o bloco aproximadamente quadrado.
 */

// Quadrados que formam uma peça.
constexpr int32_t TAM_PECA = 4;

// Formas disponíveis no sorteio.
constexpr int32_t QTD_FORMAS_PECA = 8;

// Limites do tabuleiro, em blocos lógicos.
constexpr int32_t COLUNA_MIN = 0;
constexpr int32_t COLUNA_MAX = 15;
constexpr int32_t LINHA_MIN = 0;
constexpr int32_t LINHA_MAX = 22;
constexpr int32_t QTD_COLUNAS_BLOCOS = COLUNA_MAX + 1;
constexpr int32_t QTD_LINHAS_BLOCOS = LINHA_MAX + 1;

// Posição e tamanho do quadro do jogo na tela, em células de texto.
constexpr int32_t FRAME_POS_X = 24;
constexpr int32_t FRAME_POS_Y = 1;
constexpr int32_t FRAME_COLUNAS = 32;
constexpr int32_t FRAME_LINHAS = 23;

/*
 * Buffer de vídeo do quadro: uma tela inteira de texto (80x25 células de
 * 16 bits). O buffer é maior que o quadro para permitir reposicioná-lo.
 */
constexpr size_t TAM_BUFFER_VIDEO = 2000;

// Deslocamentos usados para montar uma célula de texto do VGA.
constexpr int32_t DESLOC_COR_FUNDO = 12;
constexpr int32_t DESLOC_COR_TEXTO = 8;
constexpr uint8_t CARACTERE_VAZIO = ' ';

// Pontuação e ritmo de queda.
constexpr uint32_t PONTOS_POR_LINHA = 30;
constexpr uint32_t FATOR_PONTOS_NIVEL = 100;
constexpr int32_t NIVEL_INICIAL = 1;
constexpr int32_t NIVEL_MAX = 10;
constexpr int32_t MS_QUEDA_NIVEL_1 = 700;
constexpr int32_t MS_QUEDA_POR_NIVEL = 50;
constexpr int32_t MS_ESPERA_FIM_JOGO = 500;

/*
 * Porta IPC em que o laço principal escuta. As duas threads do jogo usam essa
 * porta para acordar o laço principal quando o tabuleiro muda.
 */
constexpr uint32_t PORTA_TETRIS = 42000;
constexpr size_t TAM_MSG = 100;

// Posições de texto da interface, em células de tela.
constexpr int32_t TITULO_X = 27;
constexpr int32_t TITULO_Y = 0;
constexpr int32_t PLACAR_X = 60;
constexpr int32_t PLACAR_Y_ROTULO_PONTOS = 3;
constexpr int32_t PLACAR_Y_PONTOS = 4;
constexpr int32_t PLACAR_Y_ROTULO_NIVEL = 7;
constexpr int32_t PLACAR_Y_NIVEL = 8;
constexpr int32_t AVISO_INICIO_X = 25;
constexpr int32_t AVISO_PAUSA_X = 33;
constexpr int32_t AVISO_Y = 12;

/*
 * Sorteio das peças: gerador congruente linear com as constantes do exemplo de
 * rand() do padrão C (ISO C, seção "Pseudo-random sequence generation").
 */
constexpr uint32_t MULTIPLICADOR_LCG = 1103515245;
constexpr uint32_t INCREMENTO_LCG = 12345;
constexpr uint32_t DIVISOR_LCG = 65536;
constexpr uint32_t MODULO_LCG = 32768;

int32_t proximo_aleatorio();
void semear_aleatorio(uint32_t semente);

enum class Direcao : int32_t { ESQUERDA, DIREITA, ABAIXO };

/*
 * Quantidade de orientações distintas de uma forma: 1 para o quadrado (não
 * rotaciona), 2 para as formas que apenas alternam entre 90° e -90° e 4 para as
 * que giram sempre no mesmo sentido.
 */
enum class Orientacoes : int32_t { FIXA = 1, ALTERNADA = 2, LIVRE = 4 };

/*
 * Molde de uma peça: posição inicial de cada quadrado no tabuleiro, cor com que
 * é pintada e quantas orientações ela aceita.
 */
struct FormaPeca {
    int32_t x[TAM_PECA];
    int32_t y[TAM_PECA];
    uint8_t cor;
    Orientacoes orientacoes;
};

// Peça em jogo. O quadrado de índice 1 é o centro de rotação.
class Peca {
  public:
    int32_t x[TAM_PECA];
    int32_t y[TAM_PECA];
    int32_t rotacao;
    uint8_t cor;
    Orientacoes orientacoes;

    void criar_peca(const FormaPeca& forma);
    void copiar(const Peca& origem);
};

// Tabuleiro: buffer de vídeo, blocos já assentados, pontuação e nível.
class Frame {
  public:
    int16_t* dados;
    uint8_t cor;
    uint8_t fundo;
    int32_t pos_x;
    int32_t pos_y;
    int32_t qtd_linhas;
    int32_t qtd_colunas;
    int32_t qtd_colunas_duplas;
    int32_t ult_linha;
    int32_t ult_coluna;
    uint32_t pontuacao;
    int32_t nivel;
    uint8_t blocos[QTD_COLUNAS_BLOCOS][QTD_LINHAS_BLOCOS];

    void criar_frame(int32_t x, int32_t y, uint8_t cor_fundo, uint8_t cor_margem,
                     int32_t tam_colunas, int32_t tam_linhas, int16_t* buffer);
    void atualizar();

    bool mover(Peca* peca, Direcao direcao);
    bool rotacionar(Peca* peca);
    bool validar_posicao(const Peca& peca);

    Peca gerar_peca();
    void adicionar_blocos(const Peca& peca);
    void verificar_linhas_completas();

    void pintar(Peca peca);
    void apagar(Peca peca);
    void imprimir_pontuacao();

  private:
    void remover_linha(int32_t linha);
    void marcar_pontos();
};

#endif
