#include "sistema.h"
#include "util.h"
#include "avl.h"
#include "lista.h"
#include "console.hpp"
#include "teclado.h"
#include "video.h"

// clientes conhecidos, indexados pelo PID
Arvore<Cliente> clientes;

// fila de espera pelo foreground e PID de quem está na tela
Lista<PID> fila_clientes;
PID pid_foreground = 0;

// solicitações recebidas e ainda não atendidas
Lista<BlocoConsole> solicitacoes;

/*
 * Servidor do console: escuta a IRQ do teclado, os eventos do kernel e as
 * solicitações dos clientes, atendendo uma por vez.
 */
int32_t main(int32_t argc, char* args[]) {
    // declarando mensagem
    uint8_t mensagem[TAM_MSG_IPC];

    // escutar a IRQ do teclado
    escutar_porta(CONSOLE_IRQ_TECLADO);

    // escutar evento do kernel
    escutar_porta(KERNEL_PORTA_PROC_DESTRUIDO);

    // escutar a porta de comunicação com clientes
    escutar_porta(CONSOLE_PORTA_SERVIDOR);

    // inicializando vídeo
    vid_inicializar();

    // incializar teclado
    tec_inicializar();

    // laço de repetição infinito do servidor
    while (TRUE) {
        // aguardando mensagem do cliente e/ou IRQ
        int32_t tipo = receber_msg(mensagem, MSG_QLQR_PORTA);

        // caso o conteúdo da mensagem seja IRQ
        if (tipo == MSG_IRQ) {
            // tratando pressionamento
            int32_t alterar_foreground = tec_tratar_pressionamento();

            // verificando solicitação de alteração de processo
            if (alterar_foreground) {
                alterar_processo_foreground();
            }
        } else if (tipo == MSG_EVT) {
            remover_cliente(mensagem);
        } else {
            adicionar_solicitacao(mensagem, tipo);
        }

        // tratar solicitações pendentes caso existam
        tratar_solicitacao();
    }
}

/*
 * Atende as solicitações pendentes. As de teclado e de cursor só podem rodar
 * para o cliente em foreground; as demais são atendidas no buffer duplo,
 * mesmo que o cliente esteja em background.
 */
void tratar_solicitacao() {
    int32_t solicitacao_executavel = 1, i;

    // enquanto houver solicitações a atender
    while (solicitacao_executavel) {
        BlocoConsole b;
        solicitacao_executavel = 0;

        // varrendo todas as solicitações
        for (i = 0; i < solicitacoes.tamanho(); i++) {
            b = solicitacoes[i];
            if (b.pid == pid_foreground ||
                (b.codigo != LER_TECLAS && b.codigo != ALTERAR_CONF_TECLADO &&
                 b.codigo != HABILITAR_CURSOR)) {
                // solicitação do processo em foreground encontrada
                solicitacao_executavel = 1;
                break;
            }
        }

        // caso uma solicitação executável tenha sido encontrada
        if (solicitacao_executavel) {
            StatusVideo status;
            Cliente& cliente = clientes[b.pid];

            if (b.pid != pid_foreground) {
                vid_mudar_para_background(&status, cliente.status);
            }

            // decidindo tipo de solicitacao
            switch (b.codigo) {
            case IMPRIMIR:
                vid_atender_solicitacao(b.codigo, b.out, b.param1, b.param2, b.tam);
                break;
            case ALTERAR_POS:
                vid_atender_solicitacao(b.codigo, b.out, b.param1, b.param2, b.tam);
                break;
            case LER_TECLAS:
                tec_atender_solicitacao(cliente.tec_status->tec_pid_foreground, clientes[b.pid].in);
                break;
            case ALTERAR_CONF_TECLADO:
                tec_alterar_estado(cliente.tec_status->tec_pid_foreground, b.param1, b.param2);
                break;
            case CONFIG_COR:
                vid_atender_solicitacao(b.codigo, b.out, b.param1, b.param2, b.tam);
                break;
            case HABILITAR_CURSOR:
                vid_atender_solicitacao(b.codigo, b.out, b.param1, b.param2, b.tam);
                break;
            case LIMPAR_TELA:
                vid_atender_solicitacao(b.codigo, b.out, b.param1, b.param2, b.tam);
                break;
            case LER_VIDEO_MEM:
                vid_atender_solicitacao(b.codigo, b.out, b.param1, b.param2, b.tam);
                break;
            case ESC_VIDEO_MEM:
                vid_atender_solicitacao(b.codigo, b.out, b.param1, b.param2, b.tam);
                break;
            }

            if (b.pid != pid_foreground) {
                vid_mudar_para_foreground(&status, cliente.status);
            }

            // removendo solicitação da lista
            solicitacoes.remover(i);
        }
    }
}

/*
 * Enfileira uma solicitação recebida na porta do servidor. Se o emissor ainda
 * não é conhecido, cria o registro do cliente, o arquivo de backup do terminal
 * dele e o coloca em foreground.
 */
void adicionar_solicitacao(char* msg, int32_t id_msg) {
    BlocoConsole* dados = (BlocoConsole*)msg;

    /*
     * Verificando se o pid no bloco de dados é igual ao emissor da mensagem
     * informado pelo sistema operacional.
     */
    if (dados->pid != id_msg) {
        // caso não seja, verificar se é o caso de duas threads de um mesmo processo
        dados->pid = obter_pid(id_msg) == dados->pid ? dados->pid : id_msg;
    }

    Cliente& c = clientes[dados->pid];

    // caso o cliente ainda não exista, criar
    if (&c == NULL) {
        Cliente novo_cli;

        novo_cli.pid = dados->pid;
        novo_cli.atualizado = 1;
        novo_cli.ativo = 1;

        // configurando dados do video
        novo_cli.status = (StatusVideo*)malloc(sizeof(StatusVideo));
        novo_cli.status->vid_pid_foreground = id_msg;

        novo_cli.status->atributo = VID_COLOR_BRANCO;
        novo_cli.status->cursor_habilitado = 0;
        novo_cli.status->mover_cursor_auto = 1;
        novo_cli.status->csr_x = PRIM_COLUNA;
        novo_cli.status->csr_y = PRIM_LINHA;

        // criando nome do arquivo
        memcpy(novo_cli.status->terminal_backup, (uint8_t*)CONSOLE_PREFIXO_TERMINAL,
               strlen(CONSOLE_PREFIXO_TERMINAL) + 1);
        strcat(novo_cli.status->terminal_backup, itoa(dados->pid, BASE_DECIMAL));

        // declarando linha em branco
        int16_t linha[MAX_COLUNAS];
        int16_t branco = VIDEO_CARACTERE_ESPACO | (VID_COLOR_BRANCO << VIDEO_DESLOC_ATRIBUTO);
        memsetw(linha, branco, MAX_COLUNAS);

        // abrindo novo arquivo
        int32_t arq = abrir(novo_cli.status->terminal_backup, 'a');

        // escrevendo linhas em branco
        for (int32_t i = 0; i < MAX_LINHAS; i++) {
            escrever(arq, (uint8_t*)linha, MAX_COLUNAS * VIDEO_BYTES_POR_CELULA);
        }

        // fechando o arquivo
        fechar(arq);

        // configurando dados do teclado
        novo_cli.tec_status = (StatusTeclado*)malloc(sizeof(StatusTeclado));
        memset((char*)novo_cli.tec_status, 0, sizeof(StatusTeclado));
        novo_cli.tec_status->teclado_ativado = 0;
        novo_cli.tec_status->ecoamento = 1;
        novo_cli.tec_status->modo_canonico = 0;
        novo_cli.tec_status->tec_pid_foreground = id_msg;

        // atualizando arquivos do cliente
        memcpy(novo_cli.in, dados->in, strlen(dados->in) + 1);
        memcpy(novo_cli.out, dados->out, strlen(dados->out) + 1);
        memcpy(novo_cli.status->vid_arquivo_out, dados->out, strlen(dados->out) + 1);
        memcpy(novo_cli.tec_status->arquivo, dados->in, strlen(dados->in) + 1);

        // adicionando a lista de clientes (na frente da fila = vira foreground)
        clientes.adicionar(novo_cli.pid, novo_cli);
        fila_clientes.adicionar_em(0, novo_cli.pid);
        alterar_processo_foreground();
    } else if (c.ativo) {
        if (dados->codigo == LER_TECLAS || dados->codigo == ALTERAR_CONF_TECLADO) {
            c.tec_status->tec_pid_foreground = id_msg;
        } else {
            c.status->vid_pid_foreground = id_msg;
        }

        // atualizando arquivos do cliente
        memcpy(c.out, dados->out, strlen(dados->out) + 1);
        memcpy(c.in, dados->in, strlen(dados->in) + 1);
    }

    // caso nenhum processo esteja em primeiro plano, colocar o novo processo lá
    if (pid_foreground == 0) {
        alterar_processo_foreground();
    }

    // adicionando nova solicitação a lista
    solicitacoes.adicionar(*dados);
}

/*
 * Desativa o cliente cujo processo foi destruído, apagando os arquivos de
 * terminal, entrada e saída dele.
 */
void remover_cliente(char* msg) {
    // evento sinalizado pelo SO
    Evento* evt = (Evento*)msg;

    // verificando se o evento corresponde a um processo sendo destruído
    if (evt->num == KERNEL_PORTA_PROC_DESTRUIDO) {
        // obter pid do cliente
        PID pid_cliente = evt->param1;

        // obter dados do cliente
        Cliente& cli = clientes[pid_cliente];

        if (&cli != NULL) {
            // caso o cliente esteja em primeiro plano
            if (pid_cliente == pid_foreground) {
                // colocar outro cliente em primeiro plano
                alterar_processo_foreground();
            }

            // excluindo backup do terminal
            int32_t arq = abrir(cli.status->terminal_backup, 'a');
            excluir(arq);

            // excluindo arquivo de saída
            arq = abrir(cli.status->vid_arquivo_out, 'a');
            excluir(arq);

            // excluindo arquivo de entrada
            arq = abrir(cli.tec_status->arquivo, 'a');
            excluir(arq);

            // liberando memória ocupada pelos dados do cliente
            free(cli.status);
            free(cli.tec_status);

            // desativando cliente
            cli.ativo = 0;

            // varrendo fila de clientes, para remover o cliente
            for (int32_t i = 0; i < fila_clientes.tamanho(); i++) {
                if (fila_clientes[i] == pid_cliente) {
                    fila_clientes.remover(i);
                    break;
                }
            }
        }
    }
}

/*
 * Passa o foreground para o próximo cliente da fila, salvando o estado de
 * vídeo e de teclado de quem estava na tela e mandando ele para o fim da fila.
 */
void alterar_processo_foreground() {
    if (fila_clientes.tamanho() > 0) {
        // obtendo novo cliente e removendo da fila
        PID prox_pid = fila_clientes[0];
        fila_clientes.remover(0);

        // obtendo informações sobre o próximo cliente
        Cliente& prox_cli = clientes[prox_pid];

        // salvando dados do processo atual
        if (pid_foreground != 0) {
            // adicionando cliente atual ao fim da fila
            fila_clientes.adicionar(pid_foreground);

            // salvando processo atual
            Cliente& cli = clientes[pid_foreground];
            vid_recuperar_status(cli.status);
            tec_recuperar_status(cli.tec_status);
        }

        // colocando próximo processo
        tec_alterar_processo_foreground(prox_cli.tec_status);
        vid_alterar_processo_foreground(prox_cli.status);

        // alterando para o pid em foreground
        pid_foreground = prox_pid;
    }
}
