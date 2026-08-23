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

inline constexpr uint32_t operator|(FlagsPagina a, FlagsPagina b) {
    return static_cast<uint32_t>(a) | static_cast<uint32_t>(b);
}

inline constexpr uint32_t operator|(uint32_t a, FlagsPagina b) {
    return a | static_cast<uint32_t>(b);
}

/* Layout de paginação da arquitetura atual (x86 32-bit). */
constexpr uint32_t MM_TAM_PAGINA = FESO_TAM_PAGINA;
constexpr uint32_t MM_ENTRADAS_TABELA = 1024;
constexpr uint32_t MM_INDICE_HIGHER_HALF =
    POS_INICIAL_KERNEL / (MM_ENTRADAS_TABELA * MM_TAM_PAGINA);
constexpr uint32_t MM_INDICE_RECURSIVE = MM_ENTRADAS_TABELA - 1;

constexpr uint32_t MM_FLAGS_RW = static_cast<uint32_t>(FlagsPagina::Escrita);
constexpr uint32_t MM_FLAGS_KERNEL =
    static_cast<uint32_t>(FlagsPagina::Presente) | static_cast<uint32_t>(FlagsPagina::Escrita);
constexpr uint32_t MM_FLAGS_USUARIO = static_cast<uint32_t>(FlagsPagina::Presente) |
                                      static_cast<uint32_t>(FlagsPagina::Escrita) |
                                      static_cast<uint32_t>(FlagsPagina::Usuario);

/* Aloca um frame físico (retorno = endereço físico). Usado quando o HAL precisa de nova PT. */
using MmAlocarFrame = void* (*)();

/* Resultado do bootstrap de paginação do kernel (higher-half + identidade). */
struct EspacoPaginacaoInicial {
    uint32_t* pdir_virtual;
    uint32_t* pt_aux_virtual;
    END_FISICO pdir_fisico;
};

EspacoPaginacaoInicial mm_inicializar_paginacao_kernel();

/*
 * Mapeia fisico→virtual em pdir. Se faltar page table, chama alocar e a instala.
 * Retorno: endereço físico da PT nova, ou 0.
 */
void* mm_mapear_pagina(uint32_t* pdir, void* end_fisico, void* end_virtual, uint32_t flags,
                       MmAlocarFrame alocar);

/* Prealoca page tables do higher-half do kernel (exceto identidade e recursive). */
void mm_prealocar_tabelas_kernel(uint32_t* pdir, MmAlocarFrame alocar);

/*
 * Copia o diretório fonte para destino e aponta a entrada recursive para pdir_fisico.
 */
void mm_clonar_diretorio(uint32_t* destino, const uint32_t* fonte, END_FISICO pdir_fisico,
                         uint32_t flags_recursivo);

/* Traduz virtual→físico no espaço pdir; (END_FISICO)-1 se não mapeado. */
END_FISICO mm_obter_fisico(uint32_t* pdir, END_VIRTUAL end_virtual);

void mm_habilitar_paginacao();
void mm_carregar_page_directory(uint32_t* pdir);
void mm_recarregar_tlb();
void mm_escrever_cr3(uint32_t valor);

END_FISICO mm_ler_page_directory();
END_VIRTUAL mm_ler_endereco_falha();

inline END_VIRTUAL virt_de_fisico(END_FISICO fis) {
    return fis + POS_INICIAL_KERNEL;
}

inline END_FISICO fis_de_virt(END_VIRTUAL virt) {
    return virt - POS_INICIAL_KERNEL;
}

} // namespace hal

#endif
