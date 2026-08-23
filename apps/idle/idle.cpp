#include "hal/interrupt.hpp"
#include "util.h"
#include "io.h"
#include "sistema.h"

/*
 * Processo de tempo ocioso do sistema (idle). Nunca retorna: para a CPU até a
 * próxima interrupção, devolvendo o processador ao escalonador sem gastar
 * ciclos em espera ativa.
 */
int32_t main(int32_t argc, char* args[]) {
    for (;;) {
        hal::cpu_halt();
    }
}
