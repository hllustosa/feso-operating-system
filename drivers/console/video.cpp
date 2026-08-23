#include "util.h"
#include "sistema.h"
#include "sistimer.h"
#include "console.hpp"
#include "video.h"
#include "teclado.h"

// Linha reservada para a barra de título do sistema
constexpr int32_t LINHA_TITULO = 0;

// Texto fixo da barra de título
constexpr const char* VIDEO_TITULO = "feSO - SISTEMA OPERACIONAL";

// Posição e intervalo de atualização do relógio na barra de título
constexpr int32_t RELOGIO_COLUNA_INICIAL = 72;
constexpr uint32_t RELOGIO_INTERVALO_MS = 1000;

// Ponteiro para a memória de vídeo em uso (tela real ou buffer duplo)
uint16_t* textmemptr = reinterpret_cast<uint16_t*>(VIDEO_MEM_ENDERECO);
uint16_t* double_buffer;

// Variáveis de controle do cliente em foreground
int32_t atributo = VID_COLOR_BRANCO;
int32_t cursor_habilitado = 0;
int32_t mover_cursor_auto = 1;
PID vid_pid_foreground = 0;
int32_t csr_x = 0, csr_y = 0;
char vid_arquivo_out[VIDEO_TAM_CAMINHO];
char terminal_backup[VIDEO_TAM_CAMINHO];

// Thread auxiliar do relógio, definida no fim do arquivo
void clock();

/*
 * Prepara a tela: limpa a área útil, desenha a barra de título e aloca o
 * buffer duplo usado pelos clientes em background.
 */
void vid_inicializar() {
    // remover todos os caracteres da tela
    vid_limpar_tela();

    // desabilitando o cursor
    vid_habilitar_cursor(0);

    // adicionando listra azul ao topo da tela
    vid_config_color(VID_COLOR_BRANCO, VID_COLOR_AZUL);

    char mensagem_topo[MAX_COLUNAS];
    memset(mensagem_topo, ' ', MAX_COLUNAS);
    memcpy(mensagem_topo, (uint8_t*)VIDEO_TITULO, strlen(VIDEO_TITULO));

    for (int32_t i = 0; i < MAX_COLUNAS; i++) {
        vid_imp_char(mensagem_topo[i], i, LINHA_TITULO);
    }

    // retornando a cor padrão
    vid_config_color(VID_COLOR_BRANCO, VID_COLOR_PRETO);

    // alocando memória para o buffer duplo
    double_buffer = (uint16_t*)malloc(VIDEO_BYTES_POR_CELULA * MAX_COLUNAS * MAX_LINHAS);

    // Thread do clock desabilitada enquanto depuramos I/O do shell
    // criar_thread(clock);
}

/*
 * Executa uma solicitação de vídeo já retirada da fila do servidor. Quando a
 * solicitação traz dados, eles são lidos do arquivo de saída do cliente.
 */
void vid_atender_solicitacao(int32_t cod, char* out, int32_t param1, int32_t param2, int32_t tam) {
    uint8_t* buf;

    // ler arquivo
    if (tam > 0) {
        if (tam > VIDEO_TAM_MAX_SOLICITACAO) {
            tam = VIDEO_TAM_MAX_SOLICITACAO;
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
        vid_ler_video_mem(out, (param1 & VIDEO_MASCARA_COORD_ALTA) >> VIDEO_DESLOC_COORD,
                          (param1 & VIDEO_MASCARA_COORD_BAIXA),
                          (param2 & VIDEO_MASCARA_COORD_ALTA) >> VIDEO_DESLOC_COORD,
                          (param2 & VIDEO_MASCARA_COORD_BAIXA));
        break;
    case ESC_VIDEO_MEM:
        vid_esc_video_mem(out, (param1 & VIDEO_MASCARA_COORD_ALTA) >> VIDEO_DESLOC_COORD,
                          (param1 & VIDEO_MASCARA_COORD_BAIXA),
                          (param2 & VIDEO_MASCARA_COORD_ALTA) >> VIDEO_DESLOC_COORD,
                          (param2 & VIDEO_MASCARA_COORD_BAIXA));
        break;
    }

    // enviar msg para acordar o cliente
    uint8_t msg[TAM_MSG_IPC] = "sucesso";
    enviar_msg_pid(vid_pid_foreground, msg);

    if (tam > 0) {
        free(buf);
    }
}

/*
 * Copia o estado atual de vídeo para o cliente que está saindo de foreground e
 * grava o conteúdo da tela no arquivo de backup do terminal dele.
 */
void vid_recuperar_status(StatusVideo* status) {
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
        escrever(arq, (uint8_t*)(textmemptr + MAX_COLUNAS * i),
                 MAX_COLUNAS * VIDEO_BYTES_POR_CELULA);
    }
    fechar(arq);
}

/*
 * Coloca em foreground o estado de vídeo de um cliente e repinta a tela a
 * partir do arquivo de backup do terminal dele.
 */
void vid_alterar_processo_foreground(StatusVideo* status) {
    // carregando valores nas variáveis
    atributo = status->atributo;
    cursor_habilitado = status->cursor_habilitado;
    mover_cursor_auto = status->mover_cursor_auto;
    vid_pid_foreground = status->vid_pid_foreground;
    csr_x = status->csr_x;
    csr_y = status->csr_y;
    memcpy(vid_arquivo_out, status->vid_arquivo_out, strlen(status->vid_arquivo_out) + 1);
    memcpy(terminal_backup, status->terminal_backup, strlen(status->terminal_backup) + 1);

    // lendo console atual do arquivo
    int32_t arq = abrir(terminal_backup, 'A');
    for (int32_t i = PRIM_LINHA; i < MAX_LINHAS; i++) {
        ler(arq, (uint8_t*)(textmemptr + MAX_COLUNAS * i),
            MAX_COLUNAS * VIDEO_BYTES_POR_CELULA);
    }
    fechar(arq);
    vid_habilitar_cursor(cursor_habilitado);
}

/*
 * Desvia a escrita para o buffer duplo para atender um cliente que não está em
 * foreground, guardando antes o estado de quem está na tela.
 */
void vid_mudar_para_background(StatusVideo* status, StatusVideo* status_background) {
    // altera ponteiro da memória de vídeo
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

    // lendo console do cliente em background no arquivo
    int32_t arq = abrir(terminal_backup, 'A');
    for (int32_t i = PRIM_LINHA; i < MAX_LINHAS; i++) {
        ler(arq, (uint8_t*)(textmemptr + MAX_COLUNAS * i),
            MAX_COLUNAS * VIDEO_BYTES_POR_CELULA);
    }
    fechar(arq);
}

/*
 * Volta a escrever na tela real, gravando antes o que foi produzido no buffer
 * duplo pelo cliente em background.
 */
void vid_mudar_para_foreground(StatusVideo* status, StatusVideo* status_background) {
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
        escrever(arq, (uint8_t*)(textmemptr + MAX_COLUNAS * i),
                 MAX_COLUNAS * VIDEO_BYTES_POR_CELULA);
    }
    fechar(arq);

    // restaura informações do processo em foreground
    textmemptr = reinterpret_cast<uint16_t*>(VIDEO_MEM_ENDERECO);

    atributo = status->atributo;
    cursor_habilitado = status->cursor_habilitado;
    mover_cursor_auto = status->mover_cursor_auto;
    vid_pid_foreground = status->vid_pid_foreground;
    csr_x = status->csr_x;
    csr_y = status->csr_y;
    memcpy(vid_arquivo_out, status->vid_arquivo_out, strlen(status->vid_arquivo_out) + 1);
    memcpy(terminal_backup, status->terminal_backup, strlen(status->terminal_backup) + 1);
}

/*
 * Imprime uma string na posição atual do cursor. O cursor de hardware só é
 * movido no fim, porque reposicioná-lo a cada caractere é caro.
 */
void vid_imprimir_string(char* texto, int32_t tam) {
    mover_cursor_auto = 0;

    for (int32_t i = 0; i < tam; i++) {
        vid_imp_char(texto[i]);
    }

    mover_cursor_auto = 1;
}

/*
 * Imprime uma string a partir de uma posição da tela, se ela estiver dentro da
 * área útil.
 */
void vid_imprimir_string_pos(char* texto, int32_t tam, int32_t x, int32_t y) {
    if ((x >= PRIM_COLUNA) && (x < MAX_COLUNAS) && (y >= PRIM_LINHA) && (y < MAX_COLUNAS)) {
        csr_x = x;
        csr_y = y;
        vid_imprimir_string(texto, tam);
    }
}

/*
 * Imprime um caractere na posição atual do cursor, tratando as teclas de
 * edição (backspace, setas, tab, enter, del) e rolando a tela se necessário.
 */
void vid_imp_char(uint8_t c) {
    // faixa de caracteres imprimíveis
    if ((c >= ASCII_IMPRIMIVEL_MIN) && (c <= ASCII_IMPRIMIVEL_MAX)) {
        vid_imp_char(c, csr_x, csr_y);
        csr_x++;
    } else if (c == BACKSPACE) {
        // caso o primeiro caractere da linha não tenha sido alcançado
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
        vid_imp_char(VIDEO_CARACTERE_ESPACO, csr_x, csr_y);

        // copia todos os dados da tela um caractere para a esquerda,
        // a partir da posição atual de csr_x e csr_y
        uint16_t* pos = textmemptr + (csr_y * MAX_COLUNAS + csr_x);
        memcpy((uint8_t*)pos, (uint8_t*)(pos + 1),
               MAX_COLUNAS * MAX_LINHAS * VIDEO_BYTES_POR_CELULA);
    } else if (c == SETA_ESQ) {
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
    } else if (c == SETA_DIR) {
        // avança uma posição na linha
        csr_x++;
    } else if (c == TAB) {
        csr_x = (csr_x + TAB_LARGURA) & ~(TAB_LARGURA - 1);
    } else if (c == '\r' || c == HOME) {
        // volta a primeira posição na linha
        csr_x = PRIM_COLUNA;
    } else if (c == DEL) {
        // envia todos os caracteres uma posição para a esquerda
        uint16_t* pos = textmemptr + (csr_y * MAX_COLUNAS + csr_x);
        memcpy((uint8_t*)pos, (uint8_t*)(pos + 1),
               MAX_COLUNAS * MAX_LINHAS * VIDEO_BYTES_POR_CELULA);
    } else if (c == '\n' || c == ENTER) {
        // retorna a primeira posição da linha
        csr_x = PRIM_COLUNA;
        // coloca o cursor na próxima linha
        csr_y++;
    }

    // testando o cursor para verificar se ele chegou ao final da linha
    if (csr_x >= MAX_COLUNAS) {
        // retorna a primeira posição da linha
        csr_x = PRIM_COLUNA;
        // coloca o cursor na próxima linha
        csr_y++;
    }

    // rola a tela para baixo se necessário
    vid_scroll(&csr_y);

    // move o cursor apenas quando um único caractere é impresso: ao imprimir
    // uma string, reposicionar o cursor a cada caractere custa muito
    if (mover_cursor_auto) {
        vid_mover_cursor(csr_x, csr_y);
    }
}

// imprime um caractere na posição indicada da tela
void vid_imp_char(uint8_t c, int32_t x, int32_t y) {
    // montando atributos
    uint32_t att = atributo << VIDEO_DESLOC_ATRIBUTO;

    // calculando posição em que o caractere será impresso
    uint16_t* pos = textmemptr + (y * MAX_COLUNAS + x);

    // colocando caractere e atributos na posição desejada
    *pos = c | att;
}

// imprime um caractere na tela preservando a cor já gravada na posição
void vid_imp_char_cor(uint8_t c, int32_t x, int32_t y) {
    // calculando posição em que o caractere será impresso
    uint16_t* pos = textmemptr + (y * MAX_COLUNAS + x);

    // aux recebe a célula atual
    int16_t aux = *pos;

    // zerando os bits referentes ao caractere
    aux &= VIDEO_MASCARA_SEM_CARACTERE;

    // bitwise or para setar o caractere
    *pos = c | aux;
}

/*
 * Copia um retângulo da memória de vídeo para um arquivo do cliente.
 * As coordenadas y são deslocadas em uma linha por causa da barra de título.
 */
void vid_ler_video_mem(char* arq, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    // incrementado valores de y
    y1++;
    y2++;

    if ((x1 < MAX_COLUNAS) && (x2 < MAX_COLUNAS) && (y1 < MAX_LINHAS) && (y2 < MAX_LINHAS)) {
        if ((x1 <= x2) && (y1 <= y2)) {
            int32_t tam_linha = x2 - x1;
            DESCRITOR desc = abrir(arq, 'a');

            for (int32_t i = y1; i <= y2; i++) {
                uint16_t* pos = textmemptr + (i * MAX_COLUNAS + x1);
                escrever(desc, (char*)pos, tam_linha * VIDEO_BYTES_POR_CELULA);
            }

            fechar(desc);
        }
    }
}

/*
 * Escreve na memória de vídeo um retângulo lido de um arquivo do cliente.
 * As coordenadas y são deslocadas em uma linha por causa da barra de título.
 */
void vid_esc_video_mem(char* arq, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    // incrementado valores de y
    y1++;
    y2++;

    if ((x1 < MAX_COLUNAS) && (x2 < MAX_COLUNAS) && (y1 < MAX_LINHAS) && (y2 < MAX_LINHAS)) {
        if ((x1 <= x2) && (y1 <= y2)) {
            int32_t tam_linha = (x2 - x1) + 1;
            DESCRITOR desc = abrir(arq, 'A');

            for (int32_t i = y1; i <= y2; i++) {
                uint16_t* pos = textmemptr + (i * MAX_COLUNAS + x1);
                ler(desc, (char*)pos, tam_linha * VIDEO_BYTES_POR_CELULA);
            }

            fechar(desc);
        }
    }
}

// limpa a área útil da tela e devolve o cursor para o início dela
void vid_limpar_tela() {
    // célula em branco com o atributo de cor atual
    uint16_t branco = VIDEO_CARACTERE_ESPACO | (atributo << VIDEO_DESLOC_ATRIBUTO);

    for (int32_t i = PRIM_LINHA; i < MAX_LINHAS; i++) {
        memsetw(textmemptr + i * MAX_COLUNAS, branco, MAX_COLUNAS);
    }

    csr_x = PRIM_COLUNA;
    csr_y = PRIM_LINHA;
    vid_mover_cursor(PRIM_COLUNA, PRIM_LINHA);
}

// apaga uma quantidade de caracteres a partir da posição atual do cursor
void vid_limpar_linha(uint32_t caracteres) {
    for (uint32_t i = 0; i < caracteres; i++) {
        // caso o primeiro caractere da linha não tenha sido alcançado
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
    vid_imp_char(VIDEO_CARACTERE_ESPACO, csr_x, csr_y);

    // copia todos os dados da tela um caractere para a esquerda,
    // a partir da posição atual de csr_x e csr_y
    uint16_t* pos = textmemptr + (csr_y * MAX_COLUNAS + csr_x);
    memcpy((uint8_t*)pos, (uint8_t*)(pos + 1),
           MAX_COLUNAS * MAX_LINHAS * VIDEO_BYTES_POR_CELULA);

    // testando o cursor para verificar se ele chegou ao final da linha
    if (csr_x >= MAX_COLUNAS) {
        // retorna a primeira posição da linha
        csr_x = PRIM_COLUNA;
        // coloca o cursor na próxima linha
        csr_y++;
    }
}

// habilita (estado = 1) ou desabilita (estado = 0) o cursor de hardware
void vid_habilitar_cursor(int16_t estado) {
    // salvando estado do cursor
    cursor_habilitado = estado;

    // lendo a quantidade máxima de linhas por caractere
    outportb(VGA_PORTA_INDICE, VGA_REG_MAX_SCAN_LINE);

    // obtendo valor para configurar tamanho do cursor
    int32_t maxlines = inportb(VGA_PORTA_DADOS);

    // o código original usa && no lugar de &; mantido porque é o valor
    // resultante que hoje esconde o cursor
    maxlines = maxlines && VGA_MASCARA_SCAN_LINE;
    outportb(VGA_PORTA_INDICE, VGA_REG_CURSOR_INICIO);

    // desabilitando ou habilitando o cursor
    if (cursor_habilitado) {
        outportb(VGA_PORTA_DADOS, VGA_CURSOR_LINHA_INICIAL);
    } else {
        outportb(VGA_PORTA_DADOS, maxlines | VGA_CURSOR_BIT_DESABILITA);
    }

    // atualizando posição do cursor
    vid_mover_cursor(csr_x, csr_y);
}

// move o cursor de hardware para a posição x, y
void vid_mover_cursor(int16_t x, int16_t y) {
    if (cursor_habilitado) {
        // calculando o endereço de memória para uma posição x e y na tela
        uint32_t temp = y * MAX_COLUNAS + x;
        outportb(VGA_PORTA_INDICE, VGA_REG_CURSOR_POS_ALTA);
        outportb(VGA_PORTA_DADOS, temp >> VIDEO_DESLOC_BYTE_ALTO);
        outportb(VGA_PORTA_INDICE, VGA_REG_CURSOR_POS_BAIXA);
        outportb(VGA_PORTA_DADOS, temp);
    }
}

// altera a cor do texto e do plano de fundo. Ver constantes em video.h
void vid_config_color(int16_t cor_texto, int16_t cor_background) {
    atributo = (cor_background << VIDEO_DESLOC_FUNDO_ATRIBUTO) | (cor_texto & VIDEO_MASCARA_COR);
}

// altera a cor de fundo de uma posição específica da tela, sem mexer no caractere
void vid_alterar_cor_fundo(int16_t cor, int32_t x, int32_t y) {
    uint16_t* pos = textmemptr + (y * MAX_COLUNAS + x);

    // aux recebe a célula atual
    int16_t aux = *pos;

    // zerando os bits referentes à cor de fundo
    aux &= VIDEO_MASCARA_SEM_FUNDO;

    // deslocando a cor até o campo de fundo
    cor = cor << VIDEO_DESLOC_FUNDO_CELULA;

    // bitwise or para setar a cor
    *pos = aux | cor;
}

// altera a cor da fonte de uma posição específica da tela, sem mexer no caractere
void vid_alterar_cor_fonte(int16_t cor, int32_t x, int32_t y) {
    uint16_t* pos = textmemptr + (y * MAX_COLUNAS + x);

    // aux recebe a célula atual
    int16_t aux = *pos;

    // zerando os bits referentes à cor da fonte
    aux &= VIDEO_MASCARA_SEM_FONTE;

    // deslocando a cor até o campo da fonte
    cor = cor << VIDEO_DESLOC_ATRIBUTO;

    // bitwise or para setar a cor
    *pos = aux | cor;
}

// rola a tela para cima quando o cursor passa da última linha
void vid_scroll(int32_t* y) {
    uint16_t branco = VIDEO_CARACTERE_ESPACO | (VID_COLOR_BRANCO << VIDEO_DESLOC_ATRIBUTO);

    // caso o valor de y seja maior que o máximo de linhas
    if (*y >= MAX_LINHAS) {
        // temp armazena quantas linhas a mais foram adicionadas
        uint32_t temp = *y - MAX_LINHAS + 2;

        // copia os dados de uma linha para a linha superior
        memcpy((uint8_t*)(textmemptr + MAX_COLUNAS),
               (uint8_t*)(textmemptr + temp * MAX_COLUNAS),
               (MAX_LINHAS - temp) * MAX_COLUNAS * VIDEO_BYTES_POR_CELULA);

        // limpa a última linha
        memsetw(textmemptr + (MAX_LINHAS - 1) * MAX_COLUNAS, branco, MAX_COLUNAS);

        // y recebe o valor da última linha
        *y = MAX_LINHAS - 1;
    }
}

/*
 * Thread que mantém o relógio na barra de título. Fica desligada enquanto o
 * I/O do shell está sendo depurado (ver vid_inicializar).
 */
void clock() {
    Relogio r;

    while (true) {
        esperar(RELOGIO_INTERVALO_MS);
        obter_relogio(r);

        vid_imp_char_cor('0' + r.hora / BASE_DECIMAL, RELOGIO_COLUNA_INICIAL, LINHA_TITULO);
        vid_imp_char_cor('0' + r.hora % BASE_DECIMAL, RELOGIO_COLUNA_INICIAL + 1, LINHA_TITULO);
        vid_imp_char_cor(':', RELOGIO_COLUNA_INICIAL + 2, LINHA_TITULO);
        vid_imp_char_cor('0' + r.min / BASE_DECIMAL, RELOGIO_COLUNA_INICIAL + 3, LINHA_TITULO);
        vid_imp_char_cor('0' + r.min % BASE_DECIMAL, RELOGIO_COLUNA_INICIAL + 4, LINHA_TITULO);
        vid_imp_char_cor(':', RELOGIO_COLUNA_INICIAL + 5, LINHA_TITULO);
        vid_imp_char_cor('0' + r.seg / BASE_DECIMAL, RELOGIO_COLUNA_INICIAL + 6, LINHA_TITULO);
        vid_imp_char_cor('0' + r.seg % BASE_DECIMAL, RELOGIO_COLUNA_INICIAL + 7, LINHA_TITULO);
    }

    sair();
}
