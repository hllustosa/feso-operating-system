#include "grub_modulos.hpp"
#include "memoria.h"
#include "processo.h"
#include "virtual_fs.h"
#include "smp.h"
#include "util.h"
#include "hal/mm.hpp"

using hal::InformacaoBoot;
using hal::virt_de_fisico;

static const char* const kModulosMenu[] = {"timer",   "ide",    "hdd",     "console",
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

void inicializar_modulos_boot(const InformacaoBoot& info) {
    char nome[25], nome_modulo[25];
    int32_t pasta, arq, pos_param;

    virtual_fs.abrir("/modulos", 'D', &pasta);
    virtual_fs.fechar(pasta);

    for (size_t i = 0; i < info.qtd_modulos; i++) {
        uint8_t* imagem = reinterpret_cast<uint8_t*>(virt_de_fisico(info.modulos[i].inicio));
        size_t tamanho_modulo = info.modulos[i].fim - info.modulos[i].inicio;

        uint8_t cmdline_buf[128];
        memset(cmdline_buf, '\0', sizeof(cmdline_buf));
        if (info.modulos[i].linha_comando) {
            int32_t tam = strlen(info.modulos[i].linha_comando);
            if (tam >= static_cast<int32_t>(sizeof(cmdline_buf))) {
                tam = sizeof(cmdline_buf) - 1;
            }
            memcpy(cmdline_buf, info.modulos[i].linha_comando, tam);
        }

        pos_param = 0;
        if (!extrair_flag_modulo(cmdline_buf, &pos_param)) {
            continue;
        }

        memset(nome_modulo, '\0', sizeof(nome_modulo));
        extrair_nome_modulo(cmdline_buf, pos_param, static_cast<int32_t>(i), nome_modulo);

        const char* flag = reinterpret_cast<char*>(&cmdline_buf[pos_param]);

        if (!strcmp(flag, "DRIVER")) {
            escalonador.adicionar_processo(reinterpret_cast<uint8_t*>(nome_modulo), imagem,
                                           Processo::DRIVER, 0, NULL);
        } else if (!strcmp(flag, "APP_INI")) {
            escalonador.adicionar_processo(reinterpret_cast<uint8_t*>(nome_modulo), imagem,
                                           Processo::USUARIO, 0, NULL);
        } else if (!strcmp(flag, "TRAMP")) {
            multiproc.carregar_codigo_trampolim(reinterpret_cast<char*>(imagem));
        } else if (!strcmp(flag, "IDLE")) {
            escalonador.adicionar_idle(imagem);
        }

        memset(nome, '\0', sizeof(nome));
        memcpy(nome, "/modulos/", strlen("/modulos/") + 1);
        if (nome_modulo[0] != '\0') {
            strcat(nome, nome_modulo);
            virtual_fs.abrir(reinterpret_cast<uint8_t*>(nome), 'a', &arq);
            virtual_fs.escrever(arq, imagem, static_cast<int32_t>(tamanho_modulo));
            virtual_fs.fechar(arq);
        }
    }
}
