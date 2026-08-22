#ifndef _IDE_USR
#define _IDE_USR

#include "hal/tipos.hpp"

struct Bloco_Ide {
    int32_t codigo;
    PID pid;
    int32_t lba;
    int32_t param1;
    int32_t param2;
    int32_t param3;
    uint8_t arquivo[50];
};

void ler_setor_ata(uint8_t* arq, int32_t lba);
void escrever_setor_ata(uint8_t* arq, int32_t lba);
void ler_setor_atapi(uint8_t* arq, int32_t lba);
void identificar(uint8_t* arq, uint32_t bus, uint32_t drive, uint32_t tipo);
#endif