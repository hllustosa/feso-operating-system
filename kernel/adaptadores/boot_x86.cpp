#include "hal/boot_info.hpp"
#include "arch/x86/boot/multiboot.hpp"
#include "hal/constants.hpp"

namespace {

constexpr size_t MAX_REGIOES_BOOT = 64;
constexpr size_t MAX_MODULOS_BOOT = 32;
constexpr size_t MAX_ARGV = 64;
constexpr size_t TAM_CMDLINE = 256;

hal::RegiaoMemoria regioes_buf[MAX_REGIOES_BOOT];
hal::ModuloBoot modulos_buf[MAX_MODULOS_BOOT];
char cmdline_buf[TAM_CMDLINE];
char* argv_buf[MAX_ARGV];
hal::InformacaoBoot info_global;

void montar_argv(hal::InformacaoBoot* info) {
    info->argc = 0;
    info->argv = argv_buf;

    if (!info->linha_comando || info->linha_comando[0] == '\0') {
        argv_buf[0] = const_cast<char*>("kernel");
        info->argc = 1;
        return;
    }

    size_t n = 0;
    while (info->linha_comando[n] != '\0' && n + 1 < TAM_CMDLINE) {
        cmdline_buf[n] = info->linha_comando[n];
        n++;
    }
    cmdline_buf[n] = '\0';

    char* p = cmdline_buf;
    while (*p != '\0' && info->argc < static_cast<int32_t>(MAX_ARGV)) {
        while (*p == ' ' || *p == '\t') {
            p++;
        }
        if (*p == '\0') {
            break;
        }
        argv_buf[info->argc++] = p;
        while (*p != '\0' && *p != ' ' && *p != '\t') {
            p++;
        }
        if (*p != '\0') {
            *p = '\0';
            p++;
        }
    }

    if (info->argc == 0) {
        argv_buf[0] = const_cast<char*>("kernel");
        info->argc = 1;
    }
}

} // namespace

namespace hal {

InformacaoBoot boot_info_de_multiboot(const void* multiboot_bruto, END_FISICO fim_kernel,
                                      uint32_t endereco_pilha) {
    InformacaoBoot info;
    info.multiboot_bruto = 0;
    info.memoria_inferior_kb = 0;
    info.memoria_superior_kb = 0;
    info.regioes = 0;
    info.qtd_regioes = 0;
    info.modulos = 0;
    info.qtd_modulos = 0;
    info.fim_kernel = fim_kernel;
    info.endereco_pilha = endereco_pilha;
    info.linha_comando = "";
    info.argc = 0;
    info.argv = 0;

    if (!multiboot_bruto) {
        montar_argv(&info);
        return info;
    }

    const MULTIBOOT_INFO* mbd = reinterpret_cast<const MULTIBOOT_INFO*>(
        reinterpret_cast<uintptr_t>(multiboot_bruto) + POS_INICIAL_KERNEL);

    info.multiboot_bruto = multiboot_bruto;
    info.memoria_inferior_kb = mbd->mem_lower;
    info.memoria_superior_kb = mbd->mem_upper;

    if (mbd->flags & 0x04) {
        info.linha_comando = reinterpret_cast<const char*>(static_cast<uintptr_t>(mbd->cmdline) +
                                                           POS_INICIAL_KERNEL);
    }

    if (mbd->flags & 0x40) {
        const uint8_t* cursor = reinterpret_cast<const uint8_t*>(
            static_cast<uintptr_t>(mbd->mmap_addr) + POS_INICIAL_KERNEL);
        const uint8_t* fim = cursor + mbd->mmap_length;
        size_t n = 0;

        while (cursor < fim && n < MAX_REGIOES_BOOT) {
            const MULTIBOOT_MEMORY_MAP* entrada =
                reinterpret_cast<const MULTIBOOT_MEMORY_MAP*>(cursor);

            regioes_buf[n].endereco_base = entrada->base_addr_low;
            regioes_buf[n].tamanho = entrada->length_low;
            regioes_buf[n].tipo = entrada->type;
            n++;

            cursor += entrada->size + sizeof(entrada->size);
        }

        info.regioes = regioes_buf;
        info.qtd_regioes = n;
    }

    if (mbd->mods_count > 0) {
        const MULTIBOOT_MOD_LIST* mods = reinterpret_cast<const MULTIBOOT_MOD_LIST*>(
            static_cast<uintptr_t>(mbd->mods_addr) + POS_INICIAL_KERNEL);
        size_t n = mbd->mods_count;
        if (n > MAX_MODULOS_BOOT) {
            n = MAX_MODULOS_BOOT;
        }

        for (size_t i = 0; i < n; i++) {
            modulos_buf[i].inicio = mods[i].mod_start;
            modulos_buf[i].fim = mods[i].mod_end;
            modulos_buf[i].linha_comando =
                mods[i].cmdline != 0
                    ? reinterpret_cast<const char*>(mods[i].cmdline + POS_INICIAL_KERNEL)
                    : 0;
        }

        info.modulos = modulos_buf;
        info.qtd_modulos = n;
    }

    montar_argv(&info);
    return info;
}

const InformacaoBoot& boot_info(int32_t argc, char** argv) {
    info_global.argc = argc;
    info_global.argv = argv;
    return info_global;
}

const InformacaoBoot& boot_info() {
    return info_global;
}

} // namespace hal

extern "C" void boot_entrada(void* multiboot_bruto, uint32_t fim_kernel, uint32_t endereco_pilha) {
    info_global = hal::boot_info_de_multiboot(multiboot_bruto, fim_kernel, endereco_pilha);
    kmain(info_global.argc, info_global.argv);
}
