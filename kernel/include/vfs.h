#ifndef _VFS
#define _VFS

#include "avl.h"
#include "lista.h"

// constantes do sistem de arquivos
const int32_t VFS_SUCESSO = 1;
const int32_t VFS_ARQUIVO_EXTERNO = -2;
const int32_t VFS_EOF = -2;
const int32_t VFS_POSICAO_INVALIDA = -5;
const int32_t VFS_ARQUIVO_FECHADO = -6;
const int32_t VFS_ARQUIVO_ABERTO = -7;
const int32_t VFS_DIR_NAO_ENCONTRADO = -8;
const int32_t VFS_SEM_PERMISSAO = -9;
const int32_t VFS_ERR_TAM_MAX_DIR = -10;
const int32_t VFS_ERR_ARQ_NAO_ENCONTRADO = -11;
const int32_t VFS_NOME_INVALIDO = -12;
const int32_t VFS_TENTATIVA_ESCREVER_PASTA = -13;

#define EOF -1
#define MAX_TAM_ARQ 15
#define TAM_BLOCO 512

/**
 * Estrutura que representa um bloco de um arquivo.
 */
struct Bloco {
    uint8_t dados[TAM_BLOCO]; /*!<Buffer contendo os dados do bloco. */
};

/**
 * Estrutura que representa um diretório no VFS.
 */
class Diretorio {
    static int32_t const MAX_ARQ =
        127; /*!<Constantes limitando o número máximo de arquivos em um diretório. */

  public:
    int32_t qtd_arquivos;       /*!<Quantidade de arquivos no diretório. */
    DESCRITOR arqs[127]; /*!<Vetor com os descritores dos arquivos. */

    /**
     * Adicionar um arquivo no diretórios.
     */
    int32_t adicionar_arquivo(DESCRITOR);

    /**
     * Remove arquivo do diretório.
     */
    int32_t remover_arquivo(DESCRITOR);

} __attribute__((packed));

/**
 * Estrutura que representa um arquivo no VFS.
 */
class Arquivo : public Recurso {
  public:
    uint8_t nome[MAX_TAM_ARQ]; /*!<Nome completo do arquivo. */
    uint32_t offset;             /*!<Posição em que o cursor se encontra dentro do arquivo. */
    uint32_t tamanho;            /*!<Tamanho do arquivo em bytes. */
    uint32_t tamanho_em_disco;   /*!<Tamanho do arquivo em bytes no  sistema de arquivos. */
    DESCRITOR pai;                /*!<Descritor do diretório no qual o arquivo se encontra. */
    uint32_t tipo;               /*!<Tipo do arquivo. */
    DESCRITOR descritor;          /*!<Número inteiro que serve como identificador do arquivo. */
    uint32_t porta_servidor;     /*!<Porta do servidor responsável por atualizar o arquivo. */
    uint32_t flags;              /*!<Flags com atributos do arquivo. */
    PID aberto_por;                  /*!<PID do processo que tem o arquivo aberto atualmente. */
    Lista<Bloco> clusters;           /*!<Lista de clusters em memória com os dados arquivo. */

    Arquivo() {
        id_dono = -1;
        mutex = 0;
        tamanho = 0;
        tamanho_em_disco = 0;
    }
};

/**
 * Estrutura utilizada para retornar os dados de um arquivo.
 */
struct ArqInfo {
    uint8_t nome[MAX_TAM_ARQ];
    uint32_t offset;
    uint32_t tamanho;
    uint32_t tamanho_em_disco;
    DESCRITOR pai;
    uint32_t tipo;
    DESCRITOR descritor;
    uint32_t porta_servidor;
    uint32_t flags;
    PID aberto_por;
    char enchimento[60];
} __attribute__((packed));

/**
 * Estrutura que representa um bloco no VFS.
 */
struct Bloco_Vfs {
    uint32_t cod;
    PID pid;
    DESCRITOR descritor;

} __attribute__((packed));

/**
 * Estrutura que representa um bloco no VFS.
 */
class Vfs : public Recurso {
    static const int32_t ARQ = 0; /*!<Constante indicando que o nó do VFS é um arquivo. */
    static const int32_t DIR = 1; /*!<Constante indicando que o nó do VFS é um diretório.. */
    static const int32_t MNT = 2; /*!<Constante indicando que o nó do VFS é um arquivo externo. */
    static const int32_t MNT_DIR =
        3; /*!<Constante indicando que o nó do VFS é um diretório externo.. */
    static const int32_t MNT_ABERTO =
        4; /*!<Constante indicando que o nó do VFS é um arquivo externo aberto. */

    Arquivo raiz; /*!<Descritor do diretório raiz. */
    Arvore<Arquivo>
        arquivos; /*!<Estrutura de dados que armazena as informações de todos os arquivos.. */
    DESCRITOR
        prox_descritor; /*!<O descritor é o número sequencial atribuído aos arquivos no momento de
                           sua criação. Sempre que um novo arquivo é criado, ele recebe o valor
                           dessa variável como descritor. Depois ela é incrementada em 1. */
    Bloco novo_bloco;

    uint32_t criar_arquivo(Arquivo, uint8_t*, char, DESCRITOR*);
    uint32_t _abrir(uint8_t*, char, DESCRITOR*, uint32_t*);
    uint32_t validar_nome(uint8_t*);

  public:
    /**
     * Método que inicializa os VFS e cria algumas pastas padrão no sistema, tais como: dev, usr,
     * temp.
     */
    void inicializar();

    /**
     * Recebe um descritor por parâmetro e retorna uma Arquivo com as informações do arquivo que
     * possuí aquele descritor.
     */
    Arquivo& obter_arquivo(DESCRITOR);

    /**
     * Recebe um descritor de um arquivo e retorna um ponteiro para uma estrutura da memória onde o
     * arquivo está armazenado de forma continua (não mais em clusters). Utilizado pela gerência de
     * processos para carregar arquivos executáveis.
     */
    uint8_t* obter_imagem(DESCRITOR);

    /**
     * Recebe uma string com o caminho do arquivo, o modo de abertura, e coloca na variável
     *descritor o número do descritor do arquivo.
     *
     *Os modos válidos são
     *	‘a’ – Cria o arquivo caso ele não exista. Se existir, todo seu conteúdo é apagado.
     *	‘A’ – Cria o arquivo caso ele não exista. Se existir é aberto para adição de dados e
     *leitura. ‘b’ – Verifica se o arquivo existe. Se não existir ele não é criado e a função
     *retorna a constante: VFS_ERR_ARQ_NAO_ENCONTRADO; ‘D’ – Abre um diretório para leitura. Caso o
     *diretório não exista, ele é criado. ‘d’ – Abre um diretório para leitura. Caso o diretório não
     *exista, retorna a cosntante : VFS_DIR_NAO_ENCONTRADO;
     */
    uint32_t abrir(uint8_t*, char, DESCRITOR*);

    /**
     * Sobrecarga do método anterior que recebe o ponteiro para armazenar o pid do servidor que é
     * responsável por manter o arquivo. Em caso de arquivos externos ao VFS.
     */
    uint32_t abrir(uint8_t*, char, DESCRITOR*, uint32_t*);

    /**
     * Escreve no arquivo identificado pelo descriptor, a quantidade de dados especificada pela
     * variável tamanho, contido na variável dados.
     */
    uint32_t escrever(DESCRITOR, uint8_t*, uint32_t);

    /**
     * Copia do arquivo identificado pelo descriptor, uma quantidade de bytes igual a especificada
     * na variável tamanho, na posição de memória especificada na variável dados.
     */
    uint32_t ler(DESCRITOR, uint8_t*, uint32_t);

    /**
     * Cada arquivo possuí em sua estrutura uma variável que indica em que posição do arquivo as
     * leituras e escritas devem ser realizadas. Sempre que uma leitura e escrita ocorre, esse valor
     * é automaticamente autlizado. Esse método altera o valor dessa posição no arquivo especificado
     * pela variável descritor.
     */
    uint32_t buscar(DESCRITOR, uint32_t);

    /**
     * Remove o arquivo especificado por descriptor do sistema de arquivos.
     */
    uint32_t excluir(DESCRITOR);

    /**
     * Fecha o arquivo especificado pelo descritor. Coloca a posição para leitura e escrita em zero.
     * E zera o pid referente ao processo que tem direito de leitura e escrita no arquivo.
     */
    uint32_t fechar(DESCRITOR);

    /**
     * Cria um novo nó externo no sistema de arquivos. Os nós externos são utilizados por sistemas
     * de arquivos externos para que toda vez que um arquivo seja aberto, fechado, excluído, os
     * servidores responsáveis possam tomar as medidas necessárias.
     */
    uint32_t adicionar_no(uint8_t*, int32_t, uint32_t, DESCRITOR*);

    /**
     * Altera o tipo do arquivo para um nó montando, permitindo que outros processos leiam e
     * escrevam nesse arquivo.
     */
    uint32_t montar_no(DESCRITOR);

    /**
     * Remove o nó do sistema de arquivos.
     */
    uint32_t remover_no(DESCRITOR);

    /**
     * Armazena na posição de memória especificada na variável dados, as informações contidas nas
     * estrutura do arquivo especificado na variável descritor.
     */
    uint32_t obter_info_arquivo(DESCRITOR, uint8_t*);
};

extern volatile Vfs vfs;

#endif
