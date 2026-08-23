#include "fat.h"
#include "sistema.h"
#include "util.h"
#include "lista.h"
#include "io.h"
#include "ide.h"
#include "sistimer.h"

/* Constantes usadas só na formatação (spec FAT32 / BPB). */
constexpr uint16_t FAT_BPB_BYTES_POR_SETOR = 512;
constexpr uint8_t FAT_BPB_SETORES_POR_CLUSTER = 1;
constexpr uint16_t FAT_BPB_SETORES_RESERVADOS = 32;
constexpr uint8_t FAT_BPB_QTD_TABELAS = 1;
constexpr uint8_t FAT_BPB_TIPO_MIDIA = 0xF8;
constexpr uint8_t FAT_BPB_NUM_DRIVE_HD = 0x80;
constexpr uint8_t FAT_BPB_BOOT_ASS = 0x29;
constexpr uint32_t FAT_INFO_ASS = 0x41615252;
constexpr uint32_t FAT_INFO_ASS2 = 0x61417272;
constexpr uint32_t FAT_INFO_FINAL = 0xAA550000;
constexpr uint32_t FAT_MASCARA_ENTRADA = 0x0FFFFFFF;
constexpr uint32_t FAT_MASCARA_ALTA = 0xF0000000;
constexpr uint16_t FAT_IDENTIFY_WORD_LBA28 = 60;
constexpr size_t FAT_BYTES_POR_ENTRADA = 4;

uint32_t calcular_setor_absoluto(uint32_t cluster) {
    return cluster - FAT_CLUSTER_RAIZ + primeiro_setor_dados;
}

uint32_t obter_prox_cluster_livre() {
    uint32_t valor;
    uint32_t i;

    for (i = fat_info.prox_cluster_livre; i < num_total_clusters; i++) {
        acessar_fat(i, LER_ENTRADA, &valor);
        if (valor == 0) {
            break;
        }
    }

    fat_info.prox_cluster_livre = i + 1;
    salvar_fatinfo();
    return i;
}

void carregar_diretorio_raiz() {
    diretorio_raiz.limpar();

    int32_t serv;
    int32_t ret;
    entrada_diretorio_t ent;

    abrir_arquivo(const_cast<char*>(""), const_cast<char*>(FAT_CAMINHO_RAIZ_VFS));
    DESCRITOR descritor = _abrir(const_cast<char*>(FAT_CAMINHO_RAIZ_VFS), 'A', &serv);

    do {
        ret = ler(descritor, reinterpret_cast<char*>(&ent), sizeof(entrada_diretorio_t));
        if (ent.dir_nome[0] != '\0') {
            diretorio_raiz.adicionar(ent);
        } else {
            break;
        }
    } while (ret != VFS_EOF);

    _fechar(descritor);
}

void salvar_diretorio_raiz() {
    int32_t serv;

    dir_final.dir_nome[0] = '\0';
    diretorio_raiz.adicionar(dir_final);

    char* caux = reinterpret_cast<char*>(malloc(TAM_CLUSTER));
    DESCRITOR descritor = _abrir(const_cast<char*>(FAT_CAMINHO_RAIZ_VFS), 'a', &serv);

    for (int32_t i = 0; i < diretorio_raiz.tamanho(); i++) {
        escrever(descritor, reinterpret_cast<uint8_t*>(&diretorio_raiz[i]),
                 sizeof(entrada_diretorio_t));
    }

    _fechar(descritor);
    salvar_arquivo(const_cast<char*>(""), const_cast<char*>(FAT_CAMINHO_RAIZ_VFS));
    free(caux);
    diretorio_raiz.remover(diretorio_raiz.tamanho() - 1);
}

void carregar_fat32() {
    fat_ler_setor(reinterpret_cast<uint8_t*>(setor_boot), 0);
    fat_BS* bsaux = reinterpret_cast<fat_BS*>(setor_boot);
    memcpy(reinterpret_cast<char*>(&bs), reinterpret_cast<char*>(bsaux), sizeof(fat_BS));

    if (strcmp(reinterpret_cast<char*>(bs.oem_nome), const_cast<char*>(FAT_OEM_NOME))) {
        formatar_fat32();
    }

    fat_ler_setor(reinterpret_cast<uint8_t*>(setor_boot), bs.secao_extendida.fat_info);
    memcpy(reinterpret_cast<char*>(&fat_info), setor_boot, sizeof(fat_info));

    primeiro_setor_dados =
        bs.qtd_setores_reservados + (bs.qtd_tabelas * bs.secao_extendida.tam_tabela_32);
    primeiro_setor_fat = bs.qtd_setores_reservados;
    num_total_setores_dados =
        bs.qtd_total_setores_32 - (bs.qtd_setores_reservados + bs.secao_extendida.tam_tabela_32);
    num_total_clusters = bs.qtd_total_setores_32;

    carregar_diretorio_raiz();
}

void formatar_fat32() {
    uint32_t qtd_setores_lba28;

    fat_identificar(reinterpret_cast<uint8_t*>(info_identificar), 1, 1, 1);
    qtd_setores_lba28 =
        *reinterpret_cast<uint32_t*>(&info_identificar[FAT_IDENTIFY_WORD_LBA28]);

    bs.bootjmp[0] = 0x00;
    bs.bootjmp[1] = 0x00;
    bs.bootjmp[2] = 0x00;
    memcpy(bs.oem_nome, FAT_OEM_NOME, strlen(const_cast<char*>(FAT_OEM_NOME)) + 1);

    bs.bytes_por_setor = FAT_BPB_BYTES_POR_SETOR;
    bs.setores_por_cluster = FAT_BPB_SETORES_POR_CLUSTER;
    bs.qtd_setores_reservados = FAT_BPB_SETORES_RESERVADOS;
    bs.qtd_tabelas = FAT_BPB_QTD_TABELAS;
    bs.num_total_setores_16 = 0;
    bs.tipo_midia = FAT_BPB_TIPO_MIDIA;
    bs.tam_tabela_16 = 0;
    bs.setores_por_trilha = 0;
    bs.qtd_cabecas_leitura = 0;
    bs.num_set_escondidos = 0;
    bs.qtd_total_setores_32 = qtd_setores_lba28;

    ex.tam_tabela_32 = (bs.qtd_total_setores_32 - bs.qtd_setores_reservados) /
                       ((256 + bs.qtd_tabelas) / 2);
    ex.ext_flags = 0x00;
    ex.fat_versao = 0x00;
    ex.cluster_raiz = FAT_CLUSTER_RAIZ;
    ex.fat_info = 1;
    ex.backup_BS_setor = 0;
    memset(ex.reservado_0, 0, sizeof(ex.reservado_0));
    ex.num_drive = FAT_BPB_NUM_DRIVE_HD;
    memset(&ex.reservado_1, 0, sizeof(ex.reservado_1));
    ex.boot_ass = FAT_BPB_BOOT_ASS;
    ex.volume_id = 1;
    bs.secao_extendida = ex;

    char* setor = reinterpret_cast<char*>(malloc(sizeof(char) * FAT_BPB_BYTES_POR_SETOR));
    memcpy(setor, reinterpret_cast<char*>(&bs), sizeof(bs));
    fat_escrever_setor(reinterpret_cast<uint8_t*>(setor), 0);
    free(setor);

    primeiro_setor_dados =
        bs.qtd_setores_reservados + (bs.qtd_tabelas * bs.secao_extendida.tam_tabela_32);
    primeiro_setor_fat = bs.qtd_setores_reservados;
    num_total_setores_dados =
        bs.qtd_total_setores_32 - (bs.qtd_setores_reservados + bs.secao_extendida.tam_tabela_32);
    num_total_clusters = bs.qtd_total_setores_32;

    fat_info.fat_info_ass = FAT_INFO_ASS;
    fat_info.fat_info_ass2 = FAT_INFO_ASS2;
    fat_info.qtd_cluster_livres = num_total_clusters - primeiro_setor_dados;
    fat_info.prox_cluster_livre = FAT_CLUSTER_RAIZ;
    fat_info.fat_info_final = FAT_INFO_FINAL;
    salvar_fatinfo();

    memset(reinterpret_cast<uint8_t*>(info_identificar), '\0', FAT_BPB_BYTES_POR_SETOR);
    for (int32_t i = primeiro_setor_fat;
         i < static_cast<int32_t>(primeiro_setor_fat + bs.secao_extendida.tam_tabela_32); i++) {
        fat_escrever_setor(reinterpret_cast<uint8_t*>(info_identificar), i);
    }

    entrada_diretorio_t* dir =
        reinterpret_cast<entrada_diretorio_t*>(malloc(sizeof(entrada_diretorio_t) * 2));
    memset(dir[0].dir_nome, '\0', 11);
    dir[0].dir_atributos = ATR_VOLUME_ID;
    dir[0].nt_reservado = 0x00;
    dir[0].criacao_decimos_seg = 0x00;
    dir[0].criacao_hora = 0x00;
    dir[0].criacao_data = 0x00;
    dir[0].data_ult_acesso = 0x00;
    dir[0].num_primeiro_clusterHI = 0x00;
    dir[0].hora_ult_modificacao = 0x00;
    dir[0].data_ult_modificacao = 0x00;
    dir[0].num_primeiro_clusterLO = static_cast<uint16_t>(bs.secao_extendida.cluster_raiz);
    dir[0].tam_arquivo = 0x00;
    memset(reinterpret_cast<uint8_t*>(&dir[1]), '\0', sizeof(entrada_diretorio_t));

    char* cdir_raiz = reinterpret_cast<char*>(malloc(sizeof(char) * FAT_BPB_BYTES_POR_SETOR));
    memcpy(cdir_raiz, reinterpret_cast<char*>(dir), sizeof(entrada_diretorio_t) * 2);
    fat_escrever_setor(reinterpret_cast<uint8_t*>(cdir_raiz),
                       calcular_setor_absoluto(FAT_CLUSTER_RAIZ));
    free(cdir_raiz);

    uint32_t val = EOC;
    acessar_fat(FAT_CLUSTER_RAIZ, ALTERAR_ENTRADA, &val);
    free(dir);

    carregar_diretorio_raiz();
}

void acessar_fat(uint32_t cluster, uint16_t op, uint32_t* valor) {
    uint32_t fat_deslocamento = cluster * FAT_BYTES_POR_ENTRADA;
    uint32_t fat_setor = primeiro_setor_fat + (fat_deslocamento / TAM_CLUSTER);
    uint32_t ent_deslocamento = fat_deslocamento % TAM_CLUSTER;

    fat_ler_setor(reinterpret_cast<uint8_t*>(buf), fat_setor);

    if (op == LER_ENTRADA) {
        *valor = *reinterpret_cast<uint32_t*>(&buf[ent_deslocamento]) & FAT_MASCARA_ENTRADA;
    } else if (op == ALTERAR_ENTRADA) {
        *valor = *valor & FAT_MASCARA_ENTRADA;
        *reinterpret_cast<uint32_t*>(&buf[ent_deslocamento]) =
            (*reinterpret_cast<uint32_t*>(&buf[ent_deslocamento])) & FAT_MASCARA_ALTA;
        *reinterpret_cast<uint32_t*>(&buf[ent_deslocamento]) =
            (*reinterpret_cast<uint32_t*>(&buf[ent_deslocamento])) | *valor;
        fat_escrever_setor(reinterpret_cast<uint8_t*>(buf), fat_setor);
    }
}

void salvar_fatinfo() {
    memcpy(dados, reinterpret_cast<char*>(&fat_info), sizeof(fat_info));
    fat_escrever_setor(reinterpret_cast<uint8_t*>(dados), bs.secao_extendida.fat_info);
}
