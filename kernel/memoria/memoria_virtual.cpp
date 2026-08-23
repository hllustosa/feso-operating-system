#include "memoria_virtual.hpp"
#include "memoria_fisica.hpp"
#include "hal/mm.hpp"

using hal::EspacoPaginacaoInicial;
using hal::mm_clonar_diretorio;
using hal::MM_FLAGS_KERNEL;
using hal::mm_inicializar_paginacao_kernel;
using hal::mm_mapear_pagina;
using hal::mm_obter_fisico;
using hal::mm_prealocar_tabelas_kernel;
using hal::MM_TAM_PAGINA;

MemoriaVirtual mem_virtual;

namespace {

void* alocar_frame_para_mm() {
    return mem_fisica.alocar(1);
}

} // namespace

void MemoriaVirtual::inicializar() {
    memoria_a_alocar = 0;

    EspacoPaginacaoInicial esp = mm_inicializar_paginacao_kernel();
    espaco = esp.pdir_virtual;
    janela_aux = esp.pt_aux_virtual;
}

void MemoriaVirtual::inicializar_heap_kernel() {
    ult_end_ret = (uint8_t*)mem_fisica.alocar(1);
    mm_prealocar_tabelas_kernel(espaco, alocar_frame_para_mm);
    mapear_pagina(ult_end_ret, (void*)POS_INICIAL_KERNEL_HEAP, MM_FLAGS_KERNEL);
    ult_end_ret = topo_kernel_heap = (uint8_t*)POS_INICIAL_KERNEL_HEAP;
}

void* MemoriaVirtual::mapear_pagina_em(void* end_fisico, void* end_virtual, uint32_t flags,
                                       uint32_t* espaco_alvo) {
    void* ret = mm_mapear_pagina(espaco_alvo, end_fisico, end_virtual, flags, alocar_frame_para_mm);
    recarregar_tlb();
    return ret;
}

void MemoriaVirtual::mapear_pagina(void* end_fisico, void* end_virtual, uint32_t flags) {
    mapear_pagina_em(end_fisico, end_virtual, flags, espaco);
}

void MemoriaVirtual::recarregar_tlb() {
    hal::mm_recarregar_tlb();
}

void MemoriaVirtual::ativar_espaco(uint32_t* novo_espaco) {
    uint32_t* espaco_atual = (uint32_t*)hal::mm_ler_page_directory();
    if (novo_espaco == espaco_atual) {
        return;
    }

    hal::mm_carregar_page_directory(novo_espaco);
    recarregar_tlb();
}

void* MemoriaVirtual::obter_end_fisico(uint32_t endereco_virtual) {
    return (void*)mm_obter_fisico(espaco, endereco_virtual);
}

void MemoriaVirtual::clonar_espaco(uint32_t* destino, const uint32_t* fonte,
                                   END_FISICO espaco_fisico, uint32_t flags_recursivo) {
    mm_clonar_diretorio(destino, fonte, espaco_fisico, flags_recursivo);
}

uint32_t* MemoriaVirtual::obter_espaco() {
    return espaco;
}

/*
 * Avança o topo virtual do heap. Quando memoria_a_alocar cruza o tamanho de página,
 * aloca e mapeia frames físicos extras em ult_end_ret.
 * Sem frames: retorna 0 (mesmo contrato que MemoriaFisica::alocar).
 */
void* MemoriaVirtual::sbk(uint32_t tam) {
    void* const anterior = topo_kernel_heap;

    topo_kernel_heap = (uint8_t*)((uint32_t)topo_kernel_heap + tam);
    memoria_a_alocar += tam;

    if (memoria_a_alocar < MM_TAM_PAGINA) {
        return anterior;
    }

    uint32_t num_blocos = memoria_a_alocar / MM_TAM_PAGINA + 1;

    for (uint32_t i = 0; i < num_blocos; i++) {
        void* frame = mem_fisica.alocar(1);
        if (frame == 0) {
            return 0;
        }

        mapear_pagina(frame, ult_end_ret, MM_FLAGS_KERNEL);
        ult_end_ret += MM_TAM_PAGINA;
    }

    memoria_a_alocar %= MM_TAM_PAGINA;
    return anterior;
}
