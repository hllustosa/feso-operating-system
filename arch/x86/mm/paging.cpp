#include "hal/mm.hpp"
#include "feso/inteiros.hpp"

namespace hal {

void mm_habilitar_paginacao() {
    uint32_t cr0;
    __asm__ __volatile__("mov %%cr0, %0" : "=r"(cr0));
    cr0 |= 0x80000000u;
    __asm__ __volatile__("mov %0, %%cr0" : : "r"(cr0));
}

void mm_carregar_page_directory(uint32_t* pdir) {
    __asm__ __volatile__("mov %0, %%cr3" : : "r"(pdir) : "memory");
}

void mm_recarregar_tlb() {
    uint32_t cr3;
    __asm__ __volatile__("mov %%cr3, %0" : "=r"(cr3));
    __asm__ __volatile__("mov %0, %%cr3" : : "r"(cr3) : "memory");
}

void mm_escrever_cr3(uint32_t valor) {
    __asm__ __volatile__("mov %0, %%cr3" : : "r"(valor) : "memory");
}

END_FISICO mm_ler_page_directory() {
    uint32_t cr3;
    __asm__ __volatile__("mov %%cr3, %0" : "=r"(cr3));
    return cr3;
}

END_VIRTUAL mm_ler_endereco_falha() {
    uint32_t cr2;
    __asm__ __volatile__("mov %%cr2, %0" : "=r"(cr2));
    return cr2;
}

} // namespace hal
