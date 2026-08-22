#include "sistema.h"
#include "util.h"

int32_t abrir(uint8_t* caminho, char modo) {
    int32_t servidor = 0, descritor;

    descritor = _abrir(caminho, modo, &servidor);

    if (servidor != 0) {
        BlocoVfs b;              // criando bloco para o servidor do sistema de arquivos
        b.cod = VFS_BLOCO_ABRIR; // operação de abertura de arquivo
        b.pid = obter_pid();     // pid do processo atual para resposta
        b.descritor = descritor; // descritor do arquivo
        b.param1 = modo;
        memcpy(b.nome, caminho, strlen(caminho) + 1);

        // copiando mensagem com o bloco
        uint8_t msg[100];
        memcpy(msg, (uint8_t*)&b, sizeof(BlocoVfs));

        // enviando uma mensagem para o servidor do sistema de arquivos
        enviar_receber_msg(servidor, msg);

        // descritor = *(int *)msg;
        descritor = _abrir(caminho, modo, &servidor);
    }

    return descritor;
}

int32_t ler(DESCRITOR descritor, uint8_t* buffer, uint32_t tam) {
    return _ler(descritor, buffer, tam);
}

int32_t escrever(DESCRITOR descritor, uint8_t* buffer, uint32_t tam) {
    return _escrever(descritor, buffer, tam);
}

int32_t buscar(DESCRITOR descritor, uint32_t pos) {
    return _buscar(descritor, pos);
}

int32_t excluir(DESCRITOR descritor) {
    int32_t ret = _excluir(descritor);

    if (ret == VFS_ARQUIVO_EXTERNO) {
        BlocoVfs b;                // criando bloco para o servidor do sistema de arquivos
        b.cod = VFS_BLOCO_EXCLUIR; // operação de exclusão de arquivo
        b.pid = obter_pid();       // pid do processo atual para resposta
        b.descritor = descritor;   // descritor do arquivo

        // copiando mensagem com o bloco
        uint8_t msg[100];
        memcpy(msg, (uint8_t*)&b, sizeof(BlocoVfs));

        ArqInfoL info;
        _obter_info_arq(descritor, (uint8_t*)&info);

        // enviando uma mensagem para o servidor do sistema de arquivos
        enviar_receber_msg(info.porta_servidor, msg);

        // excluir
        ret = _excluir(descritor);
    }

    return ret;
}

int32_t fechar(DESCRITOR descritor) {
    int32_t ret = _fechar(descritor);

    if (ret == VFS_ARQUIVO_EXTERNO) {
        BlocoVfs b;               // criando bloco para o servidor do sistema de arquivos
        b.cod = VFS_BLOCO_FECHAR; // operacao de abertura de arquivo
        b.pid = obter_pid();      // pid do processo atual para resposta
        b.descritor = descritor;  // descritor do arquivo

        // copiando mensagem com o bloco
        uint8_t msg[100];
        memcpy(msg, (uint8_t*)&b, sizeof(BlocoVfs));

        ArqInfoL info;
        _obter_info_arq(descritor, (uint8_t*)&info);

        // enviando uma mensagem para o servidor do sistema de arquivos
        enviar_receber_msg(info.porta_servidor, msg);
    }

    return ret;
}

int32_t obter_info_arq(DESCRITOR descritor, uint8_t* dados) {
    return _obter_info_arq(descritor, dados);
}

int32_t adicionar_no(uint8_t* nome, uint32_t tamanho, DESCRITOR* novo_descritor,
                 int32_t porta_servidor) {
    return _adicionar_no(nome, tamanho, novo_descritor, porta_servidor);
}

int32_t montar_no(DESCRITOR novo_descritor) {
    return _montar_no(novo_descritor);
}

int32_t remover_no(DESCRITOR novo_descritor) {
    return _remover_no(novo_descritor);
}

// Processos
int32_t executar(uint8_t* caminho, uint32_t argc, uint8_t* args) {
    DESCRITOR desc, ret, pos;

    // abrindo aquivo
    desc = abrir(caminho, 'b');

    // verificando se o arquivo foi encontrado
    if (desc != VFS_ERR_ARQ_NAO_ENCONTRADO) {
        // obtendo posição final do caminho
        pos = strlen(caminho) - 1;

        // obtendo posição do começo do nome do arquivo
        while ((pos >= 0) && (caminho[pos] != '/')) {
            pos--;
        }

        // executando arquivo
        ret = _executar(&caminho[pos + 1], argc, args, desc);

        // fechando arquivo
        fechar(desc);

        // retornando ret
        return ret;
    } else {
        // retornando desc
        return desc;
    }
}

int32_t obter_pid(void) {
    return _obter_pid(0);
}

int32_t obter_pid(PID pid_thread) {
    return _obter_pid(pid_thread);
}

void sistema(char* comando, Bloco_Resposta* br) {
    Bloco_Shell bs;
    char caminho[50];
    char msg[100];
    PID pid = obter_pid();
    strcat(caminho, "/dev/info");
    strcat(caminho, itoa(pid, 10));

    int32_t arquivo = abrir(caminho, 'a');
    escrever(arquivo, comando, strlen(comando));
    fechar(arquivo);

    bs.pid = pid;
    memcpy(bs.arquivo, caminho, strlen(caminho) + 1);

    memcpy(msg, (char*)&bs, sizeof(Bloco_Shell));
    enviar_receber_msg(1001, msg);

    memcpy((char*)br, msg, sizeof(Bloco_Resposta));

    // return br;
}
