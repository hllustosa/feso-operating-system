#ifndef KMALLOC_HPP
#define KMALLOC_HPP

#include "hal/tipos.hpp"

/**
 * Unidade mínima pedida a sbk quando a freelist não tem bloco grande o bastante
 * (K&R The C Programming Language, morecore).
 */
constexpr uint32_t KMALLOC_NALLOC = 1024;

/** Força alinhamento do cabeçalho ao alinhamento natural da máquina. */
using AlignKmalloc = int32_t;

/**
 * Cabeçalho de bloco na lista livre do kmalloc (K&R).
 * O ponteiro devolvido ao usuário aponta logo após este header.
 */
union Header {
    struct {
        Header* ptr;   /*!< Próximo bloco livre. */
        uint32_t size; /*!< Tamanho deste bloco em unidades Header. */
    } s;
    AlignKmalloc x;
} __attribute__((packed));

/**
 * Aloca nbytes no heap do kernel (lista livre estilo K&R sobre MemoriaVirtual::sbk).
 */
void* kmalloc(uint32_t nbytes);

/**
 * Devolve ao heap do kernel um bloco obtido com kmalloc.
 */
void free(void* ap);

#endif
