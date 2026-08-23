#ifndef _GERENCIADOR
#define _GERENCIADOR
#include "hal/boot_info.hpp"
#include "hal/constants.hpp"
#include "hal/tipos.hpp"
using hal::InformacaoBoot;
using hal::MEMORIA_TIPO_DISPONIVEL;
using hal::POS_INICIAL_KERNEL;
using hal::POS_INICIAL_KERNEL_HEAP;

#include "util.h"

/**
 *Esta classe é responsável por manter o controle dos frames de memória física.
 */
class MemoriaFisica : public Recurso {
    uint8_t*
        memoria; /*!<Indica o começo do mapa de bits utilizado para o controle da memória física.
                    Cada bit representa um bloco de 4kb de memória. De forma que a posição do bit
                    dentro da cadeia indica a posição de memória à qual ele está relacionado.  */
    uint32_t pos_x_ult_bloco; /*!<Valor de x no dentro do bitmap do último bloco retornado.*/
    uint32_t pos_y_ult_bloco; /*!<Valor de y no dentro do bitmap do último bloco retornado.*/
    uint32_t tamanho; /*!<Armazena o tamanho (em bytes) da memória física disponível. */
    uint32_t inicio; /*!<Armazena o endereço da primeira posição de memória do primeiro frame de
                            memória. Os frames são todos alinhados em 4kb. */
    uint32_t tamanho_bitmap; /*!<Armazena o tamanho (em bytes) ocupado pelo bitmap utilizado no
                                    controle dos blocos de memória física. */
    uint32_t blocos_livres;  /*!<Armazena a quantidade de blocos de memória que ainda podem ser
                                    alocados. */

  public:
    /**
     *Inicializa o controle da memória física a partir do mapa de boot portável
     *(regiões, módulos e fim do kernel em InformacaoBoot).
     */
    void inicializar(const InformacaoBoot& info);

    /**
     *Aloca uma quantidade de blocos de memória consecutivos indicado pelo variável tam. E retorna o
     *endereço de memória do começo do primeiro bloco. Os blocos alocados estão sempre alinhados em
     *4kb.
     */
    void* alocar(uint32_t);

    /**
     *Desaloca uma quantidade blocos de memória física adjacentes indicado pela variável num_blocos
     *que comecem a partir do endereço especificado por end.
     */
    void desalocar(void*, uint32_t);

    /**
     *Armazena no arquivo especificado por arq, a quantidade memória disponível, e a quantidade de
     *memória sendo utilizada.
     */
    void obter_info(char* arq);

    /**
     *Retorna o número total de blocos livres na memória.
     */
    int32_t obter_blocos_livres();
};

/**
 *Variável global do módulo de gerência de memória virtual.
 */
extern MemoriaFisica mem_fisica;

/**
 *Esta classe é responsável inicializar a paginação, e mapear endereços físicos em endereços
 *virtuais e controlar o heap do Kernel.
 */
class MemoriaVirtual : public Recurso {
    uint32_t memoria_a_alocar; /*!<Utilizado para o controle de quanta memória foi alocada do
                                      último frame de memória do heap.*/
    uint32_t* pdir;            /*!<Endereço virtual da page directory inicial do Kernel.*/
    uint8_t* ult_end_ret; /*!<Variável usada para armazenar o endereço do último bloco de
                                   memória virtual alocado no topo do heap do Kernel.*/
    uint8_t* topo_kernel_heap; /*!<Variável que armazena o próximo endereço a ser retornando
                                        para alocação no topo do Kernel.*/

  public:
    uint32_t* pt_aux; /*!<Bloco de memória virtual auxiliar utilizado durante a criação de novos
                             espaços de endereçamento..*/

    /**
     *Inicializa o controle da memória virtual. Ativa a paginação e mapeia os primeiros 4 mb de
     *memória virtual nos primeiros 4 mb de memória física, e também nos primeiros 4 mb de memória a
     *partir dos 3 GB (higher half).
     */
    void inicializar();

    /**
     *Método que recebe como parâmetro um endereço virtual e retorna seu endereço físico equivalente
     *caso este esteja mapeado.
     */
    void* obter_end_fisico(uint32_t);

    /**
     * Prealoca as page tables da parte alta do espaço virtual do kernel (acima de 3 GB) e mapeia
     * a primeira página do heap. Com as tabelas fixas e compartilhadas, o heap pode crescer sem
     * criar page tables sob demanda em cada processo.
     */
    void inicializar_heap_kernel();

    /**
     * Mapeia end_fisico em end_virtual no espaço pdir. flags = permissões da página.
     * Retorna o físico de uma page table nova se foi preciso alocar uma; senão 0.
     */
    void* mapear_page_table_espaco_end(void* end_fisico, void* end_virtual, uint32_t flags,
                                       uint32_t* pdir);

    /** Mapeia no espaço do kernel e recarrega a TLB. */
    void mapear_page_table(void* end_fisico, void* end_virtual, uint32_t flags);

    /**
     * Copia o diretório fonte para destino (via pt_aux ou buffer mapeado) e configura
     * a entrada de recursive mapping para pdir_fisico.
     */
    void clonar_diretorio(uint32_t* destino, const uint32_t* fonte, END_FISICO pdir_fisico,
                          uint32_t flags_recursivo);

    /**
     *Recarrega o table lookaside buffer recarregando o endereço da page directory.
     */
    void recarregar_tlb();

    /**
     *Altera o espaço de endereçamento atual configurando o registrador da CPU com o endereço da
     *page directory especificado pelo parâmetro pdir.
     */
    void carregar_page_directory(uint32_t* pdir);

    /**
     *Aloca uma quantidade de bytes igual ao parâmetro tam no topo do Kernel e retorna o endereço.
     */
    void* sbk(uint32_t tam);

    /**
     *Obtem o endereço da page directory do espaço de endereçamento atual.
     */
    uint32_t* obter_pdir();
};

/**
 *Variável global do módulo de gerência de memória virtual.
 */
extern MemoriaVirtual mem_virtual;

/**
 *Função kmalloc aloca tam bytes a partir do heap do kernel. Utilizada para alocação dinâmica de
 *memória dentro do núcleo.
 */
void* kmalloc(uint32_t tam);

/**
 *Libera um bloco de memória do heap do kernel alocado com a função kmalloc.
 */
void free(void* ap);

#endif
