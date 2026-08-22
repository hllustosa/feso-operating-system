#include "util.h"
#include "sistema.h"
#include "sistimer.h"
#include "video.h"
#include "teclado.h"

// constantes para o controle da tela
#define MAX_LINHAS 25
#define MAX_COLUNAS 80
#define PRIM_LINHA 1
#define PRIM_COLUNA 0
#define MEMORIA_VIDEO 0xC00B8000

// ponteiro para a memória do video
uint16_t* textmemptr = (uint16_t*)MEMORIA_VIDEO;
uint16_t* double_buffer;

// variáveis de controle do cliente
int32_t atributo = VID_COLOR_BRANCO;
int32_t cursor_habilitado = 0;
int32_t mover_cursor_auto = 1;
int32_t vid_pid_foreground = 0;
int32_t csr_x = 0, csr_y = 0;
char vid_arquivo_out[50];
char terminal_backup[50];

//--------------------------------INICIALIZAÇÃO-------------------------------------------
void clock() {
    Relogio r;
    char num[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};
    int32_t cont = 0;
    while (true) {
        esperar(1000);
        obter_relogio(r);

        // vid_config_color(VID_COLOR_BRANCO,VID_COLOR_AZUL);
        vid_imp_char_cor(num[r.hora / 10], 72, 0);
        vid_imp_char_cor(num[r.hora % 10], 73, 0);
        vid_imp_char_cor(':', 74, 0);
        vid_imp_char_cor(num[r.min / 10], 75, 0);
        vid_imp_char_cor(num[r.min % 10], 76, 0);
        vid_imp_char_cor(':', 77, 0);
        vid_imp_char_cor(num[r.seg / 10], 78, 0);
        vid_imp_char_cor(num[r.seg % 10], 79, 0);

        // vid_config_color(VID_COLOR_BRANCO,VID_COLOR_PRETO);
    }

    sair();
}

void vid_inicializar() {
    // remover todos os caracteres da tela
    vid_limpar_tela();

    // desabilitando o cursor
    vid_habilitar_cursor(0);

    // adicionando listra azul ao topo da tela
    vid_config_color(VID_COLOR_BRANCO, VID_COLOR_AZUL);

    char mensagem_topo[80];
    memset(mensagem_topo, ' ', 80);
    memcpy(mensagem_topo, "feSO - SISTEMA OPERACIONAL", strlen("feSO - SISTEMA OPERACIONAL"));

    for (int32_t i = 0; i < 80; i++) {
        vid_imp_char(mensagem_topo[i], i, 0);
    }

    // retornando a cor padrão
    vid_config_color(VID_COLOR_BRANCO, VID_COLOR_PRETO);

    // alocando memória para o buffer duplo
    double_buffer = (uint16_t*)malloc(sizeof(int16_t) * MAX_COLUNAS * MAX_LINHAS);

    // Thread do clock desabilitada enquanto depuramos I/O do shell
    // criar_thread(clock);
}

//--------------------------------CARREGAMENTO E SALVAMENTO DE
// TERMINAIS-------------------------------------------
void vid_recuperar_status(Vid_Status* status) {
    // carregando valores nas variáveis
    status->atributo = atributo;
    status->cursor_habilitado = cursor_habilitado;
    status->mover_cursor_auto = mover_cursor_auto;
    status->vid_pid_foreground = vid_pid_foreground;
    status->csr_x = csr_x;
    status->csr_y = csr_y;
    memcpy(status->vid_arquivo_out, vid_arquivo_out, strlen(vid_arquivo_out) + 1);
    memcpy(status->terminal_backup, terminal_backup, strlen(terminal_backup) + 1);

    // salvando console atual no arquivo
    int32_t arq = abrir(terminal_backup, 'a');
    for (int32_t i = PRIM_LINHA; i < MAX_LINHAS; i++) {
        escrever(arq, (uint8_t*)(textmemptr + MAX_COLUNAS * i), MAX_COLUNAS * 2);
    }
    fechar(arq);
}

void vid_alterar_processo_foreground(Vid_Status* status) {
    // if(vid_pid_foreground != status->vid_pid_foreground)
    //{
    // carregando valores nas variáveis
    atributo = status->atributo;
    cursor_habilitado = status->cursor_habilitado;
    mover_cursor_auto = status->mover_cursor_auto;
    vid_pid_foreground = status->vid_pid_foreground;
    csr_x = status->csr_x;
    csr_y = status->csr_y;
    memcpy(vid_arquivo_out, status->vid_arquivo_out, strlen(status->vid_arquivo_out) + 1);
    memcpy(terminal_backup, status->terminal_backup, strlen(status->terminal_backup) + 1);

    // gravando console atual em arquivo
    int32_t arq = abrir(terminal_backup, 'A');
    for (int32_t i = PRIM_LINHA; i < MAX_LINHAS; i++) {
        ler(arq, (uint8_t*)(textmemptr + MAX_COLUNAS * i), MAX_COLUNAS * 2);
    }
    fechar(arq);
    vid_habilitar_cursor(cursor_habilitado);
    //}
}

void vid_mudar_para_background(Vid_Status* status, Vid_Status* status_background) {
    // altera ponteiro da memória do védeo
    textmemptr = double_buffer;

    // salva dados em status
    status->atributo = atributo;
    status->cursor_habilitado = cursor_habilitado;
    status->mover_cursor_auto = mover_cursor_auto;
    status->vid_pid_foreground = vid_pid_foreground;
    status->csr_x = csr_x;
    status->csr_y = csr_y;
    memcpy(status->vid_arquivo_out, vid_arquivo_out, strlen(vid_arquivo_out) + 1);
    memcpy(status->terminal_backup, terminal_backup, strlen(terminal_backup) + 1);

    // coloca dados do cliente em background
    // carregando valores nas variáveis
    atributo = status_background->atributo;
    cursor_habilitado = status_background->cursor_habilitado;
    mover_cursor_auto = status_background->mover_cursor_auto;
    vid_pid_foreground = status_background->vid_pid_foreground;
    csr_x = status_background->csr_x;
    csr_y = status_background->csr_y;
    memcpy(vid_arquivo_out, status_background->vid_arquivo_out,
           strlen(status_background->vid_arquivo_out) + 1);
    memcpy(terminal_backup, status_background->terminal_backup,
           strlen(status_background->terminal_backup) + 1);

    // lendo console atual em arquivo
    int32_t arq = abrir(terminal_backup, 'A');
    for (int32_t i = PRIM_LINHA; i < MAX_LINHAS; i++) {
        ler(arq, (uint8_t*)(textmemptr + MAX_COLUNAS * i), MAX_COLUNAS * 2);
    }
    fechar(arq);
}

void vid_mudar_para_foreground(Vid_Status* status, Vid_Status* status_background) {
    // salva dados em status
    status_background->atributo = atributo;
    status_background->cursor_habilitado = cursor_habilitado;
    status_background->mover_cursor_auto = mover_cursor_auto;
    status_background->vid_pid_foreground = vid_pid_foreground;
    status_background->csr_x = csr_x;
    status_background->csr_y = csr_y;
    memcpy(status_background->vid_arquivo_out, vid_arquivo_out, strlen(vid_arquivo_out) + 1);
    memcpy(status_background->terminal_backup, terminal_backup, strlen(terminal_backup) + 1);

    // salvando console em background
    int32_t arq = abrir(terminal_backup, 'a');
    for (int32_t i = PRIM_LINHA; i < MAX_LINHAS; i++) {
        escrever(arq, (uint8_t*)(textmemptr + MAX_COLUNAS * i), MAX_COLUNAS * 2);
    }
    fechar(arq);

    // restaura informações do processo em foreground
    textmemptr = MEMORIA_VIDEO;

    atributo = status->atributo;
    cursor_habilitado = status->cursor_habilitado;
    mover_cursor_auto = status->mover_cursor_auto;
    vid_pid_foreground = status->vid_pid_foreground;
    csr_x = status->csr_x;
    csr_y = status->csr_y;
    memcpy(vid_arquivo_out, status->vid_arquivo_out, strlen(status->vid_arquivo_out) + 1);
    memcpy(terminal_backup, status->terminal_backup, strlen(status->terminal_backup) + 1);
}

void vid_atender_solicitacao(int32_t cod, char* out, int32_t param1, int32_t param2, int32_t tam) {
    uint8_t* buf;

    // ler arquivo
    if (tam > 0) {
        if (tam > 512) {
            tam = 512;
        }

        buf = (uint8_t*)malloc(tam);
        int32_t arq = abrir(out, 'A');
        ler(arq, buf, tam);
        fechar(arq);
    }

    switch (cod) {
    case IMPRIMIR:
        vid_imprimir_string(buf, tam);
        break;
    case ALTERAR_POS:
        csr_x = param1;
        csr_y = param2;
        vid_mover_cursor(csr_x, csr_y + 1);
        break;
    case CONFIG_COR:
        vid_config_color(param1, param2);
        break;
    case HABILITAR_CURSOR:
        vid_habilitar_cursor(param1);
        break;
    case LIMPAR_TELA:
        vid_limpar_tela();
        break;
    case LER_VIDEO_MEM:
        vid_ler_video_mem(out, (param1 & 0xFFFF0000) >> 16, (param1 & 0x0000FFFF),
                          (param2 & 0xFFFF0000) >> 16, (param2 & 0x0000FFFF));
        break;
    case ESC_VIDEO_MEM:
        vid_esc_video_mem(out, (param1 & 0xFFFF0000) >> 16, (param1 & 0x0000FFFF),
                          (param2 & 0xFFFF0000) >> 16, (param2 & 0x0000FFFF));
        break;
    }

    // enviar msg para acordar o cliente
    uint8_t msg[100] = "sucesso";
    enviar_msg_pid(vid_pid_foreground, msg);

    if (tam > 0) {
        free(buf);
    }
}

//--------------------------------FUNÇÕES DE CONFIGURAÇÃO-------------------------------------------
void vid_mover_cursor(int16_t x, int16_t y) {
    if (cursor_habilitado) {
        // Calculando o endereço de memória para uma posição x e y na tela
        uint32_t temp = y * 80 + x;
        outportb(0x3D4, 14);
        outportb(0x3D5, temp >> 8);
        outportb(0x3D4, 15);
        outportb(0x3D5, temp);
    }
}

void vid_limpar_tela() {
    uint32_t branco;

    // Colocar o valor branco em toda a tela
    branco = 0x20 | (atributo << 8);

    // Coloca branco em toda a tela
    for (int32_t i = PRIM_LINHA; i < MAX_LINHAS; i++) {
        memsetw(textmemptr + i * MAX_COLUNAS, branco, MAX_COLUNAS);
    }

    csr_x = 0;
    csr_y = 1;
    vid_mover_cursor(0, 1);
}

// habilita (estado = 1) ou desabilita (estado = 0) o cursor
void vid_habilitar_cursor(int16_t estado) {
    // salvando estado do cursor
    cursor_habilitado = estado;

    // lendo a quantidade méxima de linhas por caractere
    outportb(0x3D4, 0x09);

    // obtendo valor para configurar tamanho do cursor
    int32_t maxlines = inportb(0x3D5);
    maxlines = maxlines && 0x1f;
    outportb(0x3D4, 0x0A);

    // desabilitando ou habilitando o cursor
    if (cursor_habilitado) {
        outportb(0x3D5, 0x0D);
    } else // desabilitar cursor
    {
        outportb(0x3D5, maxlines | 0x10);
    }

    // atualizando posição do cursor
    vid_mover_cursor(csr_x, csr_y);
}

// Altera a cor do texto e do plano de fundo. Ver constantes em video.h
void vid_config_color(int16_t cor_texto, int16_t cor_background) {
    atributo = (cor_background << 4) | (cor_texto & 0x0F);
}

// altera a cor do fundo de um posição especifica na tela, sem modificar o caractere
void vid_alterar_cor_fundo(int16_t cor, int32_t x, int32_t y) {
    int16_t aux;
    uint16_t* pos = textmemptr + (y * MAX_COLUNAS + x);

    // aux recebe pos
    aux = *pos;

    // zerando os bits referentes a cor de fundo
    aux &= 0x0FFF;

    // shl na cor
    cor = cor << 12;

    // Bitwise or para setar o caractere
    *pos = aux | cor;
}

// altera a cor da fonte de um posição especifica na tela, sem modificar o caractere
void vid_alterar_cor_fonte(int16_t cor, int32_t x, int32_t y) {
    int16_t aux;
    uint16_t* pos = textmemptr + (y * MAX_COLUNAS + x);

    // aux recebe pos
    aux = *pos;

    // zerando os bits referentes a cor de fundo
    aux &= 0xF0FF;

    // shl na cor
    cor = cor << 8;

    // Bitwise or para setar a cor
    *pos = aux | cor;
}

// rola a tela para baixo
void vid_scroll(int32_t* y) {
    uint32_t branco, temp;

    branco = 0x20 | (VID_COLOR_BRANCO << 8);

    // caso o valor de y seja maior que a máximo de linhas
    if (*y >= MAX_LINHAS) {
        // variável temp armazena quantas linhas a mais foram adicionadas
        temp = *y - MAX_LINHAS + 2;

        // copia os dados de uma linha, para a linha superior
        memcpy((uint8_t*)(textmemptr + MAX_COLUNAS),
               (uint8_t*)(textmemptr + temp * MAX_COLUNAS),
               (MAX_LINHAS - temp) * MAX_COLUNAS * 2);

        // limpa a última linha
        memsetw(textmemptr + (MAX_LINHAS - 1) * MAX_COLUNAS, branco, MAX_COLUNAS);

        // y recebe o valor da última linha
        *y = MAX_LINHAS - 1;
    }
}

//--------------------------------FUNÇÕES DE IMPRESSóO-------------------------------------------
// imprime uma string na tela
void vid_imprimir_string(char* texto, int32_t tam) {
    mover_cursor_auto = 0;

    for (int32_t i = 0; i < tam; i++) {
        vid_imp_char(texto[i]);
    }

    mover_cursor_auto = 1;
}

// imprime uma string na tela na posição especificada
void vid_imprimir_string_pos(char* texto, int32_t tam, int32_t x, int32_t y) {
    if ((x >= PRIM_COLUNA) && (x < MAX_COLUNAS) && (y >= PRIM_LINHA) && (y < MAX_COLUNAS)) {
        csr_x = x;
        csr_y = y;
        vid_imprimir_string(texto, tam);
    }
}

// imprime um caractere na tela na posição especificada
void vid_imp_char(uint8_t c, int32_t x, int32_t y) {
    // montando atributos
    uint32_t att = atributo << 8;

    // calculando posição em que o caractere será impresso
    uint16_t* pos = textmemptr + (y * MAX_COLUNAS + x);

    // colocando caractere e atributos na posição desejada
    *pos = c | att;
}

void vid_limpar_linha(uint32_t caracteres) {
    for (int32_t i = 0; i < caracteres; i++) {
        // caso primeiro caractere da linha não tenha sido alcançado
        if (csr_x != PRIM_COLUNA) {
            // decrementa posição na linha
            csr_x--;
        }
        // primeira posição da linha, mas não na primeira linha
        else if (csr_y != PRIM_LINHA) {
            // volta para o final da linha anterior
            csr_x = MAX_COLUNAS - 1;
            csr_y--;
        }
    }
    // coloca o espaço vazio na posição atual
    vid_imp_char(' ', csr_x, csr_y);

    // copia todos os dados da tela, uma caracatere para a direta
    // a partir da posição do csr_x e do csr_y atual
    uint16_t* pos = textmemptr + (csr_y * MAX_COLUNAS + csr_x);
    memcpy((uint8_t*)pos, (uint8_t*)(pos + 1),
           MAX_COLUNAS * MAX_LINHAS * sizeof(int16_t));
    // testando o o cursor para verificar se ele chegou ao final da linha
    if (csr_x >= MAX_COLUNAS) {
        // retorna a primeira posição da linha
        csr_x = PRIM_COLUNA;
        // coloca o cursor na próxima linha
        csr_y++;
    }
    // move a tela em caso de impressão de apenas um caractere
    // caso uma string seja impresa, não se deve alterar a posição
    // do cursor após impressão de cada caractere, pois resulta em perda
    // de desempenho. Alterar a posição do caractere é uma operação demorada
    // if(mover_cursor_auto) vid_mover_cursor(csr_x, csr_y);
}

// imprime um caractere na tela
void vid_imp_char(uint8_t c) {
    // Faixa de Caracteres impriméveis
    if ((c >= ' ') && (c <= 127)) {
        vid_imp_char(c, csr_x, csr_y);
        csr_x++;
    } else if (c == BACKSPACE) // Backspace pressionado
    {
        // caso primeiro caractere da linha não tenha sido alcançado
        if (csr_x != PRIM_COLUNA) {
            // decrementa posição na linha
            csr_x--;
        }
        // primeira posição da linha, mas não na primeira linha
        else if (csr_y != PRIM_LINHA) {
            // volta para o final da linha anterior
            csr_x = MAX_COLUNAS - 1;
            csr_y--;
        }

        // coloca o espaço vazio na posição atual
        vid_imp_char(' ', csr_x, csr_y);

        // copia todos os dados da tela, uma caracatere para a direta
        // a partir da posição do csr_x e do csr_y atual
        uint16_t* pos = textmemptr + (csr_y * MAX_COLUNAS + csr_x);
        memcpy((uint8_t*)pos, (uint8_t*)(pos + 1),
               MAX_COLUNAS * MAX_LINHAS * sizeof(int16_t));
    } else if (c == SETA_ESQ) // Seta para esquerda pressionada
    {
        // se não estiver na primeira posição da linha
        if (csr_x != PRIM_COLUNA) {
            // decrementa posição na linha
            csr_x--;
        }
        // primeira posição da linha, mas não na primeira linha
        else if (csr_y != PRIM_LINHA) {
            // volta para o final da linha anterior
            csr_x = MAX_COLUNAS - 1;
            csr_y--;
        }
    } else if (c == SETA_DIR) // Seta para direita pressionada
    {
        // avanéa uma posição na linha
        csr_x++;
    } else if (c == TAB) // tab pressionado
    {
        csr_x = (csr_x + 8) & ~(8 - 1);
    } else if (c == '\r' || c == HOME) // home pressionado
    {
        // volta a primeira posição na linha
        csr_x = PRIM_COLUNA;
    } else if (c == DEL) // Del pressionado
    {
        // envia todos os caracteres uma posição para a esquerda
        uint16_t* pos = textmemptr + (csr_y * MAX_COLUNAS + csr_x);
        memcpy((uint8_t*)pos, (uint8_t*)(pos + 1),
               MAX_COLUNAS * MAX_LINHAS * sizeof(int16_t));
    } else if (c == '\n' || c == ENTER) // enter pressionado
    {
        // retorna a primeira posição da linha
        csr_x = PRIM_COLUNA;
        // coloca o cursor na próxima linha
        csr_y++;
    }

    // testando o o cursor para verificar se ele chegou ao final da linha
    if (csr_x >= MAX_COLUNAS) {
        // retorna a primeira posição da linha
        csr_x = PRIM_COLUNA;
        // coloca o cursor na próxima linha
        csr_y++;
    }

    // rola a tela para baixo se necessário
    vid_scroll(&csr_y);

    // move a tela em caso de impressão de apenas um caractere
    // caso uma string seja impresa, não se deve alterar a posição
    // do cursor após impressão de cada caractere, pois resulta em perda
    // de desempenho. Alterar a posição do caractere é uma operação demorada
    if (mover_cursor_auto) {
        vid_mover_cursor(csr_x, csr_y);
    }
}

// imprime um caractere na tela sem alterar a cor atual do fundo
void vid_imp_char_cor(uint8_t c, int32_t x, int32_t y) {
    // calculando posição em que o caractere será impresso
    int16_t aux;
    uint16_t* pos = textmemptr + (y * MAX_COLUNAS + x);

    // aux recebe pos
    aux = *pos;

    // zerando os bits referentes ao caractere
    aux &= 0xFF00;

    // Bitwise or para setar o caractere
    *pos = c | aux;
}

//--------------------------------FUNÇÕES DE LEITURA E ESCRITA NA MEMéRIA DE
// VIDEO-------------------------------------------
void vid_ler_video_mem(char* arq, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    // incrementado valores de y
    y1++;
    y2++;

    if ((x1 < 80) && (x2 < 80) && (y1 < 25) && (y2 < 25)) {
        if ((x1 <= x2) && (y1 <= y2)) {
            int32_t tam_linha = x2 - x1;
            DESCRITOR desc = abrir(arq, 'a');

            for (int32_t i = y1; i <= y2; i++) {
                uint16_t* pos = textmemptr + (i * MAX_COLUNAS + x1);
                escrever(desc, (char*)pos, tam_linha * 2);
            }

            fechar(desc);
        }
    }
}

void vid_esc_video_mem(char* arq, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    // incrementado valores de y
    y1++;
    y2++;

    if ((x1 < 80) && (x2 < 80) && (y1 < 25) && (y2 < 25)) {
        if ((x1 <= x2) && (y1 <= y2)) {
            int32_t tam_linha = (x2 - x1) + 1;
            DESCRITOR desc = abrir(arq, 'A');

            for (int32_t i = y1; i <= y2; i++) {
                uint16_t* pos = textmemptr + (i * MAX_COLUNAS + x1);
                ler(desc, (char*)pos, tam_linha * 2);
            }

            fechar(desc);
        }
    }
}