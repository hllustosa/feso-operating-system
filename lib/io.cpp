#include "sistema.h"
#include "util.h"
#include "stdarg.h"
#include "io.h"

// Porta de mensagem em que o servidor do console escuta.
constexpr uint32_t CONSOLE_PORTA_SERVIDOR = 80;

/*
 * Tamanho da área de mensagem do sistema de troca de mensagens. Fixado pelo
 * kernel: ver receber_msg() em lib/include/sistema.h.
 */
constexpr size_t TAM_MSG_IPC = 100;

/*
 * Tamanho dos caminhos dentro de BlocoConsole. Faz parte do layout enviado ao
 * servidor: casa com BLOCO_TAM_CAMINHO em drivers/console/include/console.hpp.
 */
constexpr size_t BLOCO_TAM_CAMINHO = 35;

// Maior carga útil que cabe em BlocoConsole::in deixando espaço para o '\0'.
constexpr uint32_t MAX_CARGA_INLINE = BLOCO_TAM_CAMINHO - 1;

// Buffer de saída acumulado entre chamadas de flush().
constexpr size_t TAM_BUFFER_SAIDA = 512;

// Buffer de uma linha lida do teclado por scanf().
constexpr size_t TAM_BUFFER_ENTRADA = 100;

// Buffer temporário de conversão numérica usado por printf().
constexpr size_t TAM_BUFFER_NUMERO = 32;

/*
 * Prefixos dos arquivos virtuais de entrada e saída. O PID do processo é
 * concatenado ao prefixo, então cada processo tem o seu par de arquivos.
 */
constexpr const char* PREFIXO_STDOUT = "/dev/stdout";
constexpr const char* PREFIXO_STDIN = "/dev/stdin";

/*
 * Códigos de solicitação aceitos pelo servidor do console. Os valores são os
 * mesmos de drivers/console/include/video.h e teclado.h.
 */
constexpr int32_t CONSOLE_COD_IMPRIMIR = 0;
constexpr int32_t CONSOLE_COD_ALTERAR_POS = 1;
constexpr int32_t CONSOLE_COD_LER_TECLAS = 2;
constexpr int32_t CONSOLE_COD_ALTERAR_CONF_TECLADO = 3;
constexpr int32_t CONSOLE_COD_CONFIG_COR = 4;
constexpr int32_t CONSOLE_COD_HABILITAR_CURSOR = 5;
constexpr int32_t CONSOLE_COD_LIMPAR_TELA = 6;
constexpr int32_t CONSOLE_COD_LER_VIDEO_MEM = 7;
constexpr int32_t CONSOLE_COD_ESC_VIDEO_MEM = 8;

// Modo texto VGA: grade de células e tamanho de cada célula (caractere + atributo).
constexpr int32_t VIDEO_COLUNAS = 80;
constexpr int32_t VIDEO_LINHAS = 25;
constexpr int32_t VIDEO_BYTES_POR_CELULA = 2;

// Duas coordenadas de 16 bits viajam empacotadas num parâmetro de 32 bits.
constexpr int32_t MASCARA_16_BITS = 0x0000FFFF;
constexpr int32_t DESLOCAMENTO_16_BITS = 16;

constexpr int32_t BASE_DECIMAL = 10;
constexpr int32_t BASE_HEXADECIMAL = 16;

static uint8_t buffer[TAM_BUFFER_SAIDA];
static uint32_t pos = 0;

static char arquivo_out[BLOCO_TAM_CAMINHO];
static char arquivo_in[BLOCO_TAM_CAMINHO];

static volatile PID pid = 0;

/*
 * Bloco de solicitação enviado ao servidor do console. O layout precisa casar
 * com BlocoConsole em drivers/console/include/console.hpp.
 */
struct BlocoConsole {
    uint32_t codigo;
    PID pid;
    uint32_t param1, param2;
    uint32_t tam;
    uint8_t in[BLOCO_TAM_CAMINHO];
    uint8_t out[BLOCO_TAM_CAMINHO];
} __attribute__((packed));

static void criar_bloco(BlocoConsole* bloco, int32_t cod, int32_t param1, int32_t param2,
                        int32_t tam) {
    if (pid == 0) {
        pid = obter_pid(obter_pid());
    }

    if (strlen(arquivo_out) == 0) {
        char* num = itoa(pid, BASE_DECIMAL);
        memcpy(arquivo_out, PREFIXO_STDOUT, strlen(PREFIXO_STDOUT) + 1);
        strcat(arquivo_out, num);
        memcpy(arquivo_in, PREFIXO_STDIN, strlen(PREFIXO_STDIN) + 1);
        strcat(arquivo_in, num);
    }

    bloco->codigo = cod;
    bloco->pid = pid;
    bloco->param1 = param1;
    bloco->param2 = param2;
    bloco->tam = tam;
    memcpy(bloco->in, arquivo_in, strlen(arquivo_in) + 1);
    memcpy(bloco->out, arquivo_out, strlen(arquivo_out) + 1);
}

void alterar_cor(int32_t texto, int32_t fundo) {
    uint8_t msg[TAM_MSG_IPC];

    BlocoConsole b;
    criar_bloco(&b, CONSOLE_COD_CONFIG_COR, texto, fundo, 0);

    memcpy(msg, (uint8_t*)&b, sizeof(BlocoConsole));
    enviar_receber_msg(CONSOLE_PORTA_SERVIDOR, msg);
}

void config_cursor(int32_t val) {
    uint8_t msg[TAM_MSG_IPC];

    BlocoConsole b;
    criar_bloco(&b, CONSOLE_COD_HABILITAR_CURSOR, val, 0, 0);

    memcpy(msg, (uint8_t*)&b, sizeof(BlocoConsole));
    enviar_receber_msg(CONSOLE_PORTA_SERVIDOR, msg);
}

void posicionar_cursor(int32_t x, int32_t y) {
    uint8_t msg[TAM_MSG_IPC];

    BlocoConsole b;
    criar_bloco(&b, CONSOLE_COD_ALTERAR_POS, x, y, 0);

    memcpy(msg, (uint8_t*)&b, sizeof(BlocoConsole));
    enviar_receber_msg(CONSOLE_PORTA_SERVIDOR, msg);
}

void cls() {
    uint8_t msg[TAM_MSG_IPC];

    BlocoConsole b;
    criar_bloco(&b, CONSOLE_COD_LIMPAR_TELA, 0, 0, 0);

    memcpy(msg, (uint8_t*)&b, sizeof(BlocoConsole));
    enviar_receber_msg(CONSOLE_PORTA_SERVIDOR, msg);
}

// leitura e escrita na memória de vídeo
void ler_mem_video(int16_t* dados, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    uint8_t msg[TAM_MSG_IPC];

    // cada parâmetro leva x na metade alta e y na metade baixa
    int32_t param1 = ((x1 & MASCARA_16_BITS) << DESLOCAMENTO_16_BITS) | (y1 & MASCARA_16_BITS);
    int32_t param2 = ((x2 & MASCARA_16_BITS) << DESLOCAMENTO_16_BITS) | (y2 & MASCARA_16_BITS);

    BlocoConsole b;
    criar_bloco(&b, CONSOLE_COD_LER_VIDEO_MEM, param1, param2, 0);

    memcpy(msg, (uint8_t*)&b, sizeof(BlocoConsole));
    enviar_receber_msg(CONSOLE_PORTA_SERVIDOR, msg);

    if ((x1 < VIDEO_COLUNAS) && (x2 < VIDEO_COLUNAS) && (y1 < VIDEO_LINHAS) &&
        (y2 < VIDEO_LINHAS)) {
        int32_t tam = (x2 - x1) + 1 * (y2 - y1) + 1;
        DESCRITOR desc = abrir(arquivo_out, 'A');
        ler(desc, (char*)dados, tam * VIDEO_BYTES_POR_CELULA);
        fechar(desc);
    }
}

void esc_mem_video(int16_t* dados, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    uint8_t msg[TAM_MSG_IPC];

    // cada parâmetro leva x na metade alta e y na metade baixa
    int32_t param1 = ((x1 & MASCARA_16_BITS) << DESLOCAMENTO_16_BITS) | (y1 & MASCARA_16_BITS);
    int32_t param2 = ((x2 & MASCARA_16_BITS) << DESLOCAMENTO_16_BITS) | (y2 & MASCARA_16_BITS);

    BlocoConsole b;
    criar_bloco(&b, CONSOLE_COD_ESC_VIDEO_MEM, param1, param2, 0);

    // a região precisa ser gravada no arquivo antes de avisar o servidor
    if ((x1 < VIDEO_COLUNAS) && (x2 < VIDEO_COLUNAS) && (y1 < VIDEO_LINHAS) &&
        (y2 < VIDEO_LINHAS)) {
        int32_t tam = (x2 - x1 + 1) * (y2 - y1 + 1);
        DESCRITOR desc = abrir(arquivo_out, 'a');
        escrever(desc, (char*)dados, tam * VIDEO_BYTES_POR_CELULA);
        fechar(desc);
    }

    memcpy(msg, (uint8_t*)&b, sizeof(BlocoConsole));
    enviar_receber_msg(CONSOLE_PORTA_SERVIDOR, msg);
}

// impressão e leitura de caracteres
static void flush() {
    int32_t serv;

    // garante que o caminho de saída já exista antes de gravar o buffer no VFS
    if (pid == 0 || strlen(arquivo_out) == 0) {
        BlocoConsole bloco_inicial;
        criar_bloco(&bloco_inicial, CONSOLE_COD_IMPRIMIR, 0, 0, 0);
    }

    int32_t arq = _abrir(arquivo_out, 'a', &serv);
    if (arq > 0 && pos > 0) {
        escrever(arq, buffer, pos);
        _fechar(arq);
    }

    // Monta a mensagem IPC por último para syscalls profundas não a sobrescreverem
    static uint8_t msg[TAM_MSG_IPC];
    BlocoConsole b;
    criar_bloco(&b, CONSOLE_COD_IMPRIMIR, pos, 0, pos);

    if (pos > 0 && pos <= MAX_CARGA_INLINE) {
        memcpy(b.in, buffer, pos);
        b.in[pos] = '\0';
    }

    memset(msg, 0, sizeof(msg));
    memcpy(msg, (uint8_t*)&b, sizeof(BlocoConsole));
    enviar_receber_msg(CONSOLE_PORTA_SERVIDOR, msg);

    pos = 0;
}

void puts(uint8_t* texto) {
    size_t tam = strlen(texto);

    // sem espaço para o texto inteiro: despeja o que já está acumulado
    if ((pos + tam) > TAM_BUFFER_SAIDA) {
        flush();
    }

    if (tam < TAM_BUFFER_SAIDA) {
        memcpy(&buffer[pos], texto, tam);
        pos += tam;
    }
}

void putch(uint8_t c) {
    buffer[pos] = c;
    pos++;
}

void scanf(const char* mascara, void* param) {
    int32_t serv;

    char buf_entrada[TAM_BUFFER_ENTRADA];
    memset(buf_entrada, 0, sizeof(buf_entrada));

    uint8_t msg[TAM_MSG_IPC];

    BlocoConsole b;
    criar_bloco(&b, CONSOLE_COD_LER_TECLAS, 0, 0, 0);

    memcpy(msg, (uint8_t*)&b, sizeof(BlocoConsole));
    enviar_receber_msg(CONSOLE_PORTA_SERVIDOR, msg);

    int32_t arq = _abrir(arquivo_in, 'A', &serv);
    if (arq > 0) {
        int32_t ret = ler(arq, buf_entrada, sizeof(buf_entrada) - 1);
        if (ret >= 0 && ret < (int32_t)sizeof(buf_entrada)) {
            buf_entrada[ret] = '\0';
        } else {
            buf_entrada[sizeof(buf_entrada) - 1] = '\0';
        }
        _fechar(arq);
    }

    if (!strcmp("%d", mascara)) {
        int32_t* valor = param;
        *valor = atoi(buf_entrada);
    } else if (!strcmp("%f", mascara)) {
        double* valor = param;
        *valor = strtod(buf_entrada, NULL);
    } else if (!strcmp("%c", mascara)) {
        char* valor = param;
        *valor = buf_entrada[0];
    } else if (!strcmp("%s", mascara)) {
        char* valor = param;
        size_t tam = strlen(buf_entrada);
        memcpy(valor, buf_entrada, tam);
        valor[tam] = '\0';
    }
}

int32_t getchar(char* c) {
    uint8_t msg[TAM_MSG_IPC];

    BlocoConsole b;
    criar_bloco(&b, CONSOLE_COD_ALTERAR_CONF_TECLADO, 0, 1, 0);

    memcpy(msg, (uint8_t*)&b, sizeof(BlocoConsole));
    enviar_receber_msg(CONSOLE_PORTA_SERVIDOR, msg);

    // msg[0] traz o código do caractere pressionado
    *c = msg[0];

    // msg[1] traz 1 se a tecla foi pressionada e 0 se foi liberada
    return msg[1];
}

// aceita um número variável de parâmetros, como o printf da libc
void printf(const char* text, ...) {
    va_list argumentos;

    // a busca pelos argumentos começa depois de text, que é o parâmetro fixo
    va_start(argumentos, text);

    size_t tam = strlen(text);

    // indica que o caractere anterior era o '%' de um especificador
    int32_t escape = 0;

    for (size_t i = 0; i < tam; i++) {
        if (text[i] == '%') {
            // '%' repetido significa que o próprio '%' deve ser impresso
            if (escape) {
                escape = 0;
                putch('%');
            } else {
                escape = 1;
            }
            continue;
        }

        // %d: próximo argumento como inteiro decimal
        if ((text[i] == 'd') && (escape)) {
            char buf[TAM_BUFFER_NUMERO];
            memset(buf, '\0', sizeof(buf));

            const int32_t valor = (int32_t)va_arg(argumentos, const int32_t);
            char* snum = itoa2(valor, BASE_DECIMAL, buf);
            puts(snum);
            escape = 0;
            continue;
        }

        // %x: próximo argumento como inteiro hexadecimal
        if ((text[i] == 'x') && (escape)) {
            char buf[TAM_BUFFER_NUMERO];
            memset(buf, '\0', sizeof(buf));

            const int32_t valor = (int32_t)va_arg(argumentos, const int32_t);
            char* snum = itoa2(valor, BASE_HEXADECIMAL, buf);
            puts(snum);
            escape = 0;
            continue;
        }

        // %f: próximo argumento como double; controle de precisão não é tratado
        if ((text[i] == 'f') && (escape)) {
            double valor = (double)va_arg(argumentos, const double);
            char* buf = ftoa(valor);
            puts(buf);
            escape = 0;
            continue;
        }

        // %c: próximo argumento como caractere
        if ((text[i] == 'c') && (escape)) {
            const char valor = (char)va_arg(argumentos, const char);
            putch(valor);
            escape = 0;
            continue;
        }

        // %s: próximo argumento como ponteiro para string terminada em '\0'
        if ((text[i] == 's') && (escape)) {
            const char* valor = va_arg(argumentos, const char*);
            puts(valor);
            escape = 0;
            continue;
        }

        // fora de um especificador, o caractere é impresso como está
        escape = 0;
        putch(text[i]);
    }

    // enviar dados para o servidor do console
    flush();

    va_end(argumentos);
}
