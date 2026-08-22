#ifndef _ISO_9660
#define _ISO_9660

#include "hal/tipos.hpp"

#define TAM_SETOR

struct Cvoldesc {
    uint8_t magic[8];
    uint8_t systemid[32];
    uint8_t volumeid[32];
    uint8_t unused[8];
    uint8_t volsize[8];
    uint8_t charset[32];
    uint8_t volsetsize[4];
    uint8_t volseqnum[4];
    uint8_t blocksize[4];
    uint8_t pathsize[8];
    uint8_t lpathloc[4];
    uint8_t olpathloc[4];
    uint8_t mpathloc[4];
    uint8_t ompathloc[4];
    uint8_t rootdir[34];
    uint8_t volumeset[128];
    uint8_t publisher[128];
    uint8_t preparer[128];
    uint8_t application[128];
    uint8_t notice[37];
    uint8_t abstract[37];
    uint8_t biblio[37];
    uint8_t cdate[17];
    uint8_t mdate[17];
    uint8_t xdate[17];
    uint8_t edate[17];
    uint8_t fsvers;
} __attribute__((packed));

struct Cpath {
    uint8_t namelen;
    uint8_t xlen;
    uint8_t dloc[4];
    uint8_t parent[2];
    uint8_t name[1];
} __attribute__((packed));

struct Cdir {
    uint8_t len;
    uint8_t xlen;
    uint8_t dloc[8];
    uint8_t dlen[8];
    uint8_t date[7];
    uint8_t flags;
    uint8_t unitsize;
    uint8_t gapsize;
    uint8_t volseqnum[4];
    uint8_t namelen;
    uint8_t name[1];
} __attribute__((packed));

struct CArquivo {
    char val[256];
};

struct No {
    uint32_t lba;
    uint32_t tam;
    DESCRITOR descritor;
    char* nome;
};

#endif
