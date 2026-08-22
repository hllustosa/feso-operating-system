#ifndef HAL_MM_HPP
#define HAL_MM_HPP

#include "constants.hpp"
#include "feso/inteiros.hpp"

namespace hal {

using EnderecoFisico  = uint32_t;
using EnderecoVirtual = uint32_t;

enum class FlagsPagina : uint32_t {
    Presente  = 1 << 0,
    Escrita   = 1 << 1,
    Usuario   = 1 << 2,
};

void mm_habilitar_paginacao();
void mm_carregar_page_directory(uint32_t* pdir);
void mm_recarregar_tlb();
void mm_escrever_cr3(uint32_t valor);

inline EnderecoVirtual virt_de_fisico(EnderecoFisico fis) {
    return fis + POS_INICIAL_KERNEL;
}

inline EnderecoFisico fis_de_virt(EnderecoVirtual virt) {
    return virt - POS_INICIAL_KERNEL;
}

} // namespace hal

#endif
