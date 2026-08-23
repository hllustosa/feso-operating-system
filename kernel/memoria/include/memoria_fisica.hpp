#ifndef MEMORIA_FISICA_HPP
#define MEMORIA_FISICA_HPP

#include "hal/boot_info.hpp"
#include "hal/tipos.hpp"
#include "util.h"

using hal::InformacaoBoot;

/**
 * Alocador de frames físicos (bitmap: 1 bit por página).
 * A região rastreada começa após o kernel/módulos, na janela já mapeada pelo bootstrap.
 */
class MemoriaFisica : public Recurso {
    uint8_t* memoria;          /*!< Bitmap de frames (bit 0 = livre). */
    uint32_t pos_x_ult_bloco;  /*!< Índice de byte do último bloco (legado). */
    uint32_t pos_y_ult_bloco;  /*!< Índice de bit no byte (legado). */
    uint32_t tamanho;          /*!< Bytes de RAM física cobertos pelo bitmap. */
    uint32_t inicio;           /*!< Endereço virtual do primeiro frame gerenciado. */
    uint32_t tamanho_bitmap;   /*!< Tamanho do bitmap em bytes. */
    uint32_t blocos_livres;    /*!< Quantidade de páginas ainda livres. */

  public:
    /**
     * Configura o bitmap a partir de InformacaoBoot (regiões, módulos, fim do kernel).
     */
    void inicializar(const InformacaoBoot& info);

    /**
     * Aloca tam páginas consecutivas; retorno = endereço físico do primeiro frame, ou 0.
     */
    void* alocar(uint32_t tam);

    /**
     * Libera num_blocos páginas a partir de end (endereço físico alinhado a página).
     */
    void desalocar(void* end, uint32_t num_blocos);

    /**
     * Escreve em arq o tamanho total e os bytes ainda livres.
     */
    void obter_info(char* arq);

    /**
     * Quantidade de páginas livres no bitmap.
     */
    int32_t obter_blocos_livres();
};

extern MemoriaFisica mem_fisica;

#endif
