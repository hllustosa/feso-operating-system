#include "grub_modulos.hpp"
#include "Memoria.h"
#include "Processo.h"
#include "Vfs.h"
#include "smp.h"
#include "Util.h"
#include "arch/x86/boot/multiboot.hpp"
#include "hal/constants.hpp"

using hal::POS_INICIAL_KERNEL;

static const char* const kModulosMenu[] = {"timer.o",   "ide.o",    "hdd.o",   "console.o",
                                           "iso9660.o", "editor.o", "doc.txt", "shell.o",
                                           "idle.o",    "tetris.o", "tramp.o"};
static const int kQtdModulosMenu = sizeof(kModulosMenu) / sizeof(kModulosMenu[0]);

static int extrair_flag_modulo(unsigned char* cmdline, int* pos_param) {
    int tam_cmd = strlen(reinterpret_cast<char*>(cmdline));

    for (int pos = tam_cmd - 1; pos >= 0; pos--) {
        if (cmdline[pos] == '-') {
            cmdline[pos] = '\0';
            *pos_param = pos + 1;
            return 1;
        }
        if (cmdline[pos] == ' ') {
            cmdline[pos] = '\0';
        }
    }
    return 0;
}

static void extrair_nome_modulo(unsigned char* cmdline, int pos_param, int indice,
                                char* nome_modulo) {
    int pos_nome = -1;

    for (int pos = pos_param - 2; pos >= 0; pos--) {
        if (cmdline[pos] == '/') {
            pos_nome = pos + 1;
            break;
        }
        if (cmdline[pos] == ' ') {
            cmdline[pos] = '\0';
        }
    }

    if (pos_nome >= 0) {
        memcpy(nome_modulo, &cmdline[pos_nome],
               strlen(reinterpret_cast<char*>(&cmdline[pos_nome])) + 1);
    } else if (indice >= 0 && indice < kQtdModulosMenu) {
        memcpy(nome_modulo, kModulosMenu[indice], strlen(kModulosMenu[indice]) + 1);
    } else {
        nome_modulo[0] = '\0';
    }
}

void inicializar_modulos_grub(MULTIBOOT_INFO* mbd) {
    char nome[25], nome_modulo[25];
    int pasta, arq, pos_param;

    vfs.abrir("/modulos", 'D', &pasta);
    vfs.fechar(pasta);

    mbd =
        reinterpret_cast<MULTIBOOT_INFO*>(reinterpret_cast<unsigned int>(mbd) + POS_INICIAL_KERNEL);
    MULTIBOOT_MOD_LIST* modulos = reinterpret_cast<MULTIBOOT_MOD_LIST*>(
        static_cast<unsigned int>(mbd->mods_addr) + POS_INICIAL_KERNEL);

    for (int i = 0; i < static_cast<int>(mbd->mods_count); i++) {
        unsigned char* imagem =
            reinterpret_cast<unsigned char*>(modulos[i].mod_start + POS_INICIAL_KERNEL);
        unsigned char cmdline_buf[128];
        unsigned char* cmdline_orig = reinterpret_cast<unsigned char*>(
            static_cast<int>(modulos[i].cmdline) + POS_INICIAL_KERNEL);

        memset(cmdline_buf, '\0', sizeof(cmdline_buf));
        if (cmdline_orig) {
            int tam = strlen(reinterpret_cast<char*>(cmdline_orig));
            if (tam >= static_cast<int>(sizeof(cmdline_buf))) {
                tam = sizeof(cmdline_buf) - 1;
            }
            memcpy(cmdline_buf, cmdline_orig, tam);
        }

        pos_param = 0;
        if (!extrair_flag_modulo(cmdline_buf, &pos_param)) {
            continue;
        }

        memset(nome_modulo, '\0', sizeof(nome_modulo));
        extrair_nome_modulo(cmdline_buf, pos_param, i, nome_modulo);

        const char* flag = reinterpret_cast<char*>(&cmdline_buf[pos_param]);

        if (!strcmp(flag, "DRIVER")) {
            escalonador.adicionar_processo(reinterpret_cast<unsigned char*>(nome_modulo), imagem,
                                           Processo::DRIVER, 0, NULL);
        } else if (!strcmp(flag, "APP_INI")) {
            int ret = escalonador.adicionar_processo(reinterpret_cast<unsigned char*>(nome_modulo),
                                                     imagem, Processo::USUARIO, 0, NULL);
            dbg(ret == 1 ? 's' : 'f');
        } else if (!strcmp(flag, "TRAMP")) {
            multiproc.carregar_codigo_trampolim(reinterpret_cast<char*>(imagem));
        } else if (!strcmp(flag, "IDLE")) {
            escalonador.adicionar_idle(imagem);
        }

        memset(nome, '\0', sizeof(nome));
        memcpy(nome, "/modulos/", strlen("/modulos/") + 1);
        if (nome_modulo[0] != '\0') {
            strcat(nome, nome_modulo);
            vfs.abrir(reinterpret_cast<unsigned char*>(nome), 'a', &arq);
            vfs.escrever(arq, imagem, modulos[i].mod_end - modulos[i].mod_start);
            vfs.fechar(arq);
        }
    }
}
