#include "irq.h"
#include "idt.h"
#include "util.h"
#include "syscall.h"
#include "processo.h"
#include "smp.h"
#include "mensagem.h"
#include "virtual_fs.h"

// Função para a Syscall externas, definidas em start.asm
extern "C" void systemcall();

// Instância da classe syscall
Syscall syscall;

// Inicializa a classe Syscall
void Syscall::inicializar(Idt& idt) {
    num = 0;

    // adicionando o endereço da função systemcall como o 80ª entrada na IDT
    idt.adicionar_registro(80, (uint32_t)systemcall, 0x08, 0xEE);
}

// Função que executa a chamanda ao sistema referente ao código no registrador EAX
void Syscall::chamar_systemcall(REGS* r) {
    uint32_t syscallid = r->eax;

    // switch para decidir systemcall
    switch (syscallid) {
    case 0:
        syscall.sbrk(r);
        break;
    case 1:
        syscall.obter_info_kernel(r);
        break;
    case 2:
        syscall.enviar_msg(r);
        break;
    case 3:
        syscall.enviar_msg_pid(r);
        break;
    case 4:
        syscall.receber_msg(r);
        break;
    case 5:
        syscall.escutar_porta(r);
        break;
    case 6:
        syscall.abrir_arquivo(r);
        break;
    case 7:
        syscall.ler_arquivo(r);
        break;
    case 8:
        syscall.escrever_arquivo(r);
        break;
    case 9:
        syscall.buscar_arquivo(r);
        break;
    case 10:
        syscall.excluir_arquivo(r);
        break;
    case 11:
        syscall.fechar_arquivo(r);
        break;
    case 12:
        syscall.executar(r);
        break;
    case 13:
        syscall.sair(r);
        break;
    case 14:
        syscall.obter_pid(r);
        break;
    case 15:
        syscall.obter_info_arquivo(r);
        break;
    case 16:
        syscall.adicionar_no(r);
        break;
    case 17:
        syscall.montar_no(r);
        break;
    case 18:
        syscall.remover_no(r);
        break;
    case 19:
        syscall.finalizar_proceso(r);
        break;
    case 20:
        syscall.criar_thread(r);
        break;
    }
}

// Aumentar o HEAP do processo
void Syscall::sbrk(REGS* r) {
    volatile uint32_t end;

    // obtendo thread em execução
    Thread& t = escalonador.obter_thread(escalonador.obter_pid_em_execucao());

    // obtendo processo atual
    Processo& p = escalonador.obter_processo(t.id_processo);

    // aumentando a quantidade de memória solicitada
    p.aumentar_heap(&end, r->ebx);

    // colocando novo endereço em eax
    r->eax = end;
}

// Obter informações sobre o Kernel
void Syscall::obter_info_kernel(REGS* r) {
    char* ptr_arquivo = r->ebx;
    int32_t cod = r->ecx;

    char arquivo[100];
    memcpy(arquivo, ptr_arquivo, strlen(ptr_arquivo) + 1);

    switch (cod) {
    case INFO_PROCESSOS: {
        DESCRITOR descritor;
        escalonador.down();
        virtual_fs.abrir(arquivo, 'a', &descritor);

        for (int32_t i = 1; i < escalonador.prox_pid; i++) {
            InfoProcesso info;
            if (escalonador.preencher_info_processo(static_cast<PID>(i), &info)) {
                virtual_fs.escrever(descritor, (char*)&info, sizeof(InfoProcesso));
            }
        }

        virtual_fs.fechar(descritor);
        escalonador.up();
        break;
    }
    case INFO_MENSAGENS:
        entregador.obter_info(arquivo);
        break;
    case INFO_MEMORIA:
        mem_fisica.obter_info(arquivo);
        break;
    case INFO_VFS: /*TO-DO*/;
        break;
    }
}

//--------------------------------TROCA DE MENSAGENS-------------------------------------------
void Syscall::enviar_msg(REGS* r) {
    uint8_t* msg = r->ebx;
    uint32_t porta = r->ecx;
    uint32_t sinalizar_recebimento = r->edx;
    PID pid = escalonador.obter_pid_em_execucao();

    // verificando se o o ponteiro está dentro do espaço de endereços do programa
    if (msg < POS_INICIAL_KERNEL || escalonador.driver_em_execucao()) {
        entregador.tratar_envio(r, pid, porta, sinalizar_recebimento, msg);
    } else {
        r->eax = 0;
    }
}

void Syscall::enviar_msg_pid(REGS* r) {
    uint8_t* msg = r->ebx;
    PID pid_destino = r->ecx;
    PID pid = escalonador.obter_pid_em_execucao();

    // verificando se o o ponteiro está dentro do espaço de endereços do programa
    if (msg < POS_INICIAL_KERNEL || escalonador.driver_em_execucao()) {
        r->eax = entregador.tratar_envio_pid(pid, pid_destino, MSG_COMUM, msg);
    } else {
        r->eax = 0;
    }
}

void Syscall::receber_msg(REGS* r) {
    uint8_t* msg = r->ebx;
    PID pid = escalonador.obter_pid_em_execucao();
    int32_t porta = r->ecx;

    // verificando se o o ponteiro está dentro do espaço de endereços do programa
    if (msg < POS_INICIAL_KERNEL || escalonador.driver_em_execucao()) {
        entregador.tratar_recebimento(r, pid, msg, porta);
    }
}

void Syscall::escutar_porta(REGS* r) {
    // definindo qual porta deve ser escutada
    uint32_t porta = r->ebx;

    // verificando se o processo é um DRIVER, ou se a porta é maior que 1000
    // as 1000 primeiras portas são reservadas para as IRQS e drivers
    if (escalonador.driver_em_execucao() || porta > 1000) {
        PID pid = escalonador.obter_pid_em_execucao();
        r->eax = entregador.adicionar_listener(pid, porta);
    } else {
        r->eax = 0;
    }
}

//--------------------------------SISTEMA DE ARQUIVOS-------------------------------------------
void Syscall::abrir_arquivo(REGS* r) {
    // copia o caminho para o espaço do kernel antes de usá-lo
    uint8_t caminho[100];
    memcpy(caminho, (uint8_t*)r->ebx, strlen((uint8_t*)r->ebx) + 1);

    uint8_t modo = r->ecx;
    uint32_t* serv = r->edx;
    DESCRITOR descritor;

    // abrindo arquivo
    int32_t ret = virtual_fs.abrir(caminho, modo, &descritor, serv);

    // colocando o descritor do arquivo em ebx, e o retorno da função em eax
    r->eax = ret;

    if (descritor == 0) {
        r->ebx = ret;
    } else {
        r->ebx = descritor;
    }
}

void Syscall::ler_arquivo(REGS* r) {
    DESCRITOR descritor = r->ebx;
    uint8_t* buf = r->ecx;
    uint32_t tam = r->edx;

    if (buf < POS_INICIAL_KERNEL || escalonador.driver_em_execucao()) {
        // chamando função ler do sistema de arquivos virtual
        int32_t ret = virtual_fs.ler(descritor, buf, tam);

        r->eax = ret;
    } else {
        r->eax = 0;
    }
}

void Syscall::escrever_arquivo(REGS* r) {
    DESCRITOR descritor = r->ebx;
    uint8_t* buf = r->ecx;
    uint32_t tam = r->edx;

    if (buf < POS_INICIAL_KERNEL || escalonador.driver_em_execucao()) {
        int32_t ret = virtual_fs.escrever(descritor, buf, tam);
        r->eax = ret;

    } else {
        r->eax = 0;
    }
}

void Syscall::buscar_arquivo(REGS* r) {
    DESCRITOR descritor = r->ebx;
    uint32_t pos = r->ecx;
    int32_t ret = virtual_fs.buscar(descritor, pos);
    r->eax = ret;
}

void Syscall::excluir_arquivo(REGS* r) {
    DESCRITOR descritor = r->ebx;
    int32_t ret = virtual_fs.excluir(descritor);
    r->eax = ret;
}

void Syscall::fechar_arquivo(REGS* r) {
    DESCRITOR descritor = r->ebx;
    int32_t ret = virtual_fs.fechar(descritor);
    r->eax = ret;
}

void Syscall::obter_info_arquivo(REGS* r) {
    DESCRITOR descritor = r->ebx;
    uint8_t* dados = r->ecx;

    r->eax = virtual_fs.obter_info_arquivo(descritor, dados);
}

void Syscall::adicionar_no(REGS* r) {
    // apenas drivers podem executar essa função
    if (escalonador.driver_em_execucao()) {
        int32_t tamanho = r->ecx;
        uint8_t* nome = r->ebx;
        DESCRITOR* descritor = r->edx;
        uint32_t porta_servidor = r->esi;

        uint8_t caminho[100];
        memcpy(caminho, (uint8_t*)nome, strlen((uint8_t*)nome) + 1);

        r->eax = virtual_fs.adicionar_no(caminho, tamanho, porta_servidor, descritor);
    } else {
        r->eax = 0;
    }
}

void Syscall::montar_no(REGS* r) {
    if (escalonador.driver_em_execucao()) {
        DESCRITOR desc = r->ebx;
        r->eax = virtual_fs.montar_no(desc);
    } else {
        r->eax = 0;
    }
}

void Syscall::remover_no(REGS* r) {
    if (escalonador.driver_em_execucao()) {
        DESCRITOR desc = r->ebx;
        r->eax = virtual_fs.remover_no(desc);
    } else {
        r->eax = 0;
    }
}

//--------------------------------GERéNCIA DE PROCESSOS-------------------------------------------
void Syscall::executar(REGS* r) {
    uint8_t* nome = r->ebx;
    DESCRITOR descritor = r->esi;
    uint8_t* args = r->edx;
    uint32_t argc = 0;
    uint32_t serv;

    int32_t ret = 0;

    // alocando memória para o array de parâmetros
    uint8_t** cargs = (uint8_t**)kmalloc(sizeof(uint8_t*) * 10);

    // separando os parametros divididos por espaços em branco
    char* tok = strtok(args, " ");

    // quando tok é nulo, final da string alcançado
    while (tok != NULL) {
        // tamanho do token
        int32_t tam_param = strlen(tok) + 1;

        // alocando memória para mais um parâmetros
        cargs[argc] = (char*)kmalloc(tam_param);

        // copiando da string para o array de parâmetros
        memcpy(cargs[argc], tok, tam_param);

        // obtendo próximo token
        tok = strtok(NULL, " ");

        // incrementando contagem de parâmetros
        argc++;
    }

    // obtendo imagem do arquivo
    uint8_t* imagem = virtual_fs.obter_imagem(descritor);

    // adicionando um processo
    int32_t res =
        escalonador.adicionar_processo(nome, imagem, Processo::USUARIO, argc, (char**)cargs);

    // liberando memoria ocupada pelos parâmetros
    for (int32_t i = 0; i < argc; i++) {
        free(cargs[i]);
    }

    // liberando memoria do conjunto de parametros
    free(cargs);

    // atribuindo valor de retorno a EAX
    r->eax = res;
}

void Syscall::sair(REGS* r) {
    // obtendo thread em execução
    Thread& t = escalonador.obter_thread(escalonador.obter_pid_em_execucao());

    if (&t != NULL) {
        // obtendo processo referente ao PID
        Processo& p = escalonador.obter_processo(t.pid);

        if (&p != NULL) {
            escalonador.eliminar_processo(p);
        } else {
            t.estado = Processo::FINALIZADO;
            escalonador.eliminar_thread(t);
        }

        escalonador.executar_prox_thread(r);
    }
}

void Syscall::obter_pid(REGS* r) {
    if (r->ebx == 0) {
        r->eax = escalonador.obter_pid_em_execucao();
    } else {
        Thread& t = escalonador.obter_thread(r->ebx);

        if (&t != NULL) {
            r->eax = t.id_processo;
        } else {
            r->eax = 0;
        }
    }
}

void Syscall::finalizar_proceso(REGS* r) {
    PID pid = r->ebx;

    if (pid != escalonador.obter_pid_em_execucao()) {
        Processo& proc = escalonador.obter_processo(pid);

        if (&proc != NULL) {
            if (proc.pid_pai == escalonador.obter_pid_em_execucao()) {
                escalonador.eliminar_processo(proc);
            }
        }
    }
}

void Syscall::criar_thread(REGS* r) {
    // obtendo ponto de entrada
    int32_t entrada = r->ebx;

    // obtendo thread em execução
    Thread t = escalonador.obter_thread(escalonador.obter_pid_em_execucao());

    // obtendo processo referente ao PID
    Processo& p = escalonador.obter_processo(t.id_processo);

    r->eax = escalonador.adicionar_thread(p, entrada);
}

// Função chamada a partir de start.asm em resposta a uma systemcall
extern "C" void tratar_systemcall(REGS* r) {
    down();
    syscall.chamar_systemcall(r);
    up();
}
