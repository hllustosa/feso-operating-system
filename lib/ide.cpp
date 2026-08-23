#include "ide.h"
#include "sistema.h"
#include "util.h"
#include "io.h"

constexpr size_t IDE_TAM_MENSAGEM = 100;
constexpr uint16_t IDE_PORTA_DRIVER = 82;
constexpr int32_t IDE_COD_LER_ATA = 0;
constexpr int32_t IDE_COD_ESCREVER_ATA = 1;
constexpr int32_t IDE_COD_LER_ATAPI = 2;
constexpr int32_t IDE_COD_IDENTIFICAR = 3;

void ler_setor_ata(uint8_t* arq, int32_t lba) {
    uint8_t msg[IDE_TAM_MENSAGEM];

    BlocoIde bloco;
    bloco.pid = obter_pid();
    bloco.codigo = IDE_COD_LER_ATA;
    bloco.lba = lba;
    memcpy(bloco.arquivo, arq, strlen(reinterpret_cast<char*>(arq)) + 1);

    memcpy(msg, reinterpret_cast<uint8_t*>(&bloco), sizeof(BlocoIde));
    enviar_receber_msg(IDE_PORTA_DRIVER, msg);
}

void escrever_setor_ata(uint8_t* arq, int32_t lba) {
    uint8_t msg[IDE_TAM_MENSAGEM];

    BlocoIde bloco;
    bloco.pid = obter_pid();
    bloco.codigo = IDE_COD_ESCREVER_ATA;
    bloco.lba = lba;
    memcpy(bloco.arquivo, arq, strlen(reinterpret_cast<char*>(arq)) + 1);

    memcpy(msg, reinterpret_cast<uint8_t*>(&bloco), sizeof(BlocoIde));
    enviar_receber_msg(IDE_PORTA_DRIVER, msg);
}

void ler_setor_atapi(uint8_t* arq, int32_t lba) {
    uint8_t msg[IDE_TAM_MENSAGEM];

    BlocoIde bloco;
    bloco.pid = obter_pid();
    bloco.codigo = IDE_COD_LER_ATAPI;
    bloco.lba = lba;
    memcpy(bloco.arquivo, arq, strlen(reinterpret_cast<char*>(arq)) + 1);

    memcpy(msg, reinterpret_cast<uint8_t*>(&bloco), sizeof(BlocoIde));
    enviar_receber_msg(IDE_PORTA_DRIVER, msg);
}

void identificar(uint8_t* arq, uint32_t bus, uint32_t drive, uint32_t tipo) {
    uint8_t msg[IDE_TAM_MENSAGEM];

    BlocoIde bloco;
    bloco.pid = obter_pid();
    bloco.codigo = IDE_COD_IDENTIFICAR;
    bloco.bus = static_cast<int32_t>(bus);
    bloco.drive = static_cast<int32_t>(drive);
    bloco.tipo = static_cast<int32_t>(tipo);
    memcpy(bloco.arquivo, arq, strlen(reinterpret_cast<char*>(arq)) + 1);

    memcpy(msg, reinterpret_cast<uint8_t*>(&bloco), sizeof(BlocoIde));
    enviar_receber_msg(IDE_PORTA_DRIVER, msg);
}
