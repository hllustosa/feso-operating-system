#ifndef _ISO_9660
#define _ISO_9660

#include "hal/tipos.hpp"

/*
 * Layout e constantes do ISO 9660 (ECMA-119). Os campos numéricos de vários
 * bytes são gravados em "both-endian": primeiro a versão little-endian e em
 * seguida a mesma informação em big-endian. O driver lê apenas a metade
 * little-endian, por isso os campos aparecem aqui como arrays de bytes.
 */

/* Tamanho de um setor lógico de CD-ROM em modo dados. */
constexpr size_t ISO_TAM_SETOR = 2048;

/* Os 16 primeiros setores são reservados; o descritor primário fica logo após. */
constexpr uint32_t ISO_LBA_DESCRITOR_PRIMARIO = 0x10;

/*
 * Assinatura do descritor primário: byte 0 é o tipo (1 = primário) e os bytes
 * 1 a 5 contêm o identificador padrão "CD001".
 */
constexpr uint8_t ISO_TIPO_DESCRITOR_PRIMARIO = 0x01;
constexpr uint8_t ISO_ID_PADRAO_PRIMEIRA_LETRA = 'C';

/* Bit 1 dos flags de uma entrada de diretório: a entrada é um subdiretório. */
constexpr uint8_t ISO_FLAG_DIRETORIO = 0x02;

/* Nomes de arquivo terminam com ";<versão>"; o driver descarta o sufixo. */
constexpr uint8_t ISO_SEPARADOR_VERSAO = ';';

/* Arquivo do VFS onde o descritor primário é despejado durante a inicialização. */
constexpr const char* ISO_CAMINHO_INFO = "/dev/disc_info";

/* Arquivo do VFS usado como área temporária ao ler setores da mídia. */
constexpr const char* ISO_CAMINHO_TEMP = "/dev/disc_temp";

/* Diretório do VFS onde a mídia é montada. */
constexpr const char* ISO_PONTO_MONTAGEM = "/cdrom";

/* Separador usado ao concatenar o caminho do pai com o nome da entrada. */
constexpr const char* ISO_SEPARADOR_CAMINHO = "/";

/* Porta em que o driver escuta os pedidos do VFS. */
constexpr uint16_t ISO_PORTA_MENSAGENS = 90;

/* Convenção do VFS: tamanho -1 em adicionar_no cria um diretório. */
constexpr uint32_t ISO_TAM_NO_DIRETORIO = static_cast<uint32_t>(-1);

constexpr size_t ISO_TAM_CAMINHO = 256;
constexpr size_t ISO_TAM_NOME = 256;
constexpr size_t ISO_TAM_MSG = 100;

/* A unidade pode não estar pronta nas primeiras leituras; daí as tentativas. */
constexpr uint32_t ISO_MAX_TENTATIVAS_LEITURA = 10;

/*
 * Primary Volume Descriptor (ECMA-119, seção 8.4). Ocupa o setor
 * ISO_LBA_DESCRITOR_PRIMARIO e descreve o volume inteiro, inclusive a entrada
 * do diretório raiz.
 */
struct DescritorVolume {
    uint8_t identificador[8];
    uint8_t id_sistema[32];
    uint8_t id_volume[32];
    uint8_t nao_usado[8];
    uint8_t tam_volume[8];
    uint8_t conjunto_caracteres[32];
    uint8_t tam_conjunto_volumes[4];
    uint8_t num_seq_volume[4];
    uint8_t tam_bloco[4];
    uint8_t tam_tabela_caminhos[8];
    uint8_t loc_tabela_caminhos_le[4];
    uint8_t loc_opcional_tabela_caminhos_le[4];
    uint8_t loc_tabela_caminhos_be[4];
    uint8_t loc_opcional_tabela_caminhos_be[4];
    uint8_t entrada_diretorio_raiz[34];
    uint8_t id_conjunto_volumes[128];
    uint8_t id_editor[128];
    uint8_t id_preparador[128];
    uint8_t id_aplicacao[128];
    uint8_t arquivo_copyright[37];
    uint8_t arquivo_resumo[37];
    uint8_t arquivo_bibliografico[37];
    uint8_t data_criacao[17];
    uint8_t data_modificacao[17];
    uint8_t data_expiracao[17];
    uint8_t data_efetivacao[17];
    uint8_t versao_estrutura;
} __attribute__((packed));

/*
 * Registro da tabela de caminhos (ECMA-119, seção 9.4). O driver navega pelos
 * diretórios lendo os próprios extents, mas o tipo fica aqui para completar o
 * mapeamento do formato.
 */
struct EntradaTabelaCaminhos {
    uint8_t tam_nome;
    uint8_t tam_atributo_estendido;
    uint8_t lba_extensao[4];
    uint8_t num_diretorio_pai[2];
    uint8_t nome[1];
} __attribute__((packed));

/*
 * Registro de diretório (ECMA-119, seção 9.1). Tem tamanho variável:
 * tam_registro cobre o registro inteiro, e nome se estende por tam_nome bytes.
 * Um tam_registro igual a zero marca o fim dos registros dentro do setor.
 */
struct EntradaDiretorio {
    uint8_t tam_registro;
    uint8_t tam_atributo_estendido;
    uint8_t lba_extensao[8];
    uint8_t tam_dados[8];
    uint8_t data_gravacao[7];
    uint8_t flags;
    uint8_t tam_unidade_intercalada;
    uint8_t tam_intervalo_intercalado;
    uint8_t num_seq_volume[4];
    uint8_t tam_nome;
    uint8_t nome[1];
} __attribute__((packed));

/* Caminho absoluto no VFS, guardado por valor nas listas de trabalho. */
struct CaminhoArquivo {
    uint8_t valor[ISO_TAM_CAMINHO];
};

/*
 * Arquivo já mapeado no VFS. O driver indexa estes nós pelo descritor para
 * saber de onde buscar o conteúdo quando o cliente abrir o arquivo.
 */
struct No {
    uint32_t lba;
    uint32_t tam;
    DESCRITOR descritor;
    uint8_t* nome;
};

void iso9660_inicializar();
void iso9660_tratar_msg(uint8_t* msg);
void iso9660_montar();
void iso9660_recuperar_arquivo(uint8_t* caminho_vfs, uint32_t lba, uint32_t tam);

#endif
