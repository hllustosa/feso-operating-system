#ifndef _VIDEO
#define _VIDEO

#include "hal/tipos.hpp"

#define VID_COLOR_PRETO 0x00
#define VID_COLOR_AZUL 0x01
#define VID_COLOR_VERDE 0x02
#define VID_COLOR_CIANO 0x03
#define VID_COLOR_VERMELHO 0x04
#define VID_COLOR_MARGENTA 0x05
#define VID_COLOR_MARRON 0x06
#define VID_COLOR_CZA_CLARO 0x07
#define VID_COLOR_CZA_ESCUR 0x08
#define VID_COLOR_AZL_CLARO 0x09
#define VID_COLOR_VED_CLARO 0x0A
#define VID_COLOR_CIA_CLARO 0x0B
#define VID_COLOR_VER_CLARO 0x0C
#define VID_COLOR_MAR_CLARO 0x0D
#define VID_COLOR_MRO_CLARO 0x0E
#define VID_COLOR_BRANCO 0x0F

#define IMPRIMIR 0
#define ALTERAR_POS 1
#define CONFIG_COR 4
#define HABILITAR_CURSOR 5
#define LIMPAR_TELA 6
#define LER_VIDEO_MEM 7
#define ESC_VIDEO_MEM 8

/*
 * Geometria da tela em modo texto 80x25. A linha 0 é a barra de título do
 * sistema, então a área útil começa em PRIM_LINHA.
 */
constexpr int32_t MAX_LINHAS = 25;
constexpr int32_t MAX_COLUNAS = 80;
constexpr int32_t PRIM_LINHA = 1;
constexpr int32_t PRIM_COLUNA = 0;

/*
 * Buffer de texto da VGA já no espaço virtual do kernel (0xB8000 mapeado em
 * 0xC0000000). Cada célula tem dois bytes: caractere e atributo de cor.
 */
constexpr uintptr_t VIDEO_MEM_ENDERECO = 0xC00B8000;
constexpr size_t VIDEO_BYTES_POR_CELULA = 2;

// Registradores do CRTC da VGA usados para o cursor de hardware
constexpr uint16_t VGA_PORTA_INDICE = 0x3D4;
constexpr uint16_t VGA_PORTA_DADOS = 0x3D5;
constexpr uint8_t VGA_REG_MAX_SCAN_LINE = 0x09;
constexpr uint8_t VGA_REG_CURSOR_INICIO = 0x0A;
constexpr uint8_t VGA_REG_CURSOR_POS_ALTA = 0x0E;
constexpr uint8_t VGA_REG_CURSOR_POS_BAIXA = 0x0F;
constexpr uint8_t VGA_CURSOR_LINHA_INICIAL = 0x0D;
constexpr uint8_t VGA_MASCARA_SCAN_LINE = 0x1F;
constexpr uint8_t VGA_CURSOR_BIT_DESABILITA = 0x10;

/*
 * Célula de texto: bits 0-7 guardam o caractere, 8-11 a cor da fonte e 12-15 a
 * cor de fundo.
 */
constexpr uint8_t VIDEO_CARACTERE_ESPACO = ' ';
constexpr uint16_t VIDEO_MASCARA_COR = 0x0F;
constexpr uint8_t VIDEO_DESLOC_ATRIBUTO = 8;
constexpr uint8_t VIDEO_DESLOC_FUNDO_ATRIBUTO = 4;
constexpr uint8_t VIDEO_DESLOC_FUNDO_CELULA = 12;
constexpr uint16_t VIDEO_MASCARA_SEM_FUNDO = 0x0FFF;
constexpr uint16_t VIDEO_MASCARA_SEM_FONTE = 0xF0FF;
constexpr uint16_t VIDEO_MASCARA_SEM_CARACTERE = 0xFF00;

// Deslocamento para separar o byte alto de um valor de 16 bits
constexpr uint8_t VIDEO_DESLOC_BYTE_ALTO = 8;

// Largura de uma parada de tabulação
constexpr int32_t TAB_LARGURA = 8;

// Maior bloco de texto aceito em uma única solicitação de impressão
constexpr int32_t VIDEO_TAM_MAX_SOLICITACAO = 512;

/*
 * As solicitações empacotam duas coordenadas por parâmetro de 32 bits: a
 * primeira nos 16 bits altos e a segunda nos 16 bits baixos.
 */
constexpr uint32_t VIDEO_MASCARA_COORD_ALTA = 0xFFFF0000;
constexpr uint32_t VIDEO_MASCARA_COORD_BAIXA = 0x0000FFFF;
constexpr uint8_t VIDEO_DESLOC_COORD = 16;

// Tamanho dos caminhos de arquivo guardados no estado de vídeo
constexpr size_t VIDEO_TAM_CAMINHO = 50;

/*
 * Estado de vídeo de um cliente do console. É salvo quando o processo sai de
 * foreground e restaurado quando ele volta.
 */
struct StatusVideo {
    int16_t* tela;
    int32_t atributo;
    int32_t cursor_habilitado;
    int32_t mover_cursor_auto;
    PID vid_pid_foreground;
    int32_t csr_x;
    int32_t csr_y;
    char vid_arquivo_out[VIDEO_TAM_CAMINHO];
    char terminal_backup[VIDEO_TAM_CAMINHO];
};

extern PID vid_pid_foreground;

void vid_inicializar();
void vid_alterar_processo_foreground(StatusVideo* status);
void vid_recuperar_status(StatusVideo* status);
void vid_atender_solicitacao(int32_t cod, char* out, int32_t param1, int32_t param2, int32_t tam);
void vid_mudar_para_background(StatusVideo* s, StatusVideo* status_background);
void vid_mudar_para_foreground(StatusVideo* s, StatusVideo* status_background);
void vid_limpar_linha(uint32_t caracteres);
void vid_limpar_tela();
void vid_habilitar_cursor(int16_t estado);
void vid_mover_cursor(int16_t x, int16_t y);
void vid_config_color(int16_t cor_texto, int16_t cor_background);
void vid_scroll(int32_t*);
void vid_alterar_cor_fundo(int16_t cor, int32_t x, int32_t y);
void vid_alterar_cor_fonte(int16_t cor, int32_t x, int32_t y);
void vid_imp_char(uint8_t c, int32_t x, int32_t y);
void vid_imp_char(uint8_t c);
void vid_imp_char_cor(uint8_t c, int32_t x, int32_t y);
void vid_imprimir_string(char* texto, int32_t tam);
void vid_imprimir_string_pos(char* texto, int32_t tam, int32_t x, int32_t y);
void vid_ler_video_mem(char* arq, int32_t x1, int32_t y1, int32_t x2, int32_t y2);
void vid_esc_video_mem(char* arq, int32_t x1, int32_t y1, int32_t x2, int32_t y2);

#endif
