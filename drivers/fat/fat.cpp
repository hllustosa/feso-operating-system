#include "fat.h"
#include "sistema.h"
#include "util.h"
#include "lista.h"
#include "avl.h"
#include "io.h"
#include "ide.h"
#include "sistimer.h"

fat_BS bs;
fat_extBS_32_t ex;
fat_info_t fat_info;
entrada_diretorio_t dir_final;

char dados[TAM_CLUSTER];
char setor_boot[TAM_CLUSTER];
char buf[TAM_CLUSTER];

Lista<entrada_diretorio> diretorio_raiz;
uint16_t info_identificar[FAT_TAM_INFO_IDENTIFY];

uint32_t primeiro_setor_dados;
uint32_t primeiro_setor_fat;
uint32_t num_total_setores_dados;
uint32_t num_total_clusters;

Arvore<No> arquivos;
char data[FAT_TAM_BUFFER_DADOS];
No no;
uint8_t msg[FAT_TAM_MSG];

void fat_inicializar() {
    int32_t arq;

    escutar_porta(FAT_PORTA_MENSAGENS);
    carregar_fat32();

    adicionar_no(const_cast<char*>(FAT_PONTO_MONTAGEM), -1, &arq, FAT_PORTA_MENSAGENS);

    for (int32_t i = 0; i < diretorio_raiz.tamanho(); i++) {
        entrada_diretorio& arquivo = diretorio_raiz[i];

        char caminho[FAT_TAM_CAMINHO];
        memcpy(caminho, FAT_PREFIXO_MONTAGEM, strlen(FAT_PREFIXO_MONTAGEM) + 1);
        strcat(caminho, reinterpret_cast<char*>(arquivo.dir_nome));

        adicionar_no(caminho, arquivo.tam_arquivo, &arq, FAT_PORTA_MENSAGENS);

        No no_arq;
        no_arq.descritor = arq;
        no_arq.arq = &arquivo;
        no_arq.nome = reinterpret_cast<uint8_t*>(malloc(sizeof(char) * FAT_TAM_NOME_NO));
        memcpy(no_arq.nome, caminho, FAT_TAM_NOME_NO);
        arquivos.adicionar(no_arq.descritor, no_arq);
    }
}

void fat_tratar_solicitacoes(char* mensagem) {
    BlocoVfs* bloco = reinterpret_cast<BlocoVfs*>(mensagem);
    int32_t serv;
    int32_t desc;

    if (bloco->cod == VFS_BLOCO_ABRIR) {
        No& n = arquivos[bloco->descritor];

        if (&n != NULL) {
            montar_no(bloco->descritor);
            abrir_arquivo(reinterpret_cast<char*>(n.arq->dir_nome), bloco->nome);
            *reinterpret_cast<int32_t*>(mensagem) = bloco->descritor;
        } else if (bloco->param1 != 'D') {
            adicionar_no(bloco->nome, 0, &desc, FAT_PORTA_MENSAGENS);
            montar_no(desc);

            no.descritor = desc;
            no.nome = reinterpret_cast<uint8_t*>(malloc(sizeof(char) * FAT_TAM_NOME_NO));
            memcpy(no.nome, bloco->nome, strlen(bloco->nome) + 1);
            arquivos.adicionar(no.descritor, no);
        }

        enviar_msg_pid(bloco->pid, mensagem);
    } else if (bloco->cod == VFS_BLOCO_FECHAR) {
        No& n = arquivos[bloco->descritor];

        if (&n != NULL) {
            int32_t pos = static_cast<int32_t>(strlen(reinterpret_cast<char*>(n.nome))) - 1;
            while (n.nome[pos] != '/') {
                pos--;
            }
            pos++;

            salvar_arquivo(reinterpret_cast<char*>(&n.nome[pos]),
                           reinterpret_cast<char*>(n.nome));
            salvar_diretorio_raiz();
            montar_no(bloco->descritor);
        }

        enviar_msg_pid(bloco->pid, mensagem);
    } else if (bloco->cod == VFS_BLOCO_EXCLUIR) {
        No& n = arquivos[bloco->descritor];

        if (&n != NULL) {
            int32_t pos = static_cast<int32_t>(strlen(reinterpret_cast<char*>(n.nome))) - 1;
            while (n.nome[pos] != '/') {
                pos--;
            }
            pos++;

            apagar_arquivo(reinterpret_cast<char*>(&n.nome[pos]));
            remover_no(bloco->descritor);
            salvar_diretorio_raiz();
            enviar_msg_pid(bloco->pid, mensagem);
        }
    }
}

int32_t main(int32_t argc, char* args[]) {
    (void)argc;
    (void)args;
    fat_inicializar();

    while (TRUE) {
        receber_msg(msg, MSG_QLQR_PORTA);
        fat_tratar_solicitacoes(reinterpret_cast<char*>(msg));
    }
}

void fat_ler_setor(uint8_t* buffer, uint32_t setor_lba) {
    int32_t arq = abrir(const_cast<char*>(FAT_CAMINHO_TEMP), 'a');
    fechar(arq);

    ler_setor_ata(reinterpret_cast<uint8_t*>(const_cast<char*>(FAT_CAMINHO_TEMP)), setor_lba);

    arq = abrir(const_cast<char*>(FAT_CAMINHO_TEMP), 'A');
    ler(arq, buffer, TAM_CLUSTER);
    fechar(arq);
}

void fat_escrever_setor(uint8_t* buffer, uint32_t setor_lba) {
    int32_t arq = abrir(const_cast<char*>(FAT_CAMINHO_TEMP), 'a');
    escrever(arq, buffer, TAM_CLUSTER);
    fechar(arq);

    escrever_setor_ata(reinterpret_cast<uint8_t*>(const_cast<char*>(FAT_CAMINHO_TEMP)),
                       setor_lba);
}

void fat_identificar(uint8_t* buffer, uint32_t bus, uint32_t drive, uint32_t tipo) {
    int32_t arq = abrir(const_cast<char*>(FAT_CAMINHO_TEMP), 'a');
    fechar(arq);

    identificar(reinterpret_cast<uint8_t*>(const_cast<char*>(FAT_CAMINHO_TEMP)), bus, drive, tipo);

    arq = abrir(const_cast<char*>(FAT_CAMINHO_TEMP), 'A');
    ler(arq, buffer, TAM_CLUSTER);
    fechar(arq);
}

void abrir_arquivo(char* nome, char* nome_vfs) {
    uint32_t cluster_inicial = 0;
    uint32_t tamanho = 0;

    if (strlen(nome) > 0) {
        for (int32_t i = 0; i < diretorio_raiz.tamanho(); i++) {
            if (!strcmp(reinterpret_cast<const char*>(diretorio_raiz[i].dir_nome), nome)) {
                cluster_inicial = (diretorio_raiz[i].num_primeiro_clusterHI << 16) +
                                  diretorio_raiz[i].num_primeiro_clusterLO;
                tamanho = diretorio_raiz[i].tam_arquivo;
                break;
            }
        }
    } else {
        cluster_inicial = FAT_CLUSTER_RAIZ;
    }

    if (cluster_inicial == 0) {
        return;
    }

    uint32_t valor;
    uint32_t serv;

    fat_ler_setor(reinterpret_cast<uint8_t*>(dados), calcular_setor_absoluto(cluster_inicial));

    DESCRITOR descritor = _abrir(nome_vfs, 'a', &serv);

    if (tamanho >= TAM_CLUSTER || cluster_inicial == FAT_CLUSTER_RAIZ) {
        escrever(descritor, dados, TAM_CLUSTER);
        tamanho -= TAM_CLUSTER;
    } else {
        escrever(descritor, dados, tamanho);
        tamanho = 0;
    }

    acessar_fat(cluster_inicial, LER_ENTRADA, &valor);

    while (valor != EOC) {
        fat_ler_setor(reinterpret_cast<uint8_t*>(dados), calcular_setor_absoluto(valor));

        if (tamanho >= TAM_CLUSTER || cluster_inicial == FAT_CLUSTER_RAIZ) {
            escrever(descritor, dados, TAM_CLUSTER);
            tamanho -= TAM_CLUSTER;
        } else {
            escrever(descritor, dados, tamanho);
            tamanho = 0;
        }

        acessar_fat(valor, LER_ENTRADA, &valor);
    }

    _fechar(descritor);
}

void apagar_arquivo(char* nome) {
    uint32_t cluster_inicial = 0;

    if (strlen(nome) == 0) {
        cluster_inicial = FAT_CLUSTER_RAIZ;
    } else {
        for (int32_t i = 0; i < diretorio_raiz.tamanho(); i++) {
            if (!strcmp(reinterpret_cast<const char*>(diretorio_raiz[i].dir_nome), nome)) {
                cluster_inicial = (diretorio_raiz[i].num_primeiro_clusterHI << 16) +
                                  diretorio_raiz[i].num_primeiro_clusterLO;
                diretorio_raiz.remover(i);
                break;
            }
        }
    }

    if (cluster_inicial == 0) {
        return;
    }

    Lista<uint32_t> cadeia_cluster;
    uint32_t valor;
    uint32_t zero = 0;

    acessar_fat(cluster_inicial, LER_ENTRADA, &valor);
    cadeia_cluster.adicionar(cluster_inicial);
    fat_info.qtd_cluster_livres++;

    while (valor != EOC) {
        cadeia_cluster.adicionar(valor);
        acessar_fat(valor, LER_ENTRADA, &valor);
    }

    for (uint32_t i = 0; i < cadeia_cluster.tamanho(); i++) {
        acessar_fat(cadeia_cluster[i], ALTERAR_ENTRADA, &zero);
        fat_info.qtd_cluster_livres++;
    }

    cadeia_cluster.limpar();

    if (fat_info.prox_cluster_livre > cluster_inicial) {
        fat_info.prox_cluster_livre = cluster_inicial;
    }

    salvar_fatinfo();
}

uint32_t salvar_arquivo(char* nome, char* nome_vfs) {
    uint32_t cluster;
    uint32_t cluster_ini;
    uint32_t serv;
    uint32_t prim_cluster = 1;
    uint32_t ret;
    uint32_t tamanho_total = 0;
    uint32_t tamanho = 0;

    apagar_arquivo(nome);

    DESCRITOR descritor = _abrir(nome_vfs, 'A', &serv);

    InfoArquivo info;
    obter_info_arq(descritor, reinterpret_cast<char*>(&info));
    tamanho = info.tamanho;

    do {
        if (!prim_cluster) {
            int32_t prox_cluster = obter_prox_cluster_livre();
            acessar_fat(cluster, ALTERAR_ENTRADA, reinterpret_cast<uint32_t*>(&prox_cluster));
            cluster = prox_cluster;
        } else {
            prim_cluster = 0;
            cluster_ini = cluster = obter_prox_cluster_livre();
        }

        ret = ler(descritor, dados, TAM_CLUSTER);
        fat_escrever_setor(reinterpret_cast<uint8_t*>(dados), calcular_setor_absoluto(cluster));
        tamanho_total += TAM_CLUSTER;
    } while (ret != VFS_EOF);

    uint32_t eoc = EOC;
    acessar_fat(cluster, ALTERAR_ENTRADA, &eoc);

    _fechar(descritor);

    entrada_diretorio_t en;
    memcpy(en.dir_nome, reinterpret_cast<uint8_t*>(nome), strlen(nome) + 1);
    en.num_primeiro_clusterHI = static_cast<uint16_t>(cluster_ini >> 16);
    en.num_primeiro_clusterLO = static_cast<uint16_t>(cluster_ini & 0x0000FFFF);
    en.tam_arquivo = tamanho;

    fat_info.qtd_cluster_livres -= tamanho_total / TAM_CLUSTER;
    salvar_fatinfo();

    int32_t tam = static_cast<int32_t>(strlen(nome));
    if (tam == 0) {
        en.dir_atributos = ATR_VOLUME_ID;
    } else {
        en.dir_atributos = ATR_ARQUIVO;
        diretorio_raiz.adicionar(en);
    }

    return cluster_ini;
}
