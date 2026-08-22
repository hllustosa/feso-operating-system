#include "util.h"
#include "io.h"
#include "sistema.h"

// processo de tempo ocioso do sistema(idle)
main(int32_t argc, char* args[]) {
    // ocupando CPU
    for (;;) {
        asm volatile("hlt");
    }; // paralizando CPU até que uma interrupção ocorra
       // sair();
}