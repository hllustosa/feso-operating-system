#ifndef HAL_MM_HPP
#define HAL_MM_HPP

#include "constants.hpp"
#include "tipos.hpp"

namespace hal {

enum class FlagsPagina : uint32_t {
    Presente = 1 << 0,
    Escrita = 1 << 1,
    Usuario = 1 << 2,
};

void mm_habilitar_paginacao();
void mm_carregar_page_directory(uint32_t* pdir);
void mm_recarregar_tlb();
void mm_escrever_cr3(uint32_t valor);

inline END_VIRTUAL virt_de_fisico(END_FISICO fis) {
    return fis + POS_INICIAL_KERNEL;
}

inline END_FISICO fis_de_virt(END_VIRTUAL virt) {
    return virt - POS_INICIAL_KERNEL;
}

} // namespace hal

#endif
