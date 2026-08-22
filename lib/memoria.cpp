#include "sistema.h"
#include "hal/tipos.hpp"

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

static Header base;          // lista vazia inicial
static Header* freep = NULL; // início da free list

void free(void* ap);
void* malloc(size_t nbytes);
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

#define NALLOC 1024
/*
 * A BSS já está mapeada com a imagem ELF — usar antes de sbrk/paginação.
 */
static uint8_t bootstrap_heap[64 * 1024] __attribute__((aligned(8)));
static size_t bootstrap_used = 0;

static Header* morecore(uint32_t nu) {
    char* cp;
    Header* up;

    if (nu < NALLOC) {
        nu = NALLOC;
    }

    uint32_t bytes = nu * sizeof(Header);

    if (bootstrap_used + bytes <= sizeof(bootstrap_heap)) {
        cp = (char*)&bootstrap_heap[bootstrap_used];
        bootstrap_used += bytes;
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
