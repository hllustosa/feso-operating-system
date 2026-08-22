#ifndef _EDITOR
#define _EDITOR

#include "sistema.h"
#include "util.h"
#include "lista.h"
#include "io.h"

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

class Frame {
  public:
    int16_t* dados;
    char cor;
    char fundo;
    int32_t pos_x;
    int32_t pos_y;
    int32_t qtd_linhas;
    int32_t qtd_colunas;
    int32_t ult_linha;
    int32_t ult_coluna;

    void criar_frame(int32_t x, int32_t y, char cr_fundo, char cr_marg, int32_t tam_c, int32_t tam_l, int16_t* d) {
        fundo = cr_fundo;
        cor = cr_marg;
        pos_x = x;
        pos_y = y;
        qtd_linhas = tam_l;
        qtd_colunas = tam_c;
        ult_linha = qtd_linhas - 1;
        ult_coluna = qtd_colunas - 1;
        dados = d;

        uint8_t c = ' ';
        int16_t val = (fundo << 12) | (cor << 8) | c;
        memsetw(dados, val, 2000);

        c = 0xCD;
        val = ((fundo & 0x0F) << 12) | ((cor & 0x0F) << 8) | c;

        for (int32_t i = 1; i < qtd_colunas - 1; i++) {
            dados[0 * qtd_colunas + i] = val;
            dados[ult_linha * qtd_colunas + i] = val;
        }

        c = 0xBA;
        val = ((fundo & 0x0F) << 12) | ((cor & 0x0F) << 8) | c;
        for (int32_t i = 1; i < qtd_linhas - 1; i++) {
            dados[i * qtd_colunas + 0] = val;
            dados[i * qtd_colunas + ult_coluna] = val;
        }

        c = 0xC9;
        val = ((fundo & 0x0F) << 12) | ((cor & 0x0F) << 8) | c;
        dados[0] = val;

        c = 0xC8;
        val = ((fundo & 0x0F) << 12) | ((cor & 0x0F) << 8) | c;
        dados[ult_linha * qtd_colunas] = val;

        c = 0xBB;
        val = ((fundo & 0x0F) << 12) | ((cor & 0x0F) << 8) | c;
        dados[ult_coluna] = val;

        c = 0xBC;
        val = ((fundo & 0x0F) << 12) | ((cor & 0x0F) << 8) | c;
        dados[ult_linha * qtd_colunas + ult_coluna] = val;

        esc_mem_video(dados, x, y, x + qtd_colunas - 1, y + qtd_linhas - 1);
    }

    void escrever(char* texto, char cr_fundo, char cr_texto, int32_t x, int32_t y) {
        int32_t tam = strlen(texto);

        int32_t pos = y * qtd_colunas + x;

        for (int32_t i = 0; i < tam; i++) {
            dados[pos++] = ((cr_fundo & 0x0F) << 12) | ((cr_texto & 0x0F) << 8) | texto[i];
        }
    }

    void escrever(char c, char cr_fundo, char cr_texto, int32_t x, int32_t y) {
        int32_t pos = y * qtd_colunas + x;
        dados[pos++] = ((cr_fundo & 0x0F) << 12) | ((cr_texto & 0x0F) << 8) | c;
    }

    void atualizar() {
        esc_mem_video(dados, pos_x, pos_y, pos_x + qtd_colunas - 1, pos_y + qtd_linhas - 1);
    }
};

class AreaDeTexto {
  public:
    Texto texto;
    Frame frame;
    int16_t dados[2000];
    int16_t backup[2000];

    int16_t x_ini, y_ini;
    int16_t x_fim, y_fim;
    int16_t colunas_max;
    int16_t linhas_max;
    int16_t pos_x;
    int16_t pos_y_texto;
    int16_t prim_linha_exibida;
    int16_t pos_x_tela;
    int16_t pos_y_tela;

    int16_t obter_x_abs(int16_t x_rel);
    int16_t obter_y_abs(int16_t y_rel);

    AreaDeTexto();
    AreaDeTexto(int16_t x_i, int16_t y_i, int16_t x_f, int16_t y_f);
    void inicializar(char* titulo);
    void executar_operacao(uint8_t c);
    void executar_operacao_background(uint8_t c);
    void reescrever();
    void carregar(int16_t x_i, int16_t y_i, int16_t x_f, int16_t y_f);
    void carregar_arquivo(char* nome);
    void salvar(char* nome);
};

#endif
