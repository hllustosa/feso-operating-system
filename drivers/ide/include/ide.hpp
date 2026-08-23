#ifndef FESO_DRIVERS_IDE_HPP
#define FESO_DRIVERS_IDE_HPP

#include "hal/tipos.hpp"
#include "lista.h"

/* Valores de retorno e tipos de dispositivo IDE. */
constexpr int32_t IDE_INVALIDO = -1;
constexpr uint32_t IDE_TIPO_ATA = 0;
constexpr uint32_t IDE_TIPO_ATAPI = 1;

/* Tamanhos de setor (ATA/ATAPI). */
constexpr uint32_t ATA_TAM_SETOR = 512;
constexpr uint32_t ATAPI_TAM_SETOR = 2048;

/* Limite de polling em registradores de status. */
constexpr uint32_t ATA_TIMEOUT = 1000000;

/* IRQ padrão dos canais IDE (PIC). */
constexpr uint8_t ATA_IRQ_PRIMARIO = 0x0E;
constexpr uint8_t ATA_IRQ_SECUNDARIO = 0x0F;

/* Barramentos I/O ATA/ATAPI. */
constexpr uint16_t ATA_BUS_PRIMARIO = 0x1F0;
constexpr uint16_t ATA_BUS_SECUNDARIO = 0x170;

/* Seleção master/slave no registrador Device/Head. */
constexpr uint8_t ATA_DRIVE_MASTER = 0xA0;
constexpr uint8_t ATA_DRIVE_SLAVE = 0xB0;

/* Offsets de registradores a partir da base do barramento. Ref.: ATA/ATAPI. */
constexpr uint16_t ATA_OFF_DADOS = 0;
constexpr uint16_t ATA_OFF_FEATURES = 1;
constexpr uint16_t ATA_OFF_SETOR_COUNT = 2;
constexpr uint16_t ATA_OFF_END1 = 3;
constexpr uint16_t ATA_OFF_END2 = 4;
constexpr uint16_t ATA_OFF_END3 = 5;
constexpr uint16_t ATA_OFF_DRIVE_SEL = 6;
constexpr uint16_t ATA_OFF_CMD = 7;
constexpr uint16_t ATA_OFF_DCR = 0x206;

inline uint16_t ata_porta_dados(uint32_t bus) {
    return static_cast<uint16_t>(bus + ATA_OFF_DADOS);
}
inline uint16_t ata_porta_features(uint32_t bus) {
    return static_cast<uint16_t>(bus + ATA_OFF_FEATURES);
}
inline uint16_t ata_porta_setor_count(uint32_t bus) {
    return static_cast<uint16_t>(bus + ATA_OFF_SETOR_COUNT);
}
inline uint16_t ata_porta_end1(uint32_t bus) {
    return static_cast<uint16_t>(bus + ATA_OFF_END1);
}
inline uint16_t ata_porta_end2(uint32_t bus) {
    return static_cast<uint16_t>(bus + ATA_OFF_END2);
}
inline uint16_t ata_porta_end3(uint32_t bus) {
    return static_cast<uint16_t>(bus + ATA_OFF_END3);
}
inline uint16_t ata_porta_drive_sel(uint32_t bus) {
    return static_cast<uint16_t>(bus + ATA_OFF_DRIVE_SEL);
}
inline uint16_t ata_porta_cmd(uint32_t bus) {
    return static_cast<uint16_t>(bus + ATA_OFF_CMD);
}
inline uint16_t ata_porta_dcr(uint32_t bus) {
    return static_cast<uint16_t>(bus + ATA_OFF_DCR);
}

/* Comandos ATA/ATAPI (opcodes). */
constexpr uint8_t ATA_CMD_IDENTIFY = 0xEC;
constexpr uint8_t ATA_CMD_IDENTIFY_PACKET = 0xA1;
constexpr uint8_t ATA_CMD_READ_SECTORS = 0x20;
constexpr uint8_t ATA_CMD_WRITE_SECTORS = 0x30;
constexpr uint8_t ATA_CMD_PACKET = 0xA0;
constexpr uint8_t ATAPI_CMD_READ = 0xA8;

/* Bits do registrador Status. */
constexpr uint8_t ATA_STATUS_ERR = 0x01;
constexpr uint8_t ATA_STATUS_DRQ = 0x08;
constexpr uint8_t ATA_STATUS_BSY = 0x80;
constexpr uint8_t ATA_STATUS_BSY_DRQ = 0x88;

/* Device/Head: bit LBA + bits altos do LBA28. */
constexpr uint8_t ATA_DEVICE_LBA = 0xE0;
constexpr uint8_t ATA_LBA_HEAD_MASK = 0x0F;

/* Palavras de 16 bits por setor ATA no PIO. */
constexpr uint32_t ATA_PALAVRAS_POR_SETOR = 256;

/* Porta VFS / protocolo do driver. */
constexpr uint16_t IDE_PORTA_MENSAGENS = 82;
constexpr const char* IDE_CAMINHO_DEV = "/dev/ide";
constexpr size_t IDE_TAM_CAMINHO_ARQUIVO = 50;
constexpr size_t IDE_TAM_MSG_RESPOSTA = 100;
constexpr size_t IDE_TAM_PACOTE_ATAPI = 12;
constexpr size_t IDE_QTD_SLOTS_IDENTIFY = 8;

/* Códigos de solicitação no BlocoIde. */
constexpr int32_t IDE_COD_LER_ATA = 0;
constexpr int32_t IDE_COD_ESCREVER_ATA = 1;
constexpr int32_t IDE_COD_LER_ATAPI = 2;
constexpr int32_t IDE_COD_IDENTIFICAR = 3;

/*
 * Pedido de I/O IDE enviado por mensagem (layout fixo na ABI com lib/ide).
 * bus/drive/tipo no código IDENTIFICAR são interpretados como flags
 * (não-zero = primário/master/ATA).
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

void ide_inicializar();
void ide_adicionar_solicitacoes(char* msg);
void tratar_solicitacoes();
int32_t ide_selecionar_drive(uint32_t bus, uint32_t drive, uint32_t tam_setor);
int32_t ide_ler_setor_atapi(uint32_t bus, uint32_t drive, uint32_t lba, uint8_t* buffer);
int32_t ide_ler_setor_ata(uint32_t bus, uint32_t drive, uint32_t lba, uint8_t* buffer);
int32_t ide_escrever_setor_ata(uint32_t bus, uint32_t drive, uint32_t lba, uint8_t* buffer);
int32_t ide_identificar(uint16_t* buffer, uint32_t bus, uint32_t drive, uint32_t tipo);
int32_t ide_identificar2(uint16_t* buffer, uint32_t bus, uint32_t drive, uint32_t tipo);
int32_t ide_identificar3(uint16_t* buf, uint32_t bus, uint32_t drive, uint32_t tipo);

#endif
