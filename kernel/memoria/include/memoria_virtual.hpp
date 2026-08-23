#ifndef MEMORIA_VIRTUAL_HPP
#define MEMORIA_VIRTUAL_HPP

#include "hal/constants.hpp"
#include "hal/tipos.hpp"
#include "util.h"

using hal::POS_INICIAL_KERNEL;
using hal::POS_INICIAL_KERNEL_HEAP;

/**
 * Política de mapeamento e heap do kernel.
 * Detalhes de tabelas de página ficam no HAL (`hal/mm.hpp`).
 */
class MemoriaVirtual : public Recurso {
    uint32_t memoria_a_alocar; /*!< Bytes já “consumidos” no frame atual do heap. */
    uint32_t* espaco;          /*!< Raiz do espaço de endereçamento do kernel (virtual). */
    uint8_t* ult_end_ret;      /*!< Próximo VA a mapear no topo do heap do kernel. */
    uint8_t* topo_kernel_heap; /*!< Próximo VA a devolver em sbk. */

  public:
    /**
     * Janela virtual temporária para montar/clonar espaços de outros processos.
     * O protocolo de uso (mapear a raiz aqui, editar, ativar) ainda é do cliente.
     */
    uint32_t* janela_aux;

    /**
     * Ativa a paginação do kernel via HAL e guarda a raiz do espaço + janela auxiliar.
     */
    void inicializar();

    /**
     * Prealoca tabelas da região do kernel, mapeia a primeira página do heap
     * em POS_INICIAL_KERNEL_HEAP e inicializa os ponteiros do heap.
     */
    void inicializar_heap_kernel();

    /**
     * Traduz endereço virtual → físico no espaço do kernel; inválido se não mapeado.
     */
    void* obter_end_fisico(uint32_t endereco_virtual);

    /**
     * Mapeia fisico→virtual no espaço indicado. Retorno: físico de tabela nova, ou 0.
     */
    void* mapear_pagina_em(void* end_fisico, void* end_virtual, uint32_t flags,
                           uint32_t* espaco_alvo);

    /**
     * Mapeia no espaço do kernel e recarrega a TLB.
     */
    void mapear_pagina(void* end_fisico, void* end_virtual, uint32_t flags);

    /**
     * Copia a raiz do espaço fonte para destino e ajusta o mapeamento recursivo (HAL).
     */
    void clonar_espaco(uint32_t* destino, const uint32_t* fonte, END_FISICO espaco_fisico,
                       uint32_t flags_recursivo);

    /**
     * Invalida a TLB após mudança de mapeamentos.
     */
    void recarregar_tlb();

    /**
     * Torna ativo o espaço cuja raiz virtual é novo_espaco.
     */
    void ativar_espaco(uint32_t* novo_espaco);

    /**
     * Cresce o heap do kernel em tam bytes; retorno = VA anterior ao crescimento,
     * ou 0 se não houver frames físicos.
     */
    void* sbk(uint32_t tam);

    /**
     * Raiz do espaço de endereçamento padrão do kernel.
     */
    uint32_t* obter_espaco();
};

extern MemoriaVirtual mem_virtual;

#endif
