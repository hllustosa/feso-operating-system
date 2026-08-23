#include "kmalloc.hpp"
#include "memoria_virtual.hpp"
#include "hal/constants.hpp"

using hal::POS_INICIAL_KERNEL_HEAP;

namespace {

Header base;
Header* freep = NULL;

Header* morecore(uint32_t nu);

/*
 * Insere o bloco na lista livre (K&R), fundindo com vizinhos adjacentes.
 * Ignora ponteiros fora da região do heap do kernel.
 */
void liberar_bloco(void* ap) {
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

/*
 * Pede ao menos KMALLOC_NALLOC unidades via sbk e as coloca na lista livre.
 */
Header* morecore(uint32_t nu) {
    char* cp;
    Header* up;

    if (nu < KMALLOC_NALLOC) {
        nu = KMALLOC_NALLOC;
    }

    cp = (char*)mem_virtual.sbk(nu * sizeof(Header));

    if (cp == NULL) {
        return NULL;
    }

    up = (Header*)cp;
    up->s.size = nu;

    liberar_bloco((void*)(up + 1));

    return freep;
}

} // namespace

/*
 * Alocador do kernel: lista circular de blocos livres (K&R), protegido por mem_virtual.
 */
void* kmalloc(uint32_t nbytes) {
    mem_virtual.down();

    Header *p, *prevp;
    uint32_t nunits;
    void* end;

    nunits = (nbytes + sizeof(Header) - 1) / sizeof(Header) + 1;

    if ((prevp = freep) == NULL) {
        base.s.ptr = freep = prevp = &base;
        base.s.size = 0;
    }

    for (p = prevp->s.ptr;; prevp = p, p = p->s.ptr) {
        if (!(p->s.size < nunits)) {
            if (p->s.size == nunits) {
                prevp->s.ptr = p->s.ptr;
            } else {
                p->s.size = p->s.size - nunits;
                p += p->s.size;
                p->s.size = nunits;
            }

            freep = prevp;
            end = (void*)(p + 1);
            break;
        }

        if (p == freep) {
            if ((p = morecore(nunits)) == NULL) {
                end = NULL;
                break;
            }
        }
    }

    mem_virtual.up();
    return end;
}

void free(void* ap) {
    liberar_bloco(ap);
}
