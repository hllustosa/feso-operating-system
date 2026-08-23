#include "memoria.h"
#include "virtual_fs.h"
#include "util.h"
#include "hal/mm.hpp"
#include "hal/boot_info.hpp"

using hal::EspacoPaginacaoInicial;
using hal::MEMORIA_LIMITE_CONVENCIONAL;
using hal::MEMORIA_TIPO_DISPONIVEL;
using hal::MM_FLAGS_KERNEL;
using hal::MM_TAM_PAGINA;
using hal::fis_de_virt;
using hal::mm_clonar_diretorio;
using hal::mm_inicializar_paginacao_kernel;
using hal::mm_mapear_pagina;
using hal::mm_obter_fisico;
using hal::mm_prealocar_tabelas_kernel;
using hal::virt_de_fisico;




#define NALLOC 1024

constexpr uint32_t TAM_BLOC32 = 8 * MM_TAM_PAGINA;

// Instância das classes de memória física e virtual
MemoriaFisica mem_fisica;
MemoriaVirtual mem_virtual;

//========================================================================================================================
// Memória física
/*
   mapa da memória física
    ___________________
   |					|
   |					| Memória livre para o usuário
   |___________________|
   |___________________| bitmap com estados da memoria
   |___________________| byte final do kernel
   |                   |
   |______kernel_______|
*/

// Tamanho de uma página de memória
const uint32_t TAM_BLOC = MM_TAM_PAGINA;

/*
 * Inicializa o alocador físico com o mapa de boot portável (sem Multiboot).
 * Usa info.fim_kernel como limite inferior da memória livre.
 */
void MemoriaFisica::inicializar(const InformacaoBoot& info) {
    uint32_t end_final_modulos = 0;
    uint32_t comprimento_regiao = 0;
    uint32_t end_fim_kernel = static_cast<uint32_t>(info.fim_kernel);
    pos_x_ult_bloco = 0;
    pos_y_ult_bloco = 0;
    mutex = 0;
    id_dono = -1;
    rec_num = 4;

    /*
     * Apenas os 4 primeiros MB de memória estão mapeados quando este código
     * é executado. Se o mapa de boot estiver após esses 4 MB, falha.
     */
    for (size_t i = 0; i < info.qtd_regioes; i++) {
        // primeira região disponível após 1 MB
        if ((info.regioes[i].tipo == MEMORIA_TIPO_DISPONIVEL) &&
            (info.regioes[i].endereco_base >= MEMORIA_LIMITE_CONVENCIONAL)) {
            comprimento_regiao = static_cast<uint32_t>(info.regioes[i].tamanho);
            break;
        }
    }

    if (info.qtd_modulos > 0) {
        end_final_modulos = info.modulos[info.qtd_modulos - 1].fim;
    }

    /*
     * Calcula o primeiro endereço disponível alinhado a page boundary
     * (12 bits finais iguais a 0). Pré-requisito da paginação (alinhamento de página).
     */
    inicio = (end_fim_kernel > end_final_modulos ? end_fim_kernel : end_final_modulos) +
             POS_INICIAL_KERNEL;
    inicio = (inicio + TAM_BLOC);
    inicio = inicio + TAM_BLOC - (inicio % TAM_BLOC);

    tamanho = (comprimento_regiao - end_fim_kernel);

    // posicionando a memoria após o kernel
    memoria = (uint8_t*)(inicio) + TAM_BLOC;

    // será necessário utilizar 1 bit para indicar o estado de 4 kb de memória
    int32_t num_bits_necessario = blocos_livres = tamanho / TAM_BLOC;

    // o tamanho bitmap esta em bytes (numero de bits necessário dividido por 8)
    tamanho_bitmap = num_bits_necessario / 8;

    // zerando todos os endereços
    memset(memoria, 0, tamanho_bitmap);

    // o bitmap ocupara em unidades de 4 kb;
    if (tamanho_bitmap / TAM_BLOC <= 0) {
        alocar(1);
    } else {
        alocar(tamanho_bitmap / TAM_BLOC);
    }
}

// Alocar memória em blocos de 4kb
void* MemoriaFisica::alocar(uint32_t tam) {
    // declarando endereço que será retornado
    void* endereco = (void*)0;

    // acumular a quantidade de endereços livres consecutivos
    int32_t qtd_livres_seguidos = 0;
    int32_t pos_x = 0;
    int32_t pos_y = 0;
    uint32_t valor;

    // verificando se existe memória suficiente
    if (blocos_livres >= tam) {
        blocos_livres -= tam;

        // procurar por bloco com tamanho requisitado
        for (int32_t i = 0; i < tamanho_bitmap; i++) {
            // obtendo o valor do byte na posição i
            valor = (uint32_t)memoria[i];

            // varrendo cada bit do byte
            for (int32_t j = 0; j < 8; j++) {
                // caso o estado do bit seja 0, o frame está livre
                if (obter_estado_bit(valor, j) == 0) {
                    if (qtd_livres_seguidos == 0) {
                        pos_x = i;
                        pos_y = j;
                    }

                    qtd_livres_seguidos++;
                } else {
                    qtd_livres_seguidos = 0;
                }

                // para quando encontra frames livres suficientes
                if (qtd_livres_seguidos >= tam) {
                    break;
                }
            }

            // para quando encontra frames livres suficientes
            if (qtd_livres_seguidos >= tam) {
                break;
            }
        }

        if (qtd_livres_seguidos >= tam) {
            // alocando blocos
            uint32_t num_blocos_alocados = 0;
            uint32_t pos = pos_x * 8 + pos_y;

            while (num_blocos_alocados < tam) {
                // marcando blocos como alocados
                setar_byte(&memoria[pos / 8], pos % 8, 1);
                pos++;
                num_blocos_alocados++;
            }

            // calculando o endereço do bloco
            endereco = (void*)fis_de_virt(inicio + pos_x * TAM_BLOC32 + pos_y * TAM_BLOC);
        }
    }

    return endereco;
}

// Desaloca memória em bloco de 4kbs
void MemoriaFisica::desalocar(void* end, uint32_t num_blocos) {
    // verificando se o endereço é diferente de 0 e é méltiplo de 4kb
    if ((end != 0) && (((uint32_t)end % MM_TAM_PAGINA) == 0)) {
        // Calculando posição x e y no bitmap em função do endereço
        uint32_t aux = virt_de_fisico((END_FISICO)end) - inicio;
        uint32_t pos_y = (aux % TAM_BLOC32) / TAM_BLOC;
        uint32_t pos_x = (aux - pos_y * TAM_BLOC) / TAM_BLOC32;
        uint32_t pos = pos_x * 8 + pos_y;

        // varrendo a partir de pos e marcando endereços como livres
        for (uint32_t i = 0; i < num_blocos; i++) {
            // colocando 0 na posição respectiva do bitmap
            setar_byte(&memoria[pos / 8], pos % 8, 0);
            pos++;
            blocos_livres++;
        }
    }
}

// Obtendo informações sobre a memória (Tamanho total, e espaço livre)
void MemoriaFisica::obter_info(char* arq) {
    DESCRITOR descritor;
    char linha[150];

    virtual_fs.abrir(arq, 'a', &descritor);

    strcat(linha, itoa(tamanho, 10));
    strcat(linha, " ");
    strcat(linha, itoa(blocos_livres * TAM_BLOC, 10));
    strcat(linha, "\n");

    virtual_fs.escrever(descritor, linha, strlen(linha));

    virtual_fs.fechar(descritor);
}

int32_t MemoriaFisica::obter_blocos_livres() {
    return blocos_livres;
}

//========================================================================================================================
/* Memória virtual — política de heap; detalhes de PTE/PD ficam no HAL. */

namespace {

void* alocar_frame_para_mm() {
    return mem_fisica.alocar(1);
}

} // namespace

void MemoriaVirtual::inicializar() {
    memoria_a_alocar = 0;

    EspacoPaginacaoInicial esp = mm_inicializar_paginacao_kernel();
    pdir = esp.pdir_virtual;
    pt_aux = esp.pt_aux_virtual;
}

void MemoriaVirtual::inicializar_heap_kernel() {
    mem_virtual.ult_end_ret = mem_fisica.alocar(1);
    mm_prealocar_tabelas_kernel(pdir, alocar_frame_para_mm);
    mapear_page_table(mem_virtual.ult_end_ret, POS_INICIAL_KERNEL_HEAP, MM_FLAGS_KERNEL);
    mem_virtual.ult_end_ret = mem_virtual.topo_kernel_heap = POS_INICIAL_KERNEL_HEAP;
}

void* MemoriaVirtual::mapear_page_table_espaco_end(void* end_fisico, void* end_virtual,
                                                   uint32_t flags, uint32_t* pdir_alvo) {
    return mm_mapear_pagina(pdir_alvo, end_fisico, end_virtual, flags, alocar_frame_para_mm);
}

void MemoriaVirtual::mapear_page_table(void* end_fisico, void* end_virtual, uint32_t flags) {
    mapear_page_table_espaco_end(end_fisico, end_virtual, flags, pdir);
    recarregar_tlb();
}

void MemoriaVirtual::recarregar_tlb() {
    hal::mm_recarregar_tlb();
}

void MemoriaVirtual::carregar_page_directory(uint32_t* novo_pdir) {
    uint32_t* pdir_atual = (uint32_t*)hal::mm_ler_page_directory();
    if (novo_pdir != pdir_atual) {
        hal::mm_carregar_page_directory(novo_pdir);
        recarregar_tlb();
    }
}

void* MemoriaVirtual::obter_end_fisico(uint32_t endereco_virtual) {
    return (void*)mm_obter_fisico(pdir, endereco_virtual);
}

void MemoriaVirtual::clonar_diretorio(uint32_t* destino, const uint32_t* fonte, END_FISICO pdir_fisico,
                                      uint32_t flags_recursivo) {
    mm_clonar_diretorio(destino, fonte, pdir_fisico, flags_recursivo);
}

// Retorna o endereço do page directory padrão do kernel
uint32_t* MemoriaVirtual::obter_pdir() {
    return pdir;
}

// Aloca mais memória dinamicamente para o Kernel
void* MemoriaVirtual::sbk(uint32_t tam) {
    void* ret;
    void* ret_vadr = topo_kernel_heap;

    // Endereço a ser retornando para o usuário é o topo do HEAP atual
    ret = (void*)(((uint32_t)mem_virtual.topo_kernel_heap) + tam);
    topo_kernel_heap = ret;

    /*
      O atributo memoria_a_alocar é o marco de quanta
      memoria foi alocada de fato no frame de memória física atual.
      Quando o valor de memoria_a_alocar ultrapassa o tamanho do bloco (página)
      mais memória física é alocada.
    */
    mem_virtual.memoria_a_alocar += tam;

    if (mem_virtual.memoria_a_alocar >= TAM_BLOC) {
        // calculando quantidade de blocos que deve ser alocado
        uint32_t num_blocos_alocar = mem_virtual.memoria_a_alocar / TAM_BLOC + 1;

        // mapeando as páginas na memória virtual é medida que forem necessárias
        for (uint32_t i = 0; i < num_blocos_alocar; i++) {
            // alocando frame de memória física
            ret = mem_fisica.alocar(1);

            // caso endereço retornando -1 (sem memória)
            if (ret == -1) {
                return ret;
            }

            // mapeando endereço retornando no topo do HEAP
            mem_virtual.mapear_page_table(ret, mem_virtual.ult_end_ret, MM_FLAGS_KERNEL);

            // incrementando valor do último endereço retornando
            mem_virtual.ult_end_ret += TAM_BLOC;

        } // fim do for

        // atualizando valor de memoria_a_alocar
        mem_virtual.memoria_a_alocar = mem_virtual.memoria_a_alocar % TAM_BLOC;

    } // fim do if

    return ret_vadr;
}

//========================================================================================================================
/*
 * Implementação das funções malloc e free do livro
 * The C Programming Language (K&R), adaptadas ao kernel.
 */

typedef int32_t Align;

// cabeçalho do bloco
union header {
    struct {
        // Próximo bloco na lista de blocos livres
        union header* ptr;

        // Tamanho do próximo bloco
        uint32_t size;
    } s;

    Align x; // Para fazer com que os blocos fiquem alinhados
} __attribute__((packed));

typedef union header Header;

// Criação da lista vazia
static Header base;

// Início da lista de blocos livres
static Header* freep = NULL;

// Protótipos
static Header* morecore(uint32_t nu);
void free(void* ap);
void* malloc(uint32_t nbytes);

// Kmalloc: Aloca memória dinamicamente (Para uso dentro do Kernel)
void* kmalloc(uint32_t nbytes) {
    mem_virtual.down();

    Header *p, *prevp;
    uint32_t nunits;
    void* end;

    nunits = (nbytes + sizeof(Header) - 1) / sizeof(header) + 1;

    // Verificando se a lista de blocos livres foi inicializada
    if ((prevp = freep) == NULL) {
        base.s.ptr = freep = prevp = &base;
        base.s.size = 0;
    }

    // Varrendo lista de blocos livres
    for (p = prevp->s.ptr;; prevp = p, p = p->s.ptr) {
        // Verificando se o bloco livre é grande o sufciente
        if (!(p->s.size < nunits)) {
            // Verificando se o bloco tenho necessário
            if (p->s.size == nunits) {
                prevp->s.ptr = p->s.ptr;
            } else // Caso seja maior, aloca porção final do bloco
            {
                p->s.size = p->s.size - nunits;
                p += p->s.size;
                p->s.size = nunits;

            } // fim do else

            freep = prevp;
            end = (void*)(p + 1);
            break;
        }

        // Verificando se o final da lista foi atingido
        if (p == freep) {
            // solicita mais memória (incrementa o heap do kernel)
            if ((p = morecore(nunits)) == NULL) {
                end = NULL;
                break;
            }
        }

    } // fim do for

    mem_virtual.up();
    return end;
}

// Função para liberar ou criar um novo né na lista de blocos livres
void _free(void* ap) {
    if ((int32_t)ap >= POS_INICIAL_KERNEL_HEAP) {
        Header *bp, *p;
        bp = (Header*)ap - 1;

        for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr) {
            if (p >= p->s.ptr && (bp > p || bp < p->s.ptr)) {
                break;
            }
        }

        if (bp + bp->s.size == p->s.ptr) {
            bp->s.size += p->s.ptr->s.size;
            bp->s.ptr = p->s.ptr->s.ptr;
        } else {
            bp->s.ptr = p->s.ptr;
        }

        if (p + p->s.size == bp) {
            p->s.size += bp->s.size;
            p->s.ptr = bp->s.ptr;
        } else {
            p->s.ptr = bp;
        }

        freep = p;
    }
}

void free(void* ap) {
    _free(ap);
}

// Função que solicita mais memória do HEAP do Kernel
static Header* morecore(uint32_t nu) {
    char* cp;
    Header* up;

    if (nu < NALLOC) {
        nu = NALLOC;
    }

    // chamando função SBK para solicitar mais memória
    cp = (char*)mem_virtual.sbk(nu * sizeof(Header));

    // caso retorno seja -1, não há memória disponível
    if (cp == (char*)-1) {
        return NULL;
    }

    up = (Header*)cp;
    up->s.size = nu;

    _free((void*)(up + 1));

    return freep;
}
