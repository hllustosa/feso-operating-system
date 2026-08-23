#include "hal/mm.hpp"
#include "feso/inteiros.hpp"

namespace hal {

namespace {

constexpr uint32_t FLAGS_RW = MM_FLAGS_RW;
constexpr uint32_t FLAGS_PRESENTE_RW = MM_FLAGS_KERNEL;

uint32_t page_directory[MM_ENTRADAS_TABELA] __attribute__((aligned(MM_TAM_PAGINA)));
uint32_t primeira_page_table[MM_ENTRADAS_TABELA] __attribute__((aligned(MM_TAM_PAGINA)));
uint32_t page_table_aux[MM_ENTRADAS_TABELA] __attribute__((aligned(MM_TAM_PAGINA)));

uint32_t mm_indice_pd(END_VIRTUAL end_virtual) {
    return static_cast<uint32_t>(end_virtual >> 22);
}

uint32_t mm_indice_pt(END_VIRTUAL end_virtual) {
    return static_cast<uint32_t>(end_virtual >> 12) & 0x3FFu;
}

END_VIRTUAL mm_end_page_table(uint32_t pdindex) {
    return (static_cast<END_VIRTUAL>(MM_INDICE_RECURSIVE) << 22) |
           (static_cast<END_VIRTUAL>(pdindex) << 12);
}

bool mm_entrada_presente(uint32_t entrada) {
    return (entrada & static_cast<uint32_t>(FlagsPagina::Presente)) != 0;
}

END_FISICO mm_frame_de_entrada(uint32_t entrada) {
    return entrada & ~(MM_TAM_PAGINA - 1);
}

uint32_t mm_offset_na_pagina(END_VIRTUAL end_virtual) {
    return static_cast<uint32_t>(end_virtual) & (MM_TAM_PAGINA - 1);
}

void mm_preencher_tabela_vazia(uint32_t* tabela) {
    for (uint32_t i = 0; i < MM_ENTRADAS_TABELA; i++) {
        tabela[i] = FLAGS_RW;
    }
}

} // namespace

EspacoPaginacaoInicial mm_inicializar_paginacao_kernel() {
    END_FISICO end = 0;
    END_FISICO pdir_fisico = fis_de_virt(reinterpret_cast<END_VIRTUAL>(page_directory));
    END_FISICO pt_fisico = fis_de_virt(reinterpret_cast<END_VIRTUAL>(primeira_page_table));

    for (uint32_t i = 0; i < MM_ENTRADAS_TABELA; i++) {
        page_directory[i] = FLAGS_RW;
        primeira_page_table[i] = end | FLAGS_PRESENTE_RW;
        end += MM_TAM_PAGINA;
    }

    page_directory[0] = pt_fisico | FLAGS_PRESENTE_RW;
    page_directory[MM_INDICE_HIGHER_HALF] = pt_fisico | FLAGS_PRESENTE_RW;
    page_directory[MM_INDICE_RECURSIVE] = pdir_fisico | FLAGS_PRESENTE_RW;

    mm_escrever_cr3(static_cast<uint32_t>(pdir_fisico));
    mm_habilitar_paginacao();

    EspacoPaginacaoInicial esp;
    esp.pdir_virtual = page_directory;
    esp.pt_aux_virtual = page_table_aux;
    esp.pdir_fisico = pdir_fisico;
    return esp;
}

void* mm_mapear_pagina(uint32_t* pdir, void* end_fisico, void* end_virtual, uint32_t flags,
                       MmAlocarFrame alocar) {
    void* ret = 0;
    uint32_t pdindex = mm_indice_pd(reinterpret_cast<END_VIRTUAL>(end_virtual));
    uint32_t ptindex = mm_indice_pt(reinterpret_cast<END_VIRTUAL>(end_virtual));

    if (!mm_entrada_presente(pdir[pdindex])) {
        void* nova_page_table = alocar();
        ret = nova_page_table;
        pdir[pdindex] = reinterpret_cast<uint32_t>(nova_page_table) | flags;

        uint32_t* pt = reinterpret_cast<uint32_t*>(mm_end_page_table(pdindex));
        mm_preencher_tabela_vazia(pt);
    }

    uint32_t* pt = reinterpret_cast<uint32_t*>(mm_end_page_table(pdindex));
    pt[ptindex] = reinterpret_cast<uint32_t>(end_fisico) | flags;
    return ret;
}

void mm_prealocar_tabelas_kernel(uint32_t* pdir, MmAlocarFrame alocar) {
    for (uint32_t cont = MM_INDICE_HIGHER_HALF + 1; cont < MM_INDICE_RECURSIVE; cont++) {
        void* nova_page_table = alocar();
        pdir[cont] = reinterpret_cast<uint32_t>(nova_page_table) | MM_FLAGS_KERNEL;

        uint32_t* pt = reinterpret_cast<uint32_t*>(mm_end_page_table(cont));
        mm_preencher_tabela_vazia(pt);
    }
}

void mm_clonar_diretorio(uint32_t* destino, const uint32_t* fonte, END_FISICO pdir_fisico,
                         uint32_t flags_recursivo) {
    destino[0] = MM_FLAGS_RW;
    for (uint32_t i = 1; i < MM_ENTRADAS_TABELA; i++) {
        destino[i] = fonte[i];
    }
    destino[MM_INDICE_RECURSIVE] = static_cast<uint32_t>(pdir_fisico) | flags_recursivo;
}

END_FISICO mm_obter_fisico(uint32_t* pdir, END_VIRTUAL end_virtual) {
    uint32_t pdindex = mm_indice_pd(end_virtual);
    if (!mm_entrada_presente(pdir[pdindex])) {
        return static_cast<END_FISICO>(-1);
    }

    uint32_t* pt = reinterpret_cast<uint32_t*>(mm_end_page_table(pdindex));
    uint32_t ptindex = mm_indice_pt(end_virtual);
    return mm_frame_de_entrada(pt[ptindex]) + mm_offset_na_pagina(end_virtual);
}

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
