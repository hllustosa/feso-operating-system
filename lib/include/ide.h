#ifndef _IDE_USR
#define _IDE_USR

#include "hal/tipos.hpp"

constexpr size_t IDE_TAM_CAMINHO_ARQUIVO = 50;

/*
 * Pedido de I/O IDE (mesmo layout do driver). Ver drivers/hdd/include/hdd.hpp.
 */
struct BlocoIde {
    int32_t codigo;
    PID pid;
    int32_t lba;
    int32_t bus;
    int32_t drive;
    int32_t tipo;
    uint8_t arquivo[IDE_TAM_CAMINHO_ARQUIVO];
};

void ler_setor_ata(uint8_t* arq, int32_t lba);
void escrever_setor_ata(uint8_t* arq, int32_t lba);
void ler_setor_atapi(uint8_t* arq, int32_t lba);
void identificar(uint8_t* arq, uint32_t bus, uint32_t drive, uint32_t tipo);

#endif
