#include "sistema.h"
#include "util.h"
#include "stdarg.h"
#include "io.h"

uint8_t buffer[512];
uint32_t pos = 0;

char arquivo_out[35];
char arquivo_in[35];

volatile PID pid = 0;
volatile PID pid_retorno = 0;

struct Bloco_Console {
    uint32_t codigo;
    PID pid;
    uint32_t param1, param2;
    uint32_t tam;
    uint8_t in[35];
    uint8_t out[35];
} __attribute__((packed));

void criar_bloco(Bloco_Console* bloco, int32_t cod, int32_t param1, int32_t param2, int32_t tam) {
    if (pid == 0) {
        pid = obter_pid(obter_pid());
    }

    if (strlen(arquivo_out) == 0) {
        char* num = itoa(pid, 10);
        memcpy(arquivo_out, "/dev/stdout", strlen("/dev/stdout") + 1);
        strcat(arquivo_out, num);
        memcpy(arquivo_in, "/dev/stdin", strlen("/dev/stdin") + 1);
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
    uint8_t msg[100];

    // obter pid do processo
    PID pid = obter_pid();

    // criando dados para enviar ao servidor
    Bloco_Console b;
    criar_bloco(&b, 4, texto, fundo, 0);

    // copiando dados para a mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Console));

    // enviando para a porta 80
    enviar_receber_msg(80, msg);
}

void config_cursor(int32_t val) {
    // criando dados para enviar ao servidor
    uint8_t msg[100];

    // criando bloco
    Bloco_Console b;
    criar_bloco(&b, 5, val, 0, 0);

    // copiando dados para a mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Console));

    // enviando para a porta 80
    enviar_receber_msg(80, msg);
}

void posicionar_cursor(int32_t x, int32_t y) {
    // criando dados para enviar ao servidor
    uint8_t msg[100];

    // criando bloco
    Bloco_Console b;
    criar_bloco(&b, 1, x, y, 0);

    // copiando dados para a mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Console));

    // enviando para a porta 80
    enviar_receber_msg(80, msg);
}

void cls() {
    // criando dados para enviar ao servidor
    uint8_t msg[100];

    // criando bloco
    Bloco_Console b;
    criar_bloco(&b, 6, 0, 0, 0);

    // copiando dados para a mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Console));

    // enviando para a porta 80
    enviar_receber_msg(80, msg);
}

// leitura e escrita na memoria de video
void ler_mem_video(int16_t* dados, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    uint8_t msg[100];

    // unindo x1 e y1 e x2 e y2 em dois parâmetros 16 bits para x e 16 para o y
    int32_t param1 = ((x1 & 0x0000FFFF) << 16) | (y1 & 0x0000FFFF);
    int32_t param2 = ((x2 & 0x0000FFFF) << 16) | (y2 & 0x0000FFFF);

    // criando dados para enviar ao servidor
    Bloco_Console b;
    criar_bloco(&b, 7, param1, param2, 0);

    // copiando dados para a mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Console));

    // enviando para a porta 80
    enviar_receber_msg(80, msg);

    if ((x1 < 80) && (x2 < 80) && (y1 < 25) && (y2 < 25)) {
        int32_t tam = (x2 - x1) + 1 * (y2 - y1) + 1;
        DESCRITOR desc = abrir(arquivo_out, 'A');
        ler(desc, (char*)dados, tam * 2);
        fechar(desc);
    }
}

void esc_mem_video(int16_t* dados, int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    uint8_t msg[100];

    // unindo x1 e y1 e x2 e y2 em dois parâmetros 16 bits para x e 16 para o y
    int32_t param1 = ((x1 & 0x0000FFFF) << 16) | (y1 & 0x0000FFFF);
    int32_t param2 = ((x2 & 0x0000FFFF) << 16) | (y2 & 0x0000FFFF);

    // criando dados para enviar ao servidor
    Bloco_Console b;
    criar_bloco(&b, 8, param1, param2, 0);

    if ((x1 < 80) && (x2 < 80) && (y1 < 25) && (y2 < 25)) {
        int32_t tam = (x2 - x1 + 1) * (y2 - y1 + 1);
        DESCRITOR desc = abrir(arquivo_out, 'a');
        escrever(desc, (char*)dados, tam * 2);
        fechar(desc);
    }

    // copiando dados para a mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Console));

    // enviando para a porta 80
    enviar_receber_msg(80, msg);
}

// impressão e leitura de caracteres
void flush() {
    int32_t serv;

    // Ensure stdout path exists, then write the print buffer to VFS first.
    if (pid == 0 || strlen(arquivo_out) == 0) {
        Bloco_Console tmp;
        criar_bloco(&tmp, 0, 0, 0, 0);
    }

    int32_t arq = _abrir(arquivo_out, 'a', &serv);
    if (arq > 0 && pos > 0) {
        escrever(arq, buffer, pos);
        _fechar(arq);
    }

    // Monta a mensagem IPC por último para syscalls profundas não a sobrescreverem
    static uint8_t msg[100];
    Bloco_Console b;
    criar_bloco(&b, 0, pos, 0, pos);

    if (pos > 0 && pos <= 34) {
        memcpy(b.in, buffer, pos);
        b.in[pos] = '\0';
    }

    memset(msg, 0, sizeof(msg));
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Console));
    enviar_receber_msg(80, msg);

    pos = 0;
}

void puts(uint8_t* texto) {
    // calculando tamanho da texto
    int32_t tam = strlen(texto);

    // caso o texto seja maior que tamanho disponível no buffer
    if ((pos + tam) > 512) {
        // enviar dados
        flush();
    }

    if (tam < 512) {
        // copiar dados para a buffer, a partir da posição especificada pela variável pos
        memcpy(&buffer[pos], texto, tam);

        // incrementando pos com o tamanho de dados escrito no buffer
        pos += tam;
    }
}

void putch(uint8_t c) {
    // escrevendo char no buffer
    buffer[pos] = c;

    // incrementando posição no buffer
    pos++;
}

void scanf(const char* mascara, void* param) {
    // va_list armazena todos os argumentos que são passados é função
    // va_list argumentos;

    // inicializa a busca pelos parâmetros, começando a partir do parâmetro mascara
    // va_start(argumentos, mascara);
    int32_t serv;

    char buf_entrada[100];
    memset(buf_entrada, 0, sizeof(buf_entrada));

    uint8_t msg[100];

    Bloco_Console b;
    criar_bloco(&b, 2, 0, 0, 0);

    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Console));

    enviar_receber_msg(80, msg);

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
        int32_t tam = strlen(buf_entrada);
        memcpy(valor, buf_entrada, tam);
        valor[tam] = '\0';
    }

    // limpar lista de argumentos até o final
    // va_end(argumentos);
}

int32_t getchar(char* c) {
    // criando dados para enviar ao servidor
    uint8_t msg[100];

    // criando bloco
    Bloco_Console b;
    criar_bloco(&b, 3, 0, 1, 0);

    // copiando dados para área da mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Console));

    // enviando para a porta 80
    enviar_receber_msg(80, msg);

    // armazendo msg[0] que contém o código do caractere pressionado
    *c = msg[0];

    // retornando msg[1] que contém 1 caso uma tecla tenha sido pressionada
    // ou 0 caso uma tecla tenha sido liberada
    return msg[1];
}

// pode ter um número variável de parâmetros
void printf(const char* text, ...) {
    // va_list armazena todos os argumentos que são passados é função
    va_list argumentos;

    // inicializa a busca pelos parâmetros, começando a partir do parâmetro text
    // que é fixo
    va_start(argumentos, text);

    // obtendo  o tamanho do texto a ser impressos
    int32_t tam = strlen(text);

    // variável para controle dos caracteres de escape
    int32_t escape = 0;

    // for para varrer todos os caracteres especificados em teste
    for (int32_t i = 0; i < tam; i++) {
        // caso seja encontrado o indicador de caractere de escape
        if (text[i] == '%') {
            // se o escape já estiver sendo tratado
            // significa que % foi inserido duas vezes
            // então o caractere de escape deve ser impresso
            if (escape) {
                escape = 0;
                putch('%');
            } else // senão, ativar flag de caractere de escape
            {
                escape = 1;
            }
            continue;
        }

        // caso a letra d seja encontrado depois de um caracte
        // de escape, pegar o próximo parâmetro e exibir como integer
        if ((text[i] == 'd') && (escape)) {
            char buf[32];
            memset(buf, '\0', 32);

            // obter próximo argumento como int
            const int32_t valor = (int32_t)va_arg(argumentos, const int32_t);
            // int val = valor;
            char* snum = itoa2(valor, 10, buf);
            puts(snum);
            escape = 0;
            continue;
        }

        // caso a letra d seja encontrado depois de um caracte
        // de escape, pegar o próximo parâmetro e exibir como integer
        if ((text[i] == 'x') && (escape)) {
            char buf[32];
            memset(buf, '\0', 32);

            // obter próximo argumento como int
            const int32_t valor = (int32_t)va_arg(argumentos, const int32_t);
            // int val = valor;
            char* snum = itoa2(valor, 16, buf);
            puts(snum);
            escape = 0;
            continue;
        }

        // caso a letra f seja encontrado depois de um caracte
        // de escape, pegar o próximo parâmetro e exibir como float
        // controle de precisão não tratada
        if ((text[i] == 'f') && (escape)) {
            char* buf;
            buf[0] = '\0';
            // obter próximo argumento como double
            double valor = (double)va_arg(argumentos, const double);
            buf = ftoa(valor);
            // my_printf("%s",buf);
            puts(buf);
            escape = 0;
            continue;
        }

        // caso a letra c seja encontrado depois de um caracte
        // de escape, pegar o próximo parâmetro e exibir como char
        if ((text[i] == 'c') && (escape)) {
            // obter próximo argumento como char
            const char valor = (char)va_arg(argumentos, const char);
            putch(valor);
            escape = 0;
            continue;
        }

        // caso a letra s seja encontrado depois de um caracte
        // de escape, pegar o próximo parâmetro e exibir como string
        if ((text[i] == 's') && (escape)) {
            // obter próximo argumento como ponteiro para char
            const char* valor = va_arg(argumentos, const char*);
            puts(valor);
            escape = 0;
            continue;
        }

        // se nenhum caractere de escape foi encontrado, imprimir caractere normalmente
        escape = 0;
        putch(text[i]);
    }

    // enviar dados para o servidor do console
    flush();

    // limpar lista de argumentos até o final
    va_end(argumentos);
}
