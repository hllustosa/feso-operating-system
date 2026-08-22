#ifndef HAL_BOOT_INFO_HPP
#define HAL_BOOT_INFO_HPP

#include "feso/inteiros.hpp"

namespace hal {

struct ModuloBoot {
    const uint8_t* dados;
    size_t         tamanho;
    const char*         linha_comando;
};

struct RegiaoMemoria {
    uint32_t endereco_base;
    uint32_t tamanho;
    uint32_t tipo;
};

struct InformacaoBoot {
    uint32_t              memoria_inferior_kb;
    uint32_t              memoria_superior_kb;
    const RegiaoMemoria*       regioes;
    size_t                qtd_regioes;
    const ModuloBoot*          modulos;
    size_t                qtd_modulos;
    const void*                multiboot_bruto;
};

/** Converte estrutura Multiboot bruta (x86) em InformacaoBoot portável. */
InformacaoBoot boot_info_de_multiboot(const void* multiboot_bruto);

} // namespace hal

#endif
