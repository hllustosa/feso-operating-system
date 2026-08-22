/*   This program is free software: you can redistribute it and/or modify
 *    it under the terms of the GNU General Public License as published by
 *    the Free Software Foundation, either version 3 of the License, or
 *    (at your option) any later version.
 *
 *    This program is distributed in the hope that it will be useful,
 *    but WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *    GNU General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
#ifndef _FAT
#define _FAT

#include "Lista.h"
#define TAM_CLUSTER 512
#define LER_ENTRADA 0
#define ALTERAR_ENTRADA 1

#define ATR_SOM_LEITURA 0x01
#define ATR_OCULTO 0x02
#define ATR_SISTEMA 0x04
#define ATR_VOLUME_ID 0x08
#define ATR_DIRETORIO 0x10
#define ATR_ARQUIVO 0x20

const unsigned int EOC = 0x0FFFFFFF;

struct Cluster {
    char* dados;
};

typedef struct fat_extBS_32 {
    unsigned int tam_tabela_32;
    unsigned short ext_flags;
    unsigned short fat_versao;
    unsigned int cluster_raiz;
    unsigned short fat_info;
    unsigned short backup_BS_setor;
    unsigned char reservado_0[12];
    unsigned char num_drive;
    unsigned char reservado_1;
    unsigned char boot_ass;
    unsigned int volume_id;
    unsigned char rotulo_volume[11];
    unsigned char tipo_sistema[8];
} __attribute__((packed)) fat_extBS_32_t;

typedef struct fat_BS {
    unsigned char bootjmp[3];
    unsigned char oem_nome[8];
    unsigned short bytes_por_setor;
    unsigned char setores_por_cluster;
    unsigned short qtd_setores_reservados;
    unsigned char qtd_tabelas;
    unsigned short qtd_dados_raiz;
    unsigned short num_total_setores_16;
    unsigned char tipo_midia;
    unsigned short tam_tabela_16;
    unsigned short setores_por_trilha;
    unsigned short qtd_cabecas_leitura;
    unsigned int num_set_escondidos;
    unsigned int qtd_total_setores_32;
    fat_extBS_32_t secao_extendida;
} __attribute__((packed)) fat_BS_t;

typedef struct fat_info {
    unsigned int fat_info_ass;
    unsigned char reservado[480];
    unsigned int fat_info_ass2;
    unsigned int qtd_cluster_livres;
    unsigned int prox_cluster_livre;
    unsigned char reservado2[12];
    unsigned int fat_info_final;
} __attribute__((packed)) fat_info_t;

typedef struct entrada_diretorio {
    unsigned char dir_nome[11];
    unsigned char dir_atributos;
    unsigned char nt_reservado;
    unsigned char criacao_decimos_seg;
    unsigned short criacao_hora;
    unsigned short criacao_data;
    unsigned short data_ult_acesso;
    unsigned short num_primeiro_clusterHI;
    unsigned short hora_ult_modificacao;
    unsigned short data_ult_modificacao;
    unsigned short num_primeiro_clusterLO;
    unsigned int tam_arquivo;
} __attribute__((packed)) entrada_diretorio_t;

struct No {
    unsigned int descritor;
    unsigned char* nome;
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
extern unsigned short info_identificar[1024];

extern unsigned int primeiro_setor_dados;
extern unsigned int primeiro_setor_fat;
extern unsigned int num_total_setores_dados;
extern unsigned int num_total_clusters;

void fat_ler_setor(unsigned char* dados, unsigned int setor_lba);
void fat_escrever_setor(unsigned char* dados, unsigned int setor_lba);
void fat_identificar(unsigned char* dados, unsigned int bus, unsigned int drive, unsigned int tipo);
unsigned int calcular_setor_absoluto(unsigned int cluster);
unsigned int obter_prox_cluster_livre();
void carregar_diretorio_raiz();
void salvar_diretorio_raiz();
void carregar_fat32();
void formatar_fat32();
void acessar_fat(unsigned int cluster, unsigned short op, unsigned int* valor);
void salvar_fatinfo();
void abrir_arquivo(char* nome, char* nome_vfs);
unsigned int salvar_arquivo(char* nome, char* nome_vfs);

#endif
