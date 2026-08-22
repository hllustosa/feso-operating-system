#include "ide.h"
#include "sistema.h"
#include "util.h"
#include "io.h"

void ler_setor_ata(uint8_t* arq, int32_t lba) {
    uint8_t msg[100];

    // criando bloco
    Bloco_Ide b;
    b.pid = obter_pid();
    b.codigo = 0;
    b.lba = lba;
    memcpy(b.arquivo, arq, strlen(arq) + 1);

    // convertendo para mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Ide));

    // enviando
    enviar_receber_msg(82, msg);
}

void escrever_setor_ata(uint8_t* arq, int32_t lba) {
    uint8_t msg[100];

    // criando bloco
    Bloco_Ide b;
    b.pid = obter_pid();
    b.codigo = 1;
    b.lba = lba;
    memcpy(b.arquivo, arq, strlen(arq) + 1);

    // convertendo para mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Ide));

    // enviando
    enviar_receber_msg(82, msg);
}

void ler_setor_atapi(uint8_t* arq, int32_t lba) {
    uint8_t msg[100];

    // criando bloco
    Bloco_Ide b;
    b.pid = obter_pid();
    b.codigo = 2;
    b.lba = lba;
    memcpy(b.arquivo, arq, strlen(arq) + 1);

    // convertendo para mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Ide));

    // enviando
    enviar_receber_msg(82, msg);
}

void identificar(uint8_t* arq, uint32_t bus, uint32_t drive, uint32_t tipo) {
    uint8_t msg[100];

    // criando bloco
    Bloco_Ide b;
    b.pid = obter_pid();
    b.codigo = 3;
    b.param1 = bus;
    b.param2 = drive;
    b.param3 = tipo;
    memcpy(b.arquivo, arq, strlen(arq) + 1);

    // convertendo para mensagem
    memcpy(msg, (uint8_t*)&b, sizeof(Bloco_Ide));

    // enviando
    enviar_receber_msg(82, msg);
}
