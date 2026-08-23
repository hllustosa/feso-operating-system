#ifndef _FAT
#define _FAT

#include "lista.h"
#include "hal/tipos.hpp"

constexpr uint32_t TAM_CLUSTER = 512;
constexpr uint16_t LER_ENTRADA = 0;
constexpr uint16_t ALTERAR_ENTRADA = 1;

constexpr uint8_t ATR_SOM_LEITURA = 0x01;
constexpr uint8_t ATR_OCULTO = 0x02;
constexpr uint8_t ATR_SISTEMA = 0x04;
constexpr uint8_t ATR_VOLUME_ID = 0x08;
constexpr uint8_t ATR_DIRETORIO = 0x10;
constexpr uint8_t ATR_ARQUIVO = 0x20;

/* Marcador de fim de cadeia na FAT32. */
constexpr uint32_t EOC = 0x0FFFFFFF;

/* Cluster inicial do diretório raiz em FAT32. */
constexpr uint32_t FAT_CLUSTER_RAIZ = 2;

constexpr const char* FAT_CAMINHO_TEMP = "/dev/fat_temp";
constexpr const char* FAT_CAMINHO_RAIZ_VFS = "/dev/hdd_root";
constexpr const char* FAT_PONTO_MONTAGEM = "/hdd";
constexpr const char* FAT_PREFIXO_MONTAGEM = "/hdd/";
constexpr const char* FAT_OEM_NOME = "MSWIN4.1";
constexpr uint16_t FAT_PORTA_MENSAGENS = 91;
constexpr size_t FAT_TAM_BUFFER_DADOS = 1024;
constexpr size_t FAT_TAM_CAMINHO = 100;
constexpr size_t FAT_TAM_NOME_NO = 80;
constexpr size_t FAT_TAM_MSG = 100;
constexpr size_t FAT_TAM_INFO_IDENTIFY = 1024;

struct Cluster {
    char* dados;
};

typedef struct fat_extBS_32 {
    uint32_t tam_tabela_32;
    uint16_t ext_flags;
    uint16_t fat_versao;
    uint32_t cluster_raiz;
    uint16_t fat_info;
    uint16_t backup_BS_setor;
    uint8_t reservado_0[12];
    uint8_t num_drive;
    uint8_t reservado_1;
    uint8_t boot_ass;
    uint32_t volume_id;
    uint8_t rotulo_volume[11];
    uint8_t tipo_sistema[8];
} __attribute__((packed)) fat_extBS_32_t;

typedef struct fat_BS {
    uint8_t bootjmp[3];
    uint8_t oem_nome[8];
    uint16_t bytes_por_setor;
    uint8_t setores_por_cluster;
    uint16_t qtd_setores_reservados;
    uint8_t qtd_tabelas;
    uint16_t qtd_dados_raiz;
    uint16_t num_total_setores_16;
    uint8_t tipo_midia;
    uint16_t tam_tabela_16;
    uint16_t setores_por_trilha;
    uint16_t qtd_cabecas_leitura;
    uint32_t num_set_escondidos;
    uint32_t qtd_total_setores_32;
    fat_extBS_32_t secao_extendida;
} __attribute__((packed)) fat_BS_t;

typedef struct fat_info {
    uint32_t fat_info_ass;
    uint8_t reservado[480];
    uint32_t fat_info_ass2;
    uint32_t qtd_cluster_livres;
    uint32_t prox_cluster_livre;
    uint8_t reservado2[12];
    uint32_t fat_info_final;
} __attribute__((packed)) fat_info_t;

typedef struct entrada_diretorio {
    uint8_t dir_nome[11];
    uint8_t dir_atributos;
    uint8_t nt_reservado;
    uint8_t criacao_decimos_seg;
    uint16_t criacao_hora;
    uint16_t criacao_data;
    uint16_t data_ult_acesso;
    uint16_t num_primeiro_clusterHI;
    uint16_t hora_ult_modificacao;
    uint16_t data_ult_modificacao;
    uint16_t num_primeiro_clusterLO;
    uint32_t tam_arquivo;
} __attribute__((packed)) entrada_diretorio_t;

struct No {
    DESCRITOR descritor;
    uint8_t* nome;
    entrada_diretorio* arq;
};

extern fat_BS bs;
extern fat_extBS_32_t ex;
extern fat_info_t fat_info;
extern entrada_diretorio_t dir_final;

extern char dados[TAM_CLUSTER];
extern char dados1[TAM_CLUSTER];
extern char setor_boot[TAM_CLUSTER];
extern char setor_boot1[TAM_CLUSTER];
extern char buf[TAM_CLUSTER];
extern char buf1[TAM_CLUSTER];

extern Lista<entrada_diretorio> diretorio_raiz;
extern uint16_t info_identificar[FAT_TAM_INFO_IDENTIFY];

void fat_inicializar();
void fat_tratar_solicitacoes(char* msg);
void apagar_arquivo(char* nome);

extern uint32_t primeiro_setor_dados;
extern uint32_t primeiro_setor_fat;
extern uint32_t num_total_setores_dados;
extern uint32_t num_total_clusters;

void fat_ler_setor(uint8_t* dados, uint32_t setor_lba);
void fat_escrever_setor(uint8_t* dados, uint32_t setor_lba);
void fat_identificar(uint8_t* dados, uint32_t bus, uint32_t drive, uint32_t tipo);
uint32_t calcular_setor_absoluto(uint32_t cluster);
uint32_t obter_prox_cluster_livre();
void carregar_diretorio_raiz();
void salvar_diretorio_raiz();
void carregar_fat32();
void formatar_fat32();
void acessar_fat(uint32_t cluster, uint16_t op, uint32_t* valor);
void salvar_fatinfo();
void abrir_arquivo(char* nome, char* nome_vfs);
uint32_t salvar_arquivo(char* nome, char* nome_vfs);

#endif
