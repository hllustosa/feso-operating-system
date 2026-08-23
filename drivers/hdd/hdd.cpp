#include "hdd.hpp"
#include "sistema.h"
#include "util.h"
#include "io.h"
#include "sistimer.h"
#include "hal/interrupt.hpp"

Lista<BlocoIde> solicitacoes;

int32_t driver_ata;
int32_t bus_ata;
int32_t driver_atapi;
int32_t bus_atapi;
volatile int32_t timeout;
volatile int32_t em_espera;

uint16_t info_identificar[IDE_QTD_SLOTS_IDENTIFY][ATA_PALAVRAS_POR_SETOR];
uint8_t mensagem[IDE_TAM_MSG_RESPOSTA];

/* Atraso ~400 ns após seleção de drive (quatro leituras do DCR). */
static void ata_atraso_selecao(uint32_t bus) {
    inportb(ata_porta_dcr(bus));
    inportb(ata_porta_dcr(bus));
    inportb(ata_porta_dcr(bus));
    inportb(ata_porta_dcr(bus));
}

static int32_t ata_verificar_timeout(uint32_t& contador) {
    if (contador >= ATA_TIMEOUT) {
        return IDE_INVALIDO;
    }
    contador = 0;
    return 0;
}

void ide_inicializar() {
    timeout = 0;
    driver_ata = 0;
    bus_ata = 0;
    driver_atapi = 0;
    bus_atapi = 0;

    if (ide_identificar(info_identificar[0], ATA_BUS_PRIMARIO, ATA_DRIVE_MASTER, IDE_TIPO_ATA) ==
        static_cast<int32_t>(IDE_TIPO_ATA)) {
        bus_ata = ATA_BUS_PRIMARIO;
        driver_ata = ATA_DRIVE_MASTER;
    } else if (ide_identificar(info_identificar[1], ATA_BUS_PRIMARIO, ATA_DRIVE_SLAVE,
                               IDE_TIPO_ATA) == static_cast<int32_t>(IDE_TIPO_ATA)) {
        bus_ata = ATA_BUS_PRIMARIO;
        driver_ata = ATA_DRIVE_SLAVE;
    } else if (ide_identificar(info_identificar[2], ATA_BUS_SECUNDARIO, ATA_DRIVE_MASTER,
                               IDE_TIPO_ATA) == static_cast<int32_t>(IDE_TIPO_ATA)) {
        bus_ata = ATA_BUS_SECUNDARIO;
        driver_ata = ATA_DRIVE_MASTER;
    } else if (ide_identificar(info_identificar[3], ATA_BUS_SECUNDARIO, ATA_DRIVE_SLAVE,
                               IDE_TIPO_ATA) == static_cast<int32_t>(IDE_TIPO_ATA)) {
        bus_ata = ATA_BUS_SECUNDARIO;
        driver_ata = ATA_DRIVE_SLAVE;
    }

    if (ide_identificar(info_identificar[4], ATA_BUS_PRIMARIO, ATA_DRIVE_MASTER, IDE_TIPO_ATAPI) ==
        static_cast<int32_t>(IDE_TIPO_ATAPI)) {
        bus_atapi = ATA_BUS_PRIMARIO;
        driver_atapi = ATA_DRIVE_MASTER;
    } else if (ide_identificar(info_identificar[5], ATA_BUS_PRIMARIO, ATA_DRIVE_SLAVE,
                               IDE_TIPO_ATAPI) == static_cast<int32_t>(IDE_TIPO_ATAPI)) {
        bus_atapi = ATA_BUS_PRIMARIO;
        driver_atapi = ATA_DRIVE_SLAVE;
    } else if (ide_identificar(info_identificar[6], ATA_BUS_SECUNDARIO, ATA_DRIVE_MASTER,
                               IDE_TIPO_ATAPI) == static_cast<int32_t>(IDE_TIPO_ATAPI)) {
        bus_atapi = ATA_BUS_SECUNDARIO;
        driver_atapi = ATA_DRIVE_MASTER;
    } else if (ide_identificar(info_identificar[7], ATA_BUS_SECUNDARIO, ATA_DRIVE_SLAVE,
                               IDE_TIPO_ATAPI) == static_cast<int32_t>(IDE_TIPO_ATAPI)) {
        bus_atapi = ATA_BUS_SECUNDARIO;
        driver_atapi = ATA_DRIVE_SLAVE;
    }

    escutar_porta(IDE_PORTA_MENSAGENS);

    int32_t arq = abrir(const_cast<char*>(IDE_CAMINHO_DEV), 'a');
    escrever(arq, itoa(bus_ata, 16), 10);
    escrever(arq, "\n", 1);
    escrever(arq, itoa(driver_ata, 16), 10);
    escrever(arq, "\n", 1);
    escrever(arq, itoa(bus_atapi, 16), 10);
    escrever(arq, "\n", 1);
    escrever(arq, itoa(driver_atapi, 16), 10);
    escrever(arq, "\n", 1);
    fechar(arq);
}

void ide_adicionar_solicitacoes(char* msg) {
    BlocoIde* bloco = reinterpret_cast<BlocoIde*>(msg);
    solicitacoes.adicionar(*bloco);
}

void tratar_solicitacoes() {
    int32_t servico;
    char msg_sucesso[IDE_TAM_MSG_RESPOSTA] = "sucesso";

    while (solicitacoes.tamanho() > 0) {
        BlocoIde& bloco = solicitacoes[0];

        if (bloco.codigo == IDE_COD_LER_ATA && driver_ata != 0) {
            uint8_t dados[ATA_TAM_SETOR];
            while (!ide_ler_setor_ata(bus_ata, driver_ata, bloco.lba, dados)) {
            }
            int32_t arq = _abrir(bloco.arquivo, 'A', &servico);
            escrever(arq, dados, ATA_TAM_SETOR);
            _fechar(arq);
            enviar_msg_pid(bloco.pid, msg_sucesso);
        } else if (bloco.codigo == IDE_COD_ESCREVER_ATA && driver_ata != 0) {
            uint8_t dados[ATA_TAM_SETOR];
            int32_t arq = _abrir(bloco.arquivo, 'A', &servico);
            ler(arq, dados, ATA_TAM_SETOR);
            _fechar(arq);
            while (!ide_escrever_setor_ata(bus_ata, driver_ata, bloco.lba, dados)) {
            }
            enviar_msg_pid(bloco.pid, msg_sucesso);
        } else if (bloco.codigo == IDE_COD_LER_ATAPI && driver_atapi != 0) {
            uint8_t dados[ATAPI_TAM_SETOR];
            while (!ide_ler_setor_atapi(bus_atapi, driver_atapi, bloco.lba, dados)) {
            }
            int32_t arq = _abrir(bloco.arquivo, 'A', &servico);
            escrever(arq, dados, ATAPI_TAM_SETOR);
            _fechar(arq);
            enviar_msg_pid(bloco.pid, msg_sucesso);
        } else if (bloco.codigo == IDE_COD_IDENTIFICAR) {
            uint8_t dados[ATA_TAM_SETOR];
            uint32_t bus = bloco.bus ? ATA_BUS_PRIMARIO : ATA_BUS_SECUNDARIO;
            uint32_t drive = bloco.drive ? ATA_DRIVE_MASTER : ATA_DRIVE_SLAVE;
            uint32_t tipo = bloco.tipo ? IDE_TIPO_ATA : IDE_TIPO_ATAPI;

            ide_identificar(reinterpret_cast<uint16_t*>(dados), bus, drive, tipo);

            int32_t arq = _abrir(bloco.arquivo, 'A', &servico);
            escrever(arq, dados, ATA_TAM_SETOR);
            _fechar(arq);
            enviar_msg_pid(bloco.pid, msg_sucesso);
        }

        solicitacoes.remover(0);
    }
}

int32_t main(int32_t argc, char* args[]) {
    (void)argc;
    (void)args;
    ide_inicializar();

    while (TRUE) {
        receber_msg(reinterpret_cast<char*>(mensagem), MSG_QLQR_PORTA);
        ide_adicionar_solicitacoes(reinterpret_cast<char*>(mensagem));
        tratar_solicitacoes();
    }
}

/*
 * Lê um setor ATA via LBA28 no barramento IDE indicado.
 * Ref.: especificação ATA/ATAPI (status, Device/Head, nIEN, LBA28).
 */
int32_t ide_ler_setor_ata(uint32_t bus, uint32_t drive, uint32_t lba, uint8_t* buffer) {
    (void)drive;
    int32_t status;

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY) {
        hal::cpu_pause();
    }

    outportb(ata_porta_drive_sel(bus),
             ATA_DEVICE_LBA | static_cast<uint8_t>((lba >> 24) & ATA_LBA_HEAD_MASK));
    ata_atraso_selecao(bus);

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY) {
        hal::cpu_pause();
    }

    outportb(ata_porta_end1(bus), static_cast<uint8_t>(lba));
    outportb(ata_porta_end2(bus), static_cast<uint8_t>(lba >> 8));
    outportb(ata_porta_end3(bus), static_cast<uint8_t>(lba >> 16));
    outportb(ata_porta_setor_count(bus), 1);
    outportb(ata_porta_cmd(bus), ATA_CMD_READ_SECTORS);

    inportb(ata_porta_dcr(bus));

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY) {
        hal::cpu_pause();
    }

    while (!((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_DRQ) &&
           !(status & ATA_STATUS_ERR)) {
        hal::cpu_pause();
    }

    if (status & ATA_STATUS_ERR) {
        return 0;
    }

    inportsw(ata_porta_dados(bus), buffer, ATA_PALAVRAS_POR_SETOR);
    inportb(ata_porta_dcr(bus));
    inportb(ata_porta_cmd(bus));
    return 1;
}

/*
 * Escreve um setor ATA via LBA28.
 * Ref.: especificação ATA/ATAPI.
 */
int32_t ide_escrever_setor_ata(uint32_t bus, uint32_t drive, uint32_t lba, uint8_t* buffer) {
    (void)drive;
    int32_t status;

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY) {
        hal::cpu_pause();
    }

    outportb(ata_porta_drive_sel(bus),
             ATA_DEVICE_LBA | static_cast<uint8_t>((lba >> 24) & ATA_LBA_HEAD_MASK));
    ata_atraso_selecao(bus);

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY) {
        hal::cpu_pause();
    }

    outportb(ata_porta_end1(bus), static_cast<uint8_t>(lba));
    outportb(ata_porta_end2(bus), static_cast<uint8_t>(lba >> 8));
    outportb(ata_porta_end3(bus), static_cast<uint8_t>(lba >> 16));
    outportb(ata_porta_setor_count(bus), 1);
    outportb(ata_porta_cmd(bus), ATA_CMD_WRITE_SECTORS);

    inportb(ata_porta_dcr(bus));

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY) {
        hal::cpu_pause();
    }

    while (!((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_DRQ) &&
           !(status & ATA_STATUS_ERR)) {
        hal::cpu_pause();
    }

    if (status & ATA_STATUS_ERR) {
        return 0;
    }

    for (uint32_t i = 0; i < ATA_PALAVRAS_POR_SETOR; i++) {
        outportw(ata_porta_dados(bus), reinterpret_cast<uint16_t*>(buffer)[i]);
    }

    inportb(ata_porta_dcr(bus));
    inportb(ata_porta_cmd(bus));
    return 1;
}

/*
 * Lê um setor ATAPI (ex.: CD-ROM) no LBA indicado via pacote 0xA8.
 */
int32_t ide_ler_setor_atapi(uint32_t bus, uint32_t drive, uint32_t lba, uint8_t* buffer) {
    uint8_t cmd_leitura[IDE_TAM_PACOTE_ATAPI] = {ATAPI_CMD_READ, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uint8_t status;
    uint32_t tamanho = 0;
    uint32_t cont = 0;

    if (!ide_selecionar_drive(bus, drive, ATAPI_TAM_SETOR)) {
        return 0;
    }

    cmd_leitura[9] = 1;
    cmd_leitura[2] = static_cast<uint8_t>((lba >> 24) & 0xFF);
    cmd_leitura[3] = static_cast<uint8_t>((lba >> 16) & 0xFF);
    cmd_leitura[4] = static_cast<uint8_t>((lba >> 8) & 0xFF);
    cmd_leitura[5] = static_cast<uint8_t>((lba >> 0) & 0xFF);

    outportsw(ata_porta_dados(bus), reinterpret_cast<uint16_t*>(cmd_leitura), 6);

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY && (cont++ < ATA_TIMEOUT)) {
        hal::cpu_pause();
    }
    if (cont >= ATA_TIMEOUT) {
        return 0;
    }
    cont = 0;

    while (!((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_DRQ) &&
           !(status & ATA_STATUS_ERR) && (cont++ < ATA_TIMEOUT)) {
        hal::cpu_pause();
    }
    if (cont >= ATA_TIMEOUT) {
        return 0;
    }
    cont = 0;

    tamanho = (static_cast<uint32_t>(inportb(ata_porta_end3(bus))) << 8) |
              static_cast<uint32_t>(inportb(ata_porta_end2(bus)));
    inportsw(ata_porta_dados(bus), buffer, tamanho / 2);

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY_DRQ && (cont++ < ATA_TIMEOUT)) {
    }
    if (cont >= ATA_TIMEOUT) {
        return 0;
    }

    return static_cast<int32_t>(tamanho);
}

int32_t ide_selecionar_drive(uint32_t bus, uint32_t drive, uint32_t tam_setor) {
    int32_t sucesso = 1;
    int32_t status;
    uint32_t cont = 0;

    outportb(ata_porta_drive_sel(bus), drive & (1 << 4));
    ata_atraso_selecao(bus);

    outportb(ata_porta_features(bus), 0x00);
    outportb(ata_porta_end2(bus), static_cast<uint8_t>(tam_setor & 0xFF));
    outportb(ata_porta_end3(bus), static_cast<uint8_t>(tam_setor >> 8));
    outportb(ata_porta_cmd(bus), ATA_CMD_PACKET);

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY && (!timeout) &&
           (cont++ < ATA_TIMEOUT)) {
        hal::cpu_pause();
    }
    if (cont >= ATA_TIMEOUT) {
        return 0;
    }
    cont = 0;

    while (!((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_DRQ) &&
           !(status & ATA_STATUS_ERR) && (!timeout) && (cont++ < ATA_TIMEOUT)) {
        hal::cpu_pause();
    }

    if (status & ATA_STATUS_ERR) {
        sucesso = 0;
    }
    if (cont >= ATA_TIMEOUT) {
        return 0;
    }

    return sucesso;
}

int32_t ide_identificar(uint16_t* buffer, uint32_t bus, uint32_t drive, uint32_t tipo) {
    (void)drive;
    uint32_t cont = 0;
    int32_t status;

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY && (cont++ < ATA_TIMEOUT)) {
        hal::cpu_pause();
    }
    if (ata_verificar_timeout(cont) == IDE_INVALIDO) {
        return IDE_INVALIDO;
    }

    outportb(ata_porta_drive_sel(bus), ATA_DEVICE_LBA | (0 & ATA_LBA_HEAD_MASK));
    ata_atraso_selecao(bus);

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY && (cont++ < ATA_TIMEOUT)) {
        hal::cpu_pause();
    }
    if (ata_verificar_timeout(cont) == IDE_INVALIDO) {
        return IDE_INVALIDO;
    }

    outportb(ata_porta_end1(bus), 0);
    outportb(ata_porta_end2(bus), 0);
    outportb(ata_porta_end3(bus), 0);
    outportb(ata_porta_setor_count(bus), 0);

    if (tipo == IDE_TIPO_ATA) {
        outportb(ata_porta_cmd(bus), ATA_CMD_IDENTIFY);
    } else if (tipo == IDE_TIPO_ATAPI) {
        outportb(ata_porta_cmd(bus), ATA_CMD_IDENTIFY_PACKET);
    } else {
        return IDE_INVALIDO;
    }

    inportb(ata_porta_dcr(bus));

    if (inportb(ata_porta_cmd(bus)) == 0x00) {
        return IDE_INVALIDO;
    }

    if (tipo == IDE_TIPO_ATA) {
        if (inportb(ata_porta_end2(bus)) != 0x00 || inportb(ata_porta_end3(bus)) != 0x00) {
            return IDE_INVALIDO;
        }
    }

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY && (cont++ < ATA_TIMEOUT)) {
        hal::cpu_pause();
    }
    if (ata_verificar_timeout(cont) == IDE_INVALIDO) {
        return IDE_INVALIDO;
    }

    while (!((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_DRQ) &&
           !(status & ATA_STATUS_ERR) && (cont++ < ATA_TIMEOUT)) {
        hal::cpu_pause();
    }
    if (ata_verificar_timeout(cont) == IDE_INVALIDO) {
        return IDE_INVALIDO;
    }

    if (status & ATA_STATUS_ERR) {
        return IDE_INVALIDO;
    }

    inportsw(ata_porta_dados(bus), buffer, ATA_PALAVRAS_POR_SETOR);
    inportb(ata_porta_dcr(bus));
    inportb(ata_porta_cmd(bus));
    return static_cast<int32_t>(tipo);
}

int32_t ide_identificar2(uint16_t* buffer, uint32_t bus, uint32_t drive, uint32_t tipo) {
    (void)drive;
    int32_t status;

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY) {
        hal::cpu_pause();
    }

    outportb(ata_porta_drive_sel(bus), ATA_DEVICE_LBA | (0 & ATA_LBA_HEAD_MASK));
    ata_atraso_selecao(bus);

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY) {
        hal::cpu_pause();
    }

    outportb(ata_porta_end1(bus), 0);
    outportb(ata_porta_end2(bus), 0);
    outportb(ata_porta_end3(bus), 0);
    outportb(ata_porta_setor_count(bus), 0);

    if (tipo == IDE_TIPO_ATA) {
        outportb(ata_porta_cmd(bus), ATA_CMD_IDENTIFY);
    } else if (tipo == IDE_TIPO_ATAPI) {
        outportb(ata_porta_cmd(bus), ATA_CMD_IDENTIFY_PACKET);
    } else {
        return 0;
    }

    inportb(ata_porta_dcr(bus));

    while ((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_BSY) {
        hal::cpu_pause();
    }

    while (!((status = inportb(ata_porta_cmd(bus))) & ATA_STATUS_DRQ) &&
           !(status & ATA_STATUS_ERR)) {
        hal::cpu_pause();
    }

    if (status & ATA_STATUS_ERR) {
        return 0;
    }

    inportsw(ata_porta_dados(bus), buffer, ATA_PALAVRAS_POR_SETOR);
    inportb(ata_porta_dcr(bus));
    inportb(ata_porta_cmd(bus));
    return 1;
}

int32_t ide_identificar3(uint16_t* buf, uint32_t bus, uint32_t drive, uint32_t tipo) {
    int32_t ret = 0;

    outportb(ata_porta_drive_sel(bus), static_cast<uint8_t>(drive));
    ata_atraso_selecao(bus);

    outportb(ata_porta_setor_count(bus), 0);
    outportb(ata_porta_end1(bus), 0);
    outportb(ata_porta_end2(bus), 0);
    outportb(ata_porta_end3(bus), 0);

    if (tipo == IDE_TIPO_ATA) {
        outportb(ata_porta_cmd(bus), ATA_CMD_IDENTIFY);
    } else if (tipo == IDE_TIPO_ATAPI) {
        outportb(ata_porta_cmd(bus), ATA_CMD_IDENTIFY_PACKET);
    } else {
        return ret;
    }

    ata_atraso_selecao(bus);

    for (uint32_t i = 0; i < ATA_TIMEOUT; i++) {
        uint8_t val = inportb(ata_porta_cmd(bus));
        if (val == 0) {
            break;
        }
        if ((val & ATA_STATUS_BSY_DRQ) == 0) {
            break;
        }
        if (val != ATA_STATUS_BSY) {
            ret = 1;
            break;
        }
    }

    if (ret) {
        inportsw(ata_porta_dados(bus), buf, ATA_PALAVRAS_POR_SETOR);
    }
    inportb(ata_porta_cmd(bus));
    return ret;
}
