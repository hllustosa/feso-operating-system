#include "sistema.h"
#include "util.h"
#include "lista.h"
#include "io.h"
#include "sistimer.h"
#include "ide.h"

//------------processo para testes
main(int argc, char** args) {
    char tecla;
    for (;;) {
        getchar(&tecla);
        printf("%d\n", tecla);
    }
    sair();

} // fim da main
