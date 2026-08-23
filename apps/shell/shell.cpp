#include "shell.hpp"
#include "util.h"
#include "io.h"
#include "sistema.h"

// Diretório de trabalho e última linha digitada, já separada em pedaços.
char pasta_atual[TAM_CAMINHO] = "/\0";
char comando_analisado[QTD_PARAM][TAM_PARAM];

static const char* const lista_comandos[] = {
    "exec",     "novo", "nova_pasta", "listar", "remover", "copiar", "ir",       "voltar",
    "renomear", "proc", "portas",     "mem",    "ajuda",   "limpar", "finalizar"};

static const char* const conteudo_ajuda[] = {
    "exec          \"nome do arquivo\" [param1] [param2] .. [param10] \n",
    "novo          \"nome do arquivo\"\n",
    "nova_pasta    \"nome da pasta\" \n",
    "listar\n",
    "remover       \"nome do arquivo\\pasta\" \n",
    "copiar        \"arquivo de origem\" \"arquivo de destino\" \n",
    "ir            \"pasta\" \n",
    "voltar        \n",
    "renomear      \"arquivo de origem\" \"arquivo de destino\" \n",
    "proc          \n",
    "portas        \n",
    "mem           \n",
    "limpar        \n",
    "finalizar     \"pid\" \n"};

/*
 * Listagem detalhada (tamanho do arquivo e marca de diretório) desativada: o
 * cálculo do tamanho ainda está em depuração. Enquanto isso "listar" mostra
 * apenas os nomes.
 */
constexpr bool LISTAGEM_DETALHADA = false;

// Junta pasta_atual ao nome recebido, a menos que ele já seja um caminho absoluto.
static void montar_caminho(char* destino, char* nome);

// Prepara o caminho de /dev/info_kernel deste processo e pede a informação ao kernel.
static DESCRITOR abrir_info_kernel(char* caminho, int32_t codigo);

int32_t main(int32_t argc, char* args[]) {
    char comando[TAM_LINHA];

    while (true) {
        memset(comando, '\0', TAM_LINHA);
        printf("%s>", pasta_atual);
        scanf("%s", comando);

        if (comando[0] == '\0') {
            continue;
        }

        analisar_comando(comando);
        executar_comando(comando_analisado);
        memset(comando, '\0', TAM_LINHA);

        for (int32_t i = 0; i < QTD_PARAM; i++) {
            memset(comando_analisado[i], '\0', TAM_PARAM);
        }
    }
}

// Separa a linha digitada nos espaços em branco, preenchendo comando_analisado.
void analisar_comando(char* comando) {
    int32_t pos = 0;
    char* pedaco = strtok(comando, " ");

    for (int32_t i = 0; i < QTD_PARAM; i++) {
        memset(comando_analisado[i], '\0', TAM_PARAM);
    }

    // pedaços além de QTD_PARAM são descartados: não cabem em comando_analisado
    while ((pedaco != NULL) && (pos < QTD_PARAM)) {
        memcpy(comando_analisado[pos++], pedaco, strlen(pedaco));
        pedaco = strtok(NULL, " ");
    }
}

void executar_comando(char cmd[QTD_PARAM][TAM_PARAM]) {
    CodigoComando codigo = CodigoComando::DESCONHECIDO;

    for (int32_t i = 0; i < QTD_COMANDOS; i++) {
        if (!strcmp(cmd[0], lista_comandos[i])) {
            codigo = static_cast<CodigoComando>(i);
            break;
        }
    }

    switch (codigo) {
    case CodigoComando::EXEC:
        exec(cmd);
        break;
    case CodigoComando::NOVO:
        novo(cmd);
        break;
    case CodigoComando::NOVA_PASTA:
        nova_pasta(cmd);
        break;
    case CodigoComando::LISTAR:
        listar(cmd);
        break;
    case CodigoComando::REMOVER:
        remover(cmd);
        break;
    case CodigoComando::COPIAR:
        copiar(cmd);
        break;
    case CodigoComando::IR:
        ir(cmd);
        break;
    case CodigoComando::VOLTAR:
        voltar(cmd);
        break;
    case CodigoComando::RENOMEAR:
        renomear(cmd);
        break;
    case CodigoComando::PROC:
        proc(cmd);
        break;
    case CodigoComando::PORTAS:
        portas(cmd);
        break;
    case CodigoComando::MEM:
        mem(cmd);
        break;
    case CodigoComando::AJUDA:
        ajuda(cmd);
        break;
    case CodigoComando::LIMPAR:
        limpar(cmd);
        break;
    case CodigoComando::FINALIZAR:
        finalizar(cmd);
        break;
    default:
        printf("Comando %s nao reconhecido. Digite \"ajuda\" para ver a lista de comandos\n",
               cmd[0]);
    }
}

//--------------------------------------------------------------------------------------------------------
/* Comandos */

// Carrega e executa o arquivo indicado, repassando os demais parâmetros a ele.
void exec(char cmd[QTD_PARAM][TAM_PARAM]) {
    char comando[TAM_NOME_EXECUTAVEL];
    char param[TAM_PARAMETROS];
    int32_t argc = 0;

    memset(comando, '\0', TAM_NOME_EXECUTAVEL);
    memset(param, '\0', TAM_PARAMETROS);

    // caminho que não começa com '/' é relativo ao diretório atual
    if (cmd[1][0] != '/') {
        strcat(comando, pasta_atual);
    }

    strcat(comando, cmd[1]);

    // os parâmetros seguem para o processo novo em uma única string
    for (int32_t i = 2; i < QTD_PARAM; i++) {
        if (cmd[i][0] == '\0') {
            break;
        }

        strcat(param, cmd[i]);
        strcat(param, " ");
        argc++;
    }

    int32_t ret = executar(comando, argc, param);

    if (ret != PROC_SUCESSO) {
        switch (ret) {
        case VFS_ERR_ARQ_NAO_ENCONTRADO:
            printf("Arquivo %s nao encontrado!\n", comando);
            break;
        case PROC_FORMATO_INVALIDO:
            printf("Arquivo invalido!\n");
            break;
        case PROC_SEM_MEMORIA:
            printf("Memoria insuficiente para completar a operacao!\n");
            break;
        }
    }
}

void novo(char cmd[QTD_PARAM][TAM_PARAM]) {
    char path[TAM_CAMINHO];
    montar_caminho(path, cmd[1]);

    DESCRITOR descritor = abrir(path, VFS_MODO_ABRIR_EXISTENTE);

    // só criar o arquivo se ele ainda não existir
    if (descritor < 0) {
        descritor = abrir(path, VFS_MODO_CRIAR);

        switch (descritor) {
        case VFS_ERR_ARQ_NAO_ENCONTRADO:
            printf("Diretorio inexistente!\n");
            break;
        case VFS_DIR_NAO_ENCONTRADO:
            printf("Diretorio inexistente!\n");
            break;
        case VFS_SEM_PERMISSAO:
            printf("Arquivo esta sendo utilizado!\n");
            break;
        case VFS_ERR_TAM_MAX_DIR:
            printf("O diretorio atual nao comporta mais arquivos!\n");
            break;
        case VFS_NOME_INVALIDO:
            printf("Nome selecionado e invalido!\n");
            break;
        case VFS_ARQUIVO_EXTERNO:
            printf("Nao foi possivel criar o arquivo!\n");
            break;
        default:
            printf("Arquivo criado com sucesso!\n");
            break;
        }

        fechar(descritor);
    } else {
        printf("O arquivo %s ja existe!\n", path);
    }
}

void nova_pasta(char cmd[QTD_PARAM][TAM_PARAM]) {
    char path[TAM_CAMINHO];
    montar_caminho(path, cmd[1]);

    DESCRITOR descritor = abrir(path, VFS_MODO_DIRETORIO);

    if (descritor < 0) {
        descritor = abrir(path, VFS_MODO_CRIAR_DIRETORIO);
        fechar(descritor);

        switch (descritor) {
        case VFS_DIR_NAO_ENCONTRADO:
            printf("Diretorio inexistente!\n");
            break;
        case VFS_ERR_TAM_MAX_DIR:
            printf("O diretorio atual nao comporta mais arquivos!\n");
            break;
        case VFS_NOME_INVALIDO:
            printf("Nome selecionado e invalido!\n");
            break;
        case VFS_ARQUIVO_EXTERNO:
            printf("Nao foi possivel criar o diretorio!\n");
            break;
        default:
            printf("Diretorio criado com sucesso!\n");
            break;
        }
    } else {
        printf("O diretorio %s ja existe!\n", path);
    }
}

/*
 * Lista o diretório pedido, ou o atual se nenhum for informado. A leitura do
 * diretório devolve a quantidade de entradas seguida dos descritores.
 */
void listar(char cmd[QTD_PARAM][TAM_PARAM]) {
    char path[TAM_CAMINHO];
    char dados[TAM_BLOCO_DISCO];
    char espaco[COLUNA_TAMANHO_ARQUIVO + 1];

    if (strlen(cmd[1]) == 0) {
        memset(path, '\0', TAM_CAMINHO);
        strcat(path, pasta_atual);
    } else {
        montar_caminho(path, cmd[1]);
    }

    DESCRITOR pasta = abrir(path, VFS_MODO_DIRETORIO);

    if (pasta <= 0) {
        printf("O diretorio %s nao foi encontrado!\n", path);
        return;
    }

    ler(pasta, dados, TAM_BLOCO_DISCO);
    int32_t* descritores = (int32_t*)dados;

    for (int32_t i = 1; i <= descritores[0]; i++) {
        InfoArquivo info;
        obter_info_arq(descritores[i], (char*)&info);

        printf("%s %d\n", info.nome, descritores[0]);

        if (!LISTAGEM_DETALHADA) {
            continue;
        }

        // alinha o tamanho numa coluna fixa, à direita do nome
        int32_t pos = 0;
        for (int32_t coluna = strlen(info.nome); coluna < COLUNA_TAMANHO_ARQUIVO; coluna++) {
            espaco[pos++] = ' ';
        }

        espaco[pos] = '\0';
        printf("%s", espaco);

        if ((info.tipo == VFS_DIR) || (info.tipo == VFS_MNT_DIR)) {
            printf(" DIR1\n");
        } else {
            // arquivo recém-criado só tem tamanho reservado em disco
            uint32_t tamanho = (info.tamanho == 0) ? info.tamanho_em_disco : info.tamanho;

            if (tamanho < BYTES_POR_KB) {
                printf(" TAM %d byte(s)\n", tamanho);
            } else {
                printf(" TAM %d kb\n", tamanho / BYTES_POR_KB);
            }
        }
    }

    printf("\n");
    fechar(pasta);
}

void remover(char cmd[QTD_PARAM][TAM_PARAM]) {
    char path[TAM_CAMINHO];
    montar_caminho(path, cmd[1]);

    DESCRITOR arquivo = abrir(path, VFS_MODO_ABRIR_EXISTENTE);
    DESCRITOR diretorio = abrir(path, VFS_MODO_DIRETORIO);

    if ((arquivo < 0) && (diretorio < 0)) {
        switch (arquivo) {
        case VFS_DIR_NAO_ENCONTRADO:
            printf("Diretorio inexistente!\n");
            break;
        case VFS_ERR_ARQ_NAO_ENCONTRADO:
            printf("Arquivo nao encontrado!\n");
            break;
        case VFS_ARQUIVO_EXTERNO:
            printf("Nao foi excluir o arquivo ou diretorio!\n");
            break;
        }

        return;
    }

    int32_t ret = (arquivo > 0) ? excluir(arquivo) : excluir(diretorio);

    if (ret == VFS_ARQUIVO_EXTERNO) {
        printf("Nao foi possivel excluir o arquivo!\n");
    }
}

// Copia origem (cmd[1]) para destino (cmd[2]), bloco a bloco.
ResultadoCopia copiar(char cmd[QTD_PARAM][TAM_PARAM]) {
    char path_origem[TAM_CAMINHO];
    char path_destino[TAM_CAMINHO];
    char bloco[TAM_BLOCO_DISCO];

    montar_caminho(path_origem, cmd[1]);
    montar_caminho(path_destino, cmd[2]);

    DESCRITOR origem = abrir(path_origem, VFS_MODO_ABRIR_EXISTENTE);

    // um descritor válido cai no default dos switches abaixo
    bool falhou = true;
    switch (origem) {
    case VFS_DIR_NAO_ENCONTRADO:
        printf("Diretorio inexistente!\n");
        break;
    case VFS_ERR_ARQ_NAO_ENCONTRADO:
        printf("Arquivo %s inexistente!\n", path_origem);
        break;
    case VFS_SEM_PERMISSAO:
        printf("Arquivo esta sendo utilizado!\n");
        break;
    default:
        falhou = false;
    }

    if (falhou) {
        return ResultadoCopia::FALHA;
    }

    DESCRITOR destino = abrir(path_destino, VFS_MODO_CRIAR);

    falhou = true;
    switch (destino) {
    case VFS_DIR_NAO_ENCONTRADO:
        printf("Diretorio inexistente!\n");
        break;
    case VFS_ERR_ARQ_NAO_ENCONTRADO:
        printf("Arquivo %s inexistente!\n", path_origem);
        break;
    case VFS_SEM_PERMISSAO:
        printf("Arquivo esta sendo utilizado!\n");
        break;
    case VFS_ERR_TAM_MAX_DIR:
        printf("O diretorio atual nao comporta mais arquivos!\n");
        break;
    case VFS_NOME_INVALIDO:
        printf("Nome selecionado e invalido!\n");
        break;
    default:
        falhou = false;
    }

    if (falhou) {
        fechar(origem);
        return ResultadoCopia::FALHA;
    }

    InfoArquivo info;
    obter_info_arq(origem, (char*)&info);

    int32_t ret;
    do {
        ret = ler(origem, bloco, TAM_BLOCO_DISCO);

        if (info.tamanho >= TAM_BLOCO_DISCO) {
            escrever(destino, bloco, TAM_BLOCO_DISCO);
        } else {
            escrever(destino, bloco, info.tamanho);
        }

        info.tamanho -= TAM_BLOCO_DISCO;

    } while (ret != VFS_EOF);

    fechar(origem);
    fechar(destino);

    return ResultadoCopia::SUCESSO;
}

// Entra no diretório informado.
void ir(char cmd[QTD_PARAM][TAM_PARAM]) {
    char path[TAM_CAMINHO];
    montar_caminho(path, cmd[1]);

    int32_t ret = abrir(path, VFS_MODO_DIRETORIO);

    if (ret == VFS_DIR_NAO_ENCONTRADO) {
        printf("O diretorio %s nao foi encontrado!\n", path);
        return;
    }

    if (cmd[1][0] == '\0') {
        return;
    }

    memcpy(pasta_atual, path, strlen(path) + 1);

    // a raiz já termina em '/'
    if (strcmp(DIRETORIO_RAIZ, cmd[1])) {
        strcat(pasta_atual, "/");
    }
}

// Sobe um nível: apaga o último trecho do caminho atual.
void voltar(char cmd[QTD_PARAM][TAM_PARAM]) {
    int32_t tam = strlen(pasta_atual);

    if (tam <= 1) {
        return;
    }

    int32_t pos = tam - 1;
    int32_t qtd_barras = 0;

    while (qtd_barras < 2) {
        if (pasta_atual[pos] == '/') {
            qtd_barras++;
        }

        if (qtd_barras < 2) {
            pasta_atual[pos] = '\0';
        }

        pos--;
    }
}

// Renomear é copiar para o novo nome e apagar o original.
void renomear(char cmd[QTD_PARAM][TAM_PARAM]) {
    if (copiar(cmd) == ResultadoCopia::SUCESSO) {
        remover(cmd);
    }
}

// Mostra os processos vivos, com quantidade de threads e memória ocupada.
void proc(char cmd[QTD_PARAM][TAM_PARAM]) {
    char path[TAM_CAMINHO];
    DESCRITOR desc = abrir_info_kernel(path, INFO_PROCESSOS);

    InfoProcesso p;
    int32_t ret;

    printf("PID  NOME                                 THREADS  ESPACO OCUPADO\n");
    printf("---------------------------------------------------------------\n");
    do {
        ret = ler(desc, (char*)&p, sizeof(InfoProcesso));
        printf("%d    %s %d      %d kb\n", p.pid, p.nome, p.threads, p.tamanho);

    } while (ret != VFS_EOF);

    fechar(desc);
    printf("\n");
}

// Mostra as portas de mensagem em uso e o processo dono de cada uma.
void portas(char cmd[QTD_PARAM][TAM_PARAM]) {
    char path[TAM_CAMINHO];
    DESCRITOR desc = abrir_info_kernel(path, INFO_MENSAGENS);

    int32_t ret;

    printf("PID   PORTA\n");
    printf("-----------------\n");
    do {
        InfoPorta p;
        ret = ler(desc, (char*)&p, sizeof(InfoPorta));
        printf("%d     %d\n", p.pid, p.porta);

    } while (ret != VFS_EOF);

    fechar(desc);
    printf("\n");
}

// Mostra o resumo de memória que o kernel publica em texto.
void mem(char cmd[QTD_PARAM][TAM_PARAM]) {
    char path[TAM_CAMINHO];
    char linha[TAM_LINHA_INFO];
    DESCRITOR desc = abrir_info_kernel(path, INFO_MEMORIA);

    int32_t ret;
    do {
        ret = ler(desc, linha, TAM_LINHA_INFO);
        printf("%s", linha);

    } while (ret != VFS_EOF);

    fechar(desc);
    printf("\n");
}

void ajuda(char cmd[QTD_PARAM][TAM_PARAM]) {
    printf("\n");
    for (int32_t i = 0; i < QTD_LINHAS_AJUDA; i++) {
        printf("%s", conteudo_ajuda[i]);
    }
    printf("\n");
}

void limpar(char cmd[QTD_PARAM][TAM_PARAM]) {
    cls();
}

void finalizar(char cmd[QTD_PARAM][TAM_PARAM]) {
    PID pid = static_cast<PID>(atoi(cmd[1]));
    finalizar_proceso(pid);
}

//--------------------------------------------------------------------------------------------------------
/* Auxiliares */

static void montar_caminho(char* destino, char* nome) {
    memset(destino, '\0', TAM_CAMINHO);

    // caminho que não começa com '/' é relativo ao diretório atual
    if (nome[0] != '/') {
        strcat(destino, pasta_atual);
    }

    strcat(destino, nome);
}

/*
 * Cada processo lê a informação do kernel em um arquivo próprio, cujo nome
 * termina com o PID de quem pediu.
 */
static DESCRITOR abrir_info_kernel(char* caminho, int32_t codigo) {
    memset(caminho, '\0', TAM_CAMINHO);
    memcpy(caminho, CAMINHO_INFO_KERNEL, strlen(CAMINHO_INFO_KERNEL) + 1);
    strcat(caminho, itoa(obter_pid(), BASE_DECIMAL));

    printf("\n");
    obter_info_kernel(caminho, codigo);

    return abrir(caminho, VFS_MODO_ABRIR_OU_CRIAR);
}
