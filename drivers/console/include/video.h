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

struct Vid_Status {
    int16_t* tela;
    int32_t atributo;
    int32_t cursor_habilitado;
    int32_t mover_cursor_auto;
    int32_t vid_pid_foreground;
    int32_t csr_x;
    int32_t csr_y;
    char vid_arquivo_out[50];
    char terminal_backup[50];
};

extern int32_t vid_pid_foreground;

void vid_inicializar();
void vid_alterar_processo_foreground(Vid_Status* status);
void vid_recuperar_status(Vid_Status* status);
void vid_atender_solicitacao(int32_t cod, char* out, int32_t param1, int32_t param2, int32_t tam);
void vid_mudar_para_background(Vid_Status* s, Vid_Status* status_background);
void vid_mudar_para_foreground(Vid_Status* s, Vid_Status* status_background);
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
