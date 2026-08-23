#include "iso9660.h"
#include "sistema.h"
#include "util.h"
#include "lista.h"
#include "avl.h"
#include "io.h"
#include "ide.h"

DescritorVolume* disco_info;
uint8_t buffer_volume[ISO_TAM_SETOR];
uint8_t mensagem[ISO_TAM_MSG];

uint8_t caminho[ISO_TAM_CAMINHO];
uint8_t nome[ISO_TAM_NOME];

Lista<EntradaDiretorio> diretorios_expandir;
Lista<CaminhoArquivo> diretorios_expandir_caminho;
Arvore<No> mapa;

// auxiliares definidos no fim do arquivo
static uint8_t* como_bytes(const char* texto);
static bool midia_reconhecida();

int32_t main(int32_t argc, char* args[]) {
    (void)argc;
    (void)args;

    iso9660_inicializar();

    while (TRUE) {
        receber_msg(mensagem, MSG_QLQR_PORTA);
        iso9660_tratar_msg(mensagem);
    }
}

/*
 * Prepara os arquivos de apoio no VFS, lê o descritor primário da mídia e,
 * se o disco for reconhecido, publica o conteúdo em ISO_PONTO_MONTAGEM.
 */
void iso9660_inicializar() {
    DESCRITOR arq = abrir(como_bytes(ISO_CAMINHO_INFO), 'A');
    fechar(arq);

    adicionar_no(como_bytes(ISO_PONTO_MONTAGEM), ISO_TAM_NO_DIRETORIO, &arq, ISO_PORTA_MENSAGENS);

    uint32_t tentativas = 0;

    // a unidade pode não responder de imediato, então a leitura é repetida
    do {
        ler_setor_atapi(como_bytes(ISO_CAMINHO_INFO),
                        static_cast<int32_t>(ISO_LBA_DESCRITOR_PRIMARIO));

        arq = abrir(como_bytes(ISO_CAMINHO_INFO), 'A');
        ler(arq, buffer_volume, ISO_TAM_SETOR);
        fechar(arq);

        disco_info = reinterpret_cast<DescritorVolume*>(buffer_volume);

        tentativas++;
    } while (!midia_reconhecida() && tentativas <= ISO_MAX_TENTATIVAS_LEITURA);

    if (midia_reconhecida()) {
        escutar_porta(ISO_PORTA_MENSAGENS);
        iso9660_montar();
    }
}

/* Atende os pedidos que o VFS encaminha para os arquivos montados da mídia. */
void iso9660_tratar_msg(uint8_t* msg) {
    BlocoVfs* bloco = reinterpret_cast<BlocoVfs*>(msg);

    if (bloco->cod == VFS_BLOCO_ABRIR) {
        No& no = mapa[bloco->descritor];

        if (&no != NULL) {
            montar_no(bloco->descritor);

            // o conteúdo só é copiado da mídia quando o cliente abre o arquivo
            iso9660_recuperar_arquivo(bloco->nome, no.lba, no.tam);

            *reinterpret_cast<DESCRITOR*>(msg) = bloco->descritor;
        }

        enviar_msg_pid(bloco->pid, msg);
    } else if (bloco->cod == VFS_BLOCO_FECHAR) {
        // montar um nó já montado o devolve ao estado original
        montar_no(bloco->descritor);
        enviar_msg_pid(bloco->pid, msg);
    } else if (bloco->cod == VFS_BLOCO_EXCLUIR) {
        enviar_msg_pid(bloco->pid, msg);
    }
}

/*
 * Percorre a árvore de diretórios da mídia em largura, criando um nó no VFS
 * para cada entrada encontrada. As duas listas caminham juntas: uma guarda o
 * registro do diretório a expandir e a outra o caminho já montado do pai.
 */
void iso9660_montar() {
    CaminhoArquivo caminho_montado;

    // a entrada do diretório raiz vem embutida no descritor primário
    EntradaDiretorio* raiz =
        reinterpret_cast<EntradaDiretorio*>(disco_info->entrada_diretorio_raiz);

    diretorios_expandir.adicionar(*raiz);

    memcpy(caminho_montado.valor, como_bytes(ISO_PONTO_MONTAGEM), strlen(ISO_PONTO_MONTAGEM) + 1);
    diretorios_expandir_caminho.adicionar(caminho_montado);

    while (diretorios_expandir.tamanho() > 0) {
        EntradaDiretorio diretorio = diretorios_expandir[0];

        // campos both-endian: a metade little-endian vem primeiro
        uint32_t lba = *reinterpret_cast<uint32_t*>(diretorio.lba_extensao);
        uint32_t tam_dir = *reinterpret_cast<uint32_t*>(diretorio.tam_dados);

        iso9660_recuperar_arquivo(como_bytes(ISO_CAMINHO_TEMP), lba, tam_dir);

        uint8_t* dados_diretorio = reinterpret_cast<uint8_t*>(malloc(tam_dir));

        DESCRITOR temporario = abrir(como_bytes(ISO_CAMINHO_TEMP), 'A');
        ler(temporario, dados_diretorio, tam_dir);
        fechar(temporario);

        uint32_t qtd_setores_dir = tam_dir / ISO_TAM_SETOR;

        for (uint32_t setor_atual = 0; setor_atual < qtd_setores_dir; setor_atual++) {
            uint32_t pos = ISO_TAM_SETOR * setor_atual;

            // o primeiro byte de cada registro é o tamanho do próprio registro;
            // valor zero indica que o setor não tem mais entradas
            while (reinterpret_cast<EntradaDiretorio*>(&dados_diretorio[pos])->tam_registro > 0) {
                EntradaDiretorio* entrada =
                    reinterpret_cast<EntradaDiretorio*>(&dados_diretorio[pos]);

                memset(nome, '\0', ISO_TAM_NOME);

                // o nome termina no separador de versão, quando ele existe
                for (uint8_t i = 0; i < entrada->tam_nome; i++) {
                    if (entrada->nome[i] != ISO_SEPARADOR_VERSAO) {
                        nome[i] = entrada->nome[i];
                    } else {
                        nome[i] = '\0';
                    }
                }

                nome[entrada->tam_nome] = '\0';

                // caminho no VFS = caminho do pai + separador + nome da entrada
                memcpy(caminho, diretorios_expandir_caminho[0].valor, ISO_TAM_CAMINHO);
                strcat(reinterpret_cast<char*>(caminho), const_cast<char*>(ISO_SEPARADOR_CAMINHO));
                strcat(reinterpret_cast<char*>(caminho), reinterpret_cast<char*>(nome));

                // "." e ".." têm nome de um byte só e não entram no VFS
                if (entrada->tam_nome > 1) {
                    if (entrada->flags & ISO_FLAG_DIRETORIO) {
                        // enfileira o subdiretório junto com o caminho dele
                        diretorios_expandir.adicionar(*entrada);

                        memcpy(caminho_montado.valor, caminho, ISO_TAM_CAMINHO);
                        diretorios_expandir_caminho.adicionar(caminho_montado);

                        DESCRITOR nova_pasta;
                        adicionar_no(caminho, ISO_TAM_NO_DIRETORIO, &nova_pasta,
                                     ISO_PORTA_MENSAGENS);
                    } else {
                        No no;
                        DESCRITOR novo_descritor;

                        // guarda onde achar o conteúdo quando o arquivo for aberto
                        no.lba = *reinterpret_cast<uint32_t*>(entrada->lba_extensao);
                        no.tam = *reinterpret_cast<uint32_t*>(entrada->tam_dados);

                        no.nome = reinterpret_cast<uint8_t*>(malloc(ISO_TAM_CAMINHO));
                        memcpy(no.nome, caminho, ISO_TAM_CAMINHO);

                        adicionar_no(caminho, no.tam, &novo_descritor, ISO_PORTA_MENSAGENS);

                        no.descritor = novo_descritor;
                        mapa.adicionar(novo_descritor, no);
                    }
                }

                pos += dados_diretorio[pos];
            }
        }

        diretorios_expandir.remover(0);
        diretorios_expandir_caminho.remover(0);

        free(dados_diretorio);
    }
}

/*
 * Copia tam bytes a partir do setor lba da mídia para um arquivo do VFS.
 * O arquivo é criado (ou truncado) antes da transferência; o driver de IDE
 * anexa cada setor lido ao final dele.
 */
void iso9660_recuperar_arquivo(uint8_t* caminho_vfs, uint32_t lba, uint32_t tam) {
    uint32_t servidor;

    DESCRITOR arquivo = _abrir(caminho_vfs, 'a', &servidor);
    _fechar(arquivo);

    // a leitura é feita em setores inteiros, então o total é arredondado
    uint32_t qtd_setores = (tam + ISO_TAM_SETOR - (tam % ISO_TAM_SETOR)) / ISO_TAM_SETOR;

    for (uint32_t setor = 0; setor < qtd_setores; setor++) {
        ler_setor_atapi(caminho_vfs, static_cast<int32_t>(lba + setor));
    }
}

/* Converte um caminho literal para o uint8_t* que as chamadas do VFS esperam. */
static uint8_t* como_bytes(const char* texto) {
    return reinterpret_cast<uint8_t*>(const_cast<char*>(texto));
}

/* Confere a assinatura do descritor primário lido em buffer_volume. */
static bool midia_reconhecida() {
    return disco_info->identificador[0] == ISO_TIPO_DESCRITOR_PRIMARIO &&
           disco_info->identificador[1] == ISO_ID_PADRAO_PRIMEIRA_LETRA;
}
