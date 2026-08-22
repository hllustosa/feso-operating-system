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

// Função para calcula a soma de duas matrizes
void calcular() {
    PID pid = obter_pid();
    TBloco b;
    b.pid = pid;
    char msg[100];

    memcpy(msg, (char*)&b, sizeof(TBloco));
    enviar_receber_msg(1001, msg);
    memcpy((char*)&b, msg, sizeof(TBloco));

    for (int32_t i = b.ini; i < b.fim; i++) {
        for (int32_t j = 0; j < 10000000; j++) {
            ;
        }
        C[i] = B[i] + A[i];
    }

    enviar_msg(1001, msg);

    sair();
}

//------------processo para testes
main(int32_t argc, char** args) {
    uint8_t tecla, msg[100];
    uint32_t cont = 0;
    PID pid = obter_pid();

    Relogio r;

    int32_t t0;
    obter_relogio(r);
    t0 = r.ms_dia;

    if (argc == 1) {
        escutar_porta(1001);
        int32_t qtd_threads = atoi(args[0]);

        for (int32_t i = 0; i < TAM; i++) {
            A[i] = B[i] = i;
        }

        printf("%d\n", qtd_threads);

        for (int32_t i = 0; i < qtd_threads; i++) {
            int32_t t = criar_thread(calcular);
            receber_msg(msg, MSG_QLQR_PORTA);

            TBloco b;
            b.ini = i * TAM / qtd_threads;
            b.fim = b.ini + TAM / qtd_threads;

            printf("recebeu %d\n", t);
            memcpy(msg, (char*)&b, sizeof(TBloco));

            enviar_msg_pid(t, msg);
        }

        for (int32_t i = 0; i < qtd_threads; i++) {
            receber_msg(msg, MSG_QLQR_PORTA);
        }

        obter_relogio(r);
        int32_t t1 = r.ms_dia;

        DESCRITOR desc = abrir("/resultado", 'a');

        for (int32_t i = 0; i < TAM; i++) {
            escrever(desc, itoa(C[i], 10), strlen(itoa(C[i], 10)));
            escrever(desc, "\n", 1);
        }

        escrever(desc, "\n", 1);
        escrever(desc, itoa(t1 - t0, 10), strlen(itoa(t1 - t0, 10)));
        fechar(desc);
    }

    sair();

} // fim da main
