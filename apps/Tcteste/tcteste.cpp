#include "Sistema.h"
#include "Util.h"
#include "Lista.h"
#include "Io.h"
#include "Sistimer.h"
#include "Ide.h"

//------------processo para testes
main(int argc, char** args) {
    char tecla;
    for (;;) {
        getchar(&tecla);
        printf("%d\n", tecla);
    }
    sair();

} // fim da main
