#include "sistema.h"
#include "util.h"
#include "lista.h"
#include "io.h"
#include "sistimer.h"
#include "ide.h"

const int32_t TAM = 1024;

int32_t A[TAM];
int32_t B[TAM];
int32_t C[TAM];

struct TBloco {
    PID pid;
    int32_t ini;
    int32_t fim;
};

void thread_teste() {
    char msg[100];
    memcpy(msg, "MENSAGEM TESTE", strlen("MENSAGEM TESTE") + 1);
    enviar_receber_msg(1001, msg);

    sair();
}

//------------processo para testes
main(int32_t argc, char** args) {
    uint8_t tecla, msg[100];
    uint32_t cont = 0;
    PID pid = obter_pid();

    // TESTE das CHAMADAS DO SISTEMA
    printf("Testando SBK   ");
    int32_t topo = sbk(4096);
    int32_t topo2 = sbk(4096);

    if (topo == (topo2 - 4096)) {
        alterar_cor(VID_COLOR_VERDE, VID_COLOR_PRETO);
        printf("ok\n");
        alterar_cor(VID_COLOR_BRANCO, VID_COLOR_PRETO);
    } else {
        alterar_cor(VID_COLOR_VERMELHO, VID_COLOR_PRETO);
        printf("erro\n");
        alterar_cor(VID_COLOR_BRANCO, VID_COLOR_PRETO);
    }

    escutar_porta(1001);
    printf("Testando Criacao de Threads ");

    PID pid_thread = criar_thread(thread_teste);

    if (pid_thread != 0) {
        alterar_cor(VID_COLOR_VERDE, VID_COLOR_PRETO);
        printf("ok\n");
        alterar_cor(VID_COLOR_BRANCO, VID_COLOR_PRETO);
    } else {
        alterar_cor(VID_COLOR_VERMELHO, VID_COLOR_PRETO);
        printf("erro\n");
        alterar_cor(VID_COLOR_BRANCO, VID_COLOR_PRETO);
    }

    printf("Testando comunicação entre processos  ");
    receber_msg(msg, 1001);

    if (!strcmp(msg, "MENSAGEM TESTE")) {
        alterar_cor(VID_COLOR_VERDE, VID_COLOR_PRETO);
        printf("ok\n");
        alterar_cor(VID_COLOR_BRANCO, VID_COLOR_PRETO);
    } else {
        alterar_cor(VID_COLOR_VERMELHO, VID_COLOR_PRETO);
        printf("erro\n");
        alterar_cor(VID_COLOR_BRANCO, VID_COLOR_PRETO);
    }

    printf("Testando VFS ");
    int32_t erro = 0, descritor = abrir("/arquivoteste", 'a');
    char buf[10];
    escrever(descritor, "A", 1);
    fechar(descritor);

    descritor = abrir("/arquivoteste", 'A');
    escrever(descritor, "A", 1);
    fechar(descritor);

    descritor = abrir("/arquivoteste", 'A');
    ler(descritor, buf, 2);
    fechar(descritor);

    if (buf[0] != 'A' || buf[1] != 'A') {
        erro = 1;
    }

    buf[0] = ' ';
    buf[1] = ' ';

    descritor = abrir("/arquivoteste", 'a');
    ler(descritor, buf, 2);
    fechar(descritor);

    if (buf[0] != ' ' || buf[1] != ' ') {
        erro = 1;
    }

    descritor = abrir("/arquivoteste", 'a');
    excluir(descritor);
    descritor = abrir("/arquivoteste", 'b');

    if (descritor != 0) {
        erro = 1;
    }

    if (erro) {
        alterar_cor(VID_COLOR_VERDE, VID_COLOR_PRETO);
        printf("ok\n");
        alterar_cor(VID_COLOR_BRANCO, VID_COLOR_PRETO);
    } else {
        alterar_cor(VID_COLOR_VERMELHO, VID_COLOR_PRETO);
        printf("erro\n");
        alterar_cor(VID_COLOR_BRANCO, VID_COLOR_PRETO);
    }

    printf("Pressione qualquer tecla para finalizar\n");
    getchar(&tecla);
    sair();

} // fim da main
