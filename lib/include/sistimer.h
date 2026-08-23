#ifndef _SISTIMER
#define _SISTIMER

#include "hal/tipos.hpp"

/*
 * Pedido ao driver de timer (mesmo layout do driver).
 * Ver drivers/timer/include/timer.hpp.
 */
struct BlocoTimer {
    int32_t codigo;
    PID pid;
    int32_t param1;
    int32_t param2;
};

struct Relogio {
    uint32_t hora;
    uint32_t min;
    uint32_t seg;
    uint32_t ms;
    uint32_t ms_dia;
    int32_t bcd;
    int32_t hora24;
};

void esperar(int32_t milisegundos);
void obter_relogio(Relogio&);
double pit();
int32_t rand();
void srand(uint32_t semente);

#endif