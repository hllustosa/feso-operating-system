#include "sistimer.h"
#include "sistema.h"
#include "util.h"

static uint32_t proximo = 1; // usado pelo rand

void esperar(int32_t milisegundos) {
    uint8_t msg[100];

    // criando bloco de comunicação com o servidor
    Bloco_Timer b;
    b.codigo = 1;
    b.pid = obter_pid();
    b.param1 = milisegundos;
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Timer));

    // enviando mensagem para porta 81 (timer)
    enviar_receber_msg(81, msg);
}

void obter_relogio(Relogio& r) {
    uint8_t msg[100];

    // criando bloco de comunicação com o servidor
    Bloco_Timer b;
    b.codigo = 2;
    b.pid = obter_pid();
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Timer));

    // enviando mensagem para porta 81 (timer)
    enviar_receber_msg(81, msg);

    memcpy((uint8_t*)&r, msg, sizeof(Relogio));
}

double pit() {
    double retorno;
    uint8_t msg[100];

    // criando bloco de comunicação com o servidor
    Bloco_Timer b;
    b.codigo = 3;
    b.pid = obter_pid();
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Timer));

    // enviando mensagem para porta 81 (timer)
    enviar_receber_msg(81, msg);

    memcpy((uint8_t*)&retorno, msg, sizeof(double));
    return retorno;
}

int32_t rand(void) // RAND_MAX assumed to be 32767
{
    proximo = proximo * 1103515245 + 12345;
    return (uint32_t)(proximo / 65536) /* % 32768*/; //< sem mod, valor max = 2^16
}

void srand(uint32_t semente) {
    proximo = semente;
}