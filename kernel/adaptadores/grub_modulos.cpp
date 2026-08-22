#include "grub_modulos.hpp"
#include "memoria.h"
#include "processo.h"
#include "vfs.h"
#include "smp.h"
#include "util.h"
#include "arch/x86/boot/multiboot.hpp"
#include "hal/constants.hpp"

using hal::POS_INICIAL_KERNEL;

static const char* const kModulosMenu[] = {"timer",   "ide",    "hdd",   "console",
                                           "iso9660", "editor", "doc.txt", "shell",
                                           "idle",    "tetris", "tramp"};
static const int32_t kQtdModulosMenu = sizeof(kModulosMenu) / sizeof(kModulosMenu[0]);

static int32_t extrair_flag_modulo(uint8_t* cmdline, int32_t* pos_param) {
    int32_t tam_cmd = strlen(reinterpret_cast<char*>(cmdline));

    for (int32_t pos = tam_cmd - 1; pos >= 0; pos--) {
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

static void extrair_nome_modulo(uint8_t* cmdline, int32_t pos_param, int32_t indice,
                                char* nome_modulo) {
    int32_t pos_nome = -1;

    for (int32_t pos = pos_param - 2; pos >= 0; pos--) {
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
    int32_t pasta, arq, pos_param;

    vfs.abrir("/modulos", 'D', &pasta);
    vfs.fechar(pasta);

    mbd =
        reinterpret_cast<MULTIBOOT_INFO*>(reinterpret_cast<uint32_t>(mbd) + POS_INICIAL_KERNEL);
    MULTIBOOT_MOD_LIST* modulos = reinterpret_cast<MULTIBOOT_MOD_LIST*>(
        static_cast<uint32_t>(mbd->mods_addr) + POS_INICIAL_KERNEL);

    for (int32_t i = 0; i < static_cast<int32_t>(mbd->mods_count); i++) {
        uint8_t* imagem =
            reinterpret_cast<uint8_t*>(modulos[i].mod_start + POS_INICIAL_KERNEL);
        uint8_t cmdline_buf[128];
        uint8_t* cmdline_orig = reinterpret_cast<uint8_t*>(
            static_cast<int32_t>(modulos[i].cmdline) + POS_INICIAL_KERNEL);

        memset(cmdline_buf, '\0', sizeof(cmdline_buf));
        if (cmdline_orig) {
            int32_t tam = strlen(reinterpret_cast<char*>(cmdline_orig));
            if (tam >= static_cast<int32_t>(sizeof(cmdline_buf))) {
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
            escalonador.adicionar_processo(reinterpret_cast<uint8_t*>(nome_modulo), imagem,
                                           Processo::DRIVER, 0, NULL);
        } else if (!strcmp(flag, "APP_INI")) {
            int32_t ret = escalonador.adicionar_processo(reinterpret_cast<uint8_t*>(nome_modulo),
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
            vfs.abrir(reinterpret_cast<uint8_t*>(nome), 'a', &arq);
            vfs.escrever(arq, imagem, modulos[i].mod_end - modulos[i].mod_start);
            vfs.fechar(arq);
        }
    }
}
