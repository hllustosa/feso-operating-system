#include "sistema.h"
#include "hal/tipos.hpp"

/*
 * Alocador no estilo do K&R (The C Programming Language, 8.7): a memória livre é
 * mantida numa lista circular de blocos, cada um precedido por um cabeçalho.
 * O cabeçalho é detalhe interno do alocador e por isso não sai deste arquivo.
 */
typedef int32_t Align; // alinhamento na fronteira

union header {
    // cabeçalho do bloco
    struct {
        union header* ptr; // próximo bloco na free list
        uint32_t size;     // tamanho deste bloco
    } s;
    Align x; // força alinhamento dos blocos
};

typedef union header Header;

// Mínimo de unidades de Header pedidas por vez ao crescer a arena.
constexpr uint32_t UNIDADES_MIN_POR_PEDIDO = 1024;

// Arena inicial reservada na BSS (ver morecore).
constexpr size_t TAM_ARENA_INICIAL = 64 * 1024;

// Alinhamento da arena inicial, em bytes.
constexpr size_t ALINHAMENTO_ARENA = 8;

static Header base;          // lista vazia inicial
static Header* freep = NULL; // início da free list

static Header* morecore(uint32_t nu);

/*
 * malloc: alocador de memória de propósito geral.
 */
void* malloc(size_t nbytes) {
    Header *p, *prevp;
    uint32_t nunits;

    nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;

    if ((prevp = freep) == NULL) { // free list ainda inexistente
        base.s.ptr = freep = prevp = &base;
        base.s.size = 0;
    }

    for (p = prevp->s.ptr;; prevp = p, p = p->s.ptr) {
        if (p->s.size >= nunits) {     // bloco grande o bastante
            if (p->s.size == nunits) { // tamanho exato
                prevp->s.ptr = p->s.ptr;
            } else { // aloca a porção final do bloco
                p->s.size -= nunits;
                p += p->s.size;
                p->s.size = nunits;
            }

            freep = prevp;
            return (void*)(p + 1);
        }

        if (p == freep) { // deu a volta na free list
            if ((p = morecore(nunits)) == NULL) {
                return NULL; // sem memória
            }
        }
    }
}

/*
 * Arena inicial na BSS. A BSS já vem mapeada com a imagem ELF, então ela pode
 * ser usada antes de sbk() e da paginação estarem disponíveis.
 */
static uint8_t arena_inicial[TAM_ARENA_INICIAL] __attribute__((aligned(ALINHAMENTO_ARENA)));
static size_t arena_inicial_usada = 0;

static Header* morecore(uint32_t nu) {
    char* cp;
    Header* up;

    if (nu < UNIDADES_MIN_POR_PEDIDO) {
        nu = UNIDADES_MIN_POR_PEDIDO;
    }

    uint32_t bytes = nu * sizeof(Header);

    if (arena_inicial_usada + bytes <= sizeof(arena_inicial)) {
        cp = (char*)&arena_inicial[arena_inicial_usada];
        arena_inicial_usada += bytes;
    } else {
        cp = (char*)sbk(bytes);
        if (cp == NULL || cp == (char*)-1) {
            return NULL;
        }
    }

    up = (Header*)cp;
    up->s.size = nu;
    up->s.ptr = 0;

    free((void*)(up + 1));

    return freep;
}

void free(void* ap) {
    Header *bp, *p;
    bp = (Header*)ap - 1; // aponta para o cabeçalho do bloco

    for (p = freep; !(bp > p && bp < p->s.ptr); p = p->s.ptr) {
        if (p >= p->s.ptr && (bp > p || bp < p->s.ptr)) {
            break; // bloco liberado no início ou no fim da arena
        }
    }

    if (bp + bp->s.size == p->s.ptr) { // une ao vizinho superior
        bp->s.size += p->s.ptr->s.size;
        bp->s.ptr = p->s.ptr->s.ptr;
    } else {
        bp->s.ptr = p->s.ptr;
    }

    if (p + p->s.size == bp) { // une ao vizinho inferior
        p->s.size += bp->s.size;
        p->s.ptr = bp->s.ptr;
    } else {
        p->s.ptr = bp;
    }

    freep = p;
}

void* kmalloc(size_t nbytes) {
    return malloc(nbytes);
}
