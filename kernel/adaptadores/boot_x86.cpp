#include "hal/boot_info.hpp"
#include "arch/x86/boot/multiboot.hpp"
#include "hal/constants.hpp"
#include "feso/inteiros.hpp"

namespace hal {

InformacaoBoot boot_info_de_multiboot(const void* multiboot_bruto)
{
    InformacaoBoot info;
    info.multiboot_bruto = 0;
    info.memoria_inferior_kb = 0;
    info.memoria_superior_kb = 0;
    info.regioes = 0;
    info.qtd_regioes = 0;
    info.modulos = 0;
    info.qtd_modulos = 0;

    if (!multiboot_bruto) {
        return info;
    }

    const MULTIBOOT_INFO* mbd = reinterpret_cast<const MULTIBOOT_INFO*>(
        reinterpret_cast<uintptr_t>(multiboot_bruto) + POS_INICIAL_KERNEL);

    info.multiboot_bruto = multiboot_bruto;
    info.memoria_inferior_kb = mbd->mem_lower;
    info.memoria_superior_kb = mbd->mem_upper;

    if (mbd->flags & 0x40) {
        const MULTIBOOT_MEMORY_MAP* mapa = reinterpret_cast<const MULTIBOOT_MEMORY_MAP*>(
            static_cast<uintptr_t>(mbd->mmap_addr) + POS_INICIAL_KERNEL);
        info.regioes = reinterpret_cast<const RegiaoMemoria*>(mapa);
        info.qtd_regioes = mbd->mmap_length / sizeof(MULTIBOOT_MEMORY_MAP);
    }

    if (mbd->mods_count > 0) {
        const MULTIBOOT_MOD_LIST* mods = reinterpret_cast<const MULTIBOOT_MOD_LIST*>(
            static_cast<uintptr_t>(mbd->mods_addr) + POS_INICIAL_KERNEL);
        info.modulos = reinterpret_cast<const ModuloBoot*>(mods);
        info.qtd_modulos = mbd->mods_count;
    }

    return info;
}

} // namespace hal
