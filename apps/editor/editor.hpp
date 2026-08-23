#ifndef APPS_EDITOR_HPP
#define APPS_EDITOR_HPP

#include "hal/tipos.hpp"
#include "sistema.h"
#include "util.h"
#include "lista.h"
#include "io.h"

/*
 * Editor de texto do feSO.
 *
 * O texto é uma lista de linhas, cada linha uma lista de caracteres. A tela
 * mostra uma janela dessa lista: prim_linha_exibida diz qual linha do texto
 * aparece no topo da área de edição.
 */

// Tela de texto do VGA: 80x25 células de 16 bits.
constexpr size_t TAM_BUFFER_VIDEO = 2000;
constexpr int32_t LARGURA_TELA = 80;

// Área ocupada pelo editor na tela.
constexpr int16_t AREA_X_INI = 0;
constexpr int16_t AREA_Y_INI = 0;
constexpr int16_t AREA_X_FIM = 79;
constexpr int16_t AREA_Y_FIM = 23;

// Montagem de uma célula de texto do VGA (cor de fundo, cor do caractere, código).
constexpr int32_t DESLOC_COR_FUNDO = 12;
constexpr int32_t DESLOC_COR_TEXTO = 8;
constexpr int32_t MASCARA_COR = 0x0F;

/*
 * Caracteres de desenho da página de código 437 usados na moldura e na barra de
 * rolagem.
 */
constexpr uint8_t GLIFO_BORDA_HORIZONTAL = 0xCD;
constexpr uint8_t GLIFO_BORDA_VERTICAL = 0xBA;
constexpr uint8_t GLIFO_CANTO_SUP_ESQ = 0xC9;
constexpr uint8_t GLIFO_CANTO_INF_ESQ = 0xC8;
constexpr uint8_t GLIFO_CANTO_SUP_DIR = 0xBB;
constexpr uint8_t GLIFO_CANTO_INF_DIR = 0xBC;
constexpr uint8_t GLIFO_TRILHA_ROLAGEM = 0xB0;
constexpr uint8_t GLIFO_MARCADOR_ROLAGEM = 0xDB;

// Barra de rolagem: coluna e faixa de linhas que ela ocupa.
constexpr int32_t COLUNA_BARRA_ROLAGEM = 79;
constexpr int32_t LINHA_BARRA_INICIO = 1;
constexpr int32_t ALTURA_BARRA_ROLAGEM = 22;

// Faixa de caracteres imprimíveis aceitos na digitação.
constexpr uint8_t CARACTERE_MIN = ' ';
constexpr uint8_t CARACTERE_MAX = 127;

// Rodapé com os atalhos e coluna em que ele começa.
constexpr int32_t COLUNA_RODAPE = 20;
constexpr const char* TEXTO_RODAPE = "ESC = SAIR  F1 = NOVO  F2 = SALVAR  F3 = RECARREGAR";

// Tamanho do bloco usado na leitura e gravação do arquivo.
constexpr size_t TAM_BLOCO_DISCO = 512;

// Caminho do arquivo aberto quando nenhum é passado na linha de comando.
constexpr size_t TAM_MAX_CAMINHO = 250;
constexpr const char* ARQUIVO_PADRAO = "/texto.txt";

// Valor que config_cursor() espera para deixar o cursor visível.
constexpr int32_t CURSOR_VISIVEL = 1;

/*
 * Conteúdo do arquivo em edição: uma lista de linhas, cada linha uma lista de
 * caracteres.
 */
class Texto {
  public:
    Lista<Lista<uint8_t>> conteudo;

    void adicionar_linha();
    void remover_char(uint32_t pos_x, uint32_t pos_y);
    void adicionar_char(uint8_t c, uint32_t pos_x, uint32_t pos_y);
    void unir_linhas(uint32_t pos_linha, uint32_t tam_max);
    void dividir_linha(uint32_t pos_x, uint32_t pos_y, uint32_t tam_max);
    int32_t tamanho();
    Lista<uint8_t>& operator[](uint32_t indice);
};

// Moldura desenhada no buffer de vídeo, com escrita de texto dentro dela.
class Frame {
  public:
    int16_t* dados;
    uint8_t cor;
    uint8_t fundo;
    int32_t pos_x;
    int32_t pos_y;
    int32_t qtd_linhas;
    int32_t qtd_colunas;
    int32_t ult_linha;
    int32_t ult_coluna;

    void criar_frame(int32_t x, int32_t y, uint8_t cor_fundo, uint8_t cor_margem,
                     int32_t tam_colunas, int32_t tam_linhas, int16_t* buffer);
    void escrever(const char* texto, uint8_t cor_fundo, uint8_t cor_texto, int32_t x, int32_t y);
    void escrever(char c, uint8_t cor_fundo, uint8_t cor_texto, int32_t x, int32_t y);
    void atualizar();

  private:
    // Monta uma célula de texto do VGA a partir das cores e do caractere.
    int16_t montar_celula(uint8_t cor_fundo, uint8_t cor_texto, uint8_t caractere);
};

/*
 * Área de edição: junta o texto, a moldura e a posição do cursor. pos_y_texto é
 * a linha dentro do texto; pos_y_tela é a linha correspondente na tela.
 */
class AreaDeTexto {
  public:
    Texto texto;
    Frame frame;
    int16_t dados[TAM_BUFFER_VIDEO];

    int16_t x_ini, y_ini;
    int16_t x_fim, y_fim;
    int16_t colunas_max;
    int16_t linhas_max;
    int16_t pos_x;
    int16_t pos_y_texto;
    int16_t prim_linha_exibida;
    int16_t pos_y_tela;

    AreaDeTexto();
    AreaDeTexto(int16_t x_i, int16_t y_i, int16_t x_f, int16_t y_f);

    void inicializar(char* titulo);
    void carregar(int16_t x_i, int16_t y_i, int16_t x_f, int16_t y_f);
    void carregar_arquivo(char* nome);
    void salvar(char* nome);

    void executar_operacao(uint8_t c);
    void executar_operacao_sem_redesenhar(uint8_t c);
    void reescrever();

    int16_t obter_x_abs(int16_t x_rel);
    int16_t obter_y_abs(int16_t y_rel);

  private:
    void desenhar_barra_rolagem(int32_t linha_marcador);
};

#endif
