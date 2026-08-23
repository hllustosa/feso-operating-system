#include "processo.h"
#include "mensagem.h"
#include "memoria.h"
#include "virtual_fs.h"
#include "loader.h"
#include "gdt.h"
#include "util.h"
#include "hal/cpu.hpp"
#include "hal/mm.hpp"

using hal::MM_ENTRADAS_TABELA;
using hal::MM_FLAGS_USUARIO;
using hal::MM_TAM_PAGINA;
using hal::POS_INICIAL_KERNEL;


//========================================================================================================================
// Thread

// realiza as configurações necessárias para iniciar uma thread
void Thread::iniciar(uint32_t flags) {
    uint32_t indice_seg_dados, indice_seg_codigo;

    mutex = 0;
    id_dono = -1;

    // alterando o estado da thread para pronto
    estado = Processo::PRONTO;

    // zerando GPRs
    registradores.eax = registradores.ebx = registradores.ecx = registradores.edx = 0;

    // definindo segmentos de acordo com o tipo do processo
    if (tipo == Processo::DRIVER) {
        indice_seg_dados = SELETOR_ANEL1_DADOS;
        indice_seg_codigo = SELETOR_ANEL1_CODIGO;
    } else if (tipo == Processo::USUARIO) {
        indice_seg_dados = SELETOR_ANEL3_DADOS;
        indice_seg_codigo = SELETOR_ANEL3_CODIGO;
    } else if (tipo == Processo::IDLE) {
        indice_seg_dados = SELETOR_ANEL0_DADOS;
        indice_seg_codigo = SELETOR_ANEL0_CODIGO;
        registradores.esp = POS_INICIAL_KERNEL - 4;
    }

    // configurando registradores de segmento
    registradores.gs = registradores.es = registradores.fs = registradores.ds = registradores.ss =
        indice_seg_dados;

    // configurando registrador cs
    registradores.cs = indice_seg_codigo;

    // configurando eflags
    registradores.eflags = flags;

    // colocando o valor de entrada do executável em EIP
    registradores.eip = entrada;

    // colocando o valor da pilha em ESP
    inicio_pilha = registradores.useresp = registradores.esp;
}

// Alterna a execução para a nova thread (após o retorno da ISR)
void Thread::alternar_para(REGS* r) {
    // carregando novo espaço de endereçamento
    mem_virtual.carregar_page_directory(pdir);

    // Copiando os registradores da thread para a pilha que será restaurada
    // ao final do tratamento da interrupção, trap ou exception
    memcpy((uint8_t*)r, (uint8_t*)&registradores, sizeof(REGS));
}

// adiciona mensagem a lista de mensagens
void Thread::adicionar_mensagem(Mensagem msg) {
    mensagens.adicionar(msg);
}

// remover mensagem da lista e retorná-la
Mensagem& Thread::obter_mensagem(PID pid, uint32_t porta) {
    static Mensagem copia;

    // verificando se existem mensagens
    if (mensagens.tamanho() == 0) {
        Mensagem* ret = NULL;
        return *ret;
    }

    // Verificando se há restrição de remetente
    if (pid == 0) {
        // Copia antes de remover(): libera o nó e invalida o cache da Lista
        copia = mensagens[0];
        mensagens.remover(0);
        return copia;
    } else {
        for (int32_t i = 0; i < mensagens.tamanho(); i++) {
            Mensagem& m = mensagens[i];

            if (m.pid_remetente == pid || m.porta_destino == porta) {
                copia = m;
                mensagens.remover(i);
                return copia;
            }
        }

        Mensagem* ret = NULL;
        return *ret;
    }
}

void Thread::destruir() {
    // liberando memória ocupada pelas mensagens
    mensagens.limpar();

    // obter processo ao qual a thread pertence
    Processo& p = escalonador.obter_processo(id_processo);

    // verificando se o processo ainda existe
    if (&p != NULL) {
        // buscando e removendo id da thread
        // da lista de threads do processo
        for (int32_t i = 0; i < p.threads.tamanho(); i++) {
            if (p.threads[i] == pid) {
                p.threads.remover(i);
                break;
            }
        }

        p.pilhas_livres.adicionar(inicio_pilha);
    }
}

//========================================================================================================================
// Processo

// copia uma page directory
void Processo::criar_espaco_enderecamento(uint32_t* fonte) {
    mem_virtual.clonar_diretorio(mem_virtual.pt_aux, fonte, (END_FISICO)pdir, MM_FLAGS_USUARIO);
}

// cria um processo na memória a partir da imagem de arquivo executável ELF
int32_t Processo::criar_processo(PID p, uint8_t* n, uint8_t* imagem, int32_t ptipo,
                             int32_t argc, char* args[]) {
    // declarações de variáveis
    Lista<ELF_SEG_T> secoes;
    uint32_t pos_virtual = 0;
    uint32_t mem_a_alocar = 0;
    uint32_t backup_pdir = 0;
    uint32_t blocos_a_alocar;
    uint32_t pdir_virtual;

    mutex = 0;
    id_dono = -1;

    // atribui tipo ao processo
    tipo = ptipo;

    // atribui nome ao processo
    memcpy(this->nome, n, strlen(n) + 1);

    // guardando o endereço da page directory atual para restaurá-la no final
    backup_pdir = hal::mm_ler_page_directory();

    // atribuindo pid;
    pid = p;

    // atribuindo estado inicial (ainda não iniciado)
    estado = 0;

    // iniciando o espaço de endereçamento com 0
    end_virtual = 0;

    // lendo o cabeçalho do arquivo ELF e obtendo as informações sobre as seções
    secoes = load_elf_exec(imagem, &entrada, secoes);

    // caso não existam seções, o arquivo é inválido
    if (secoes.tamanho() == 0) {
        free(imagem);
        return PROC_FORMATO_INVALIDO;
    }

    // Need pages covering every section's [virt_adr, virt_adr+mem_size).
    uint32_t end_max = 0;
    for (uint32_t i = 0; i < secoes.tamanho(); i++) {
        mem_a_alocar += secoes[i].mem_size;
        uint32_t fim = (uint32_t)secoes[i].virt_adr + secoes[i].mem_size;
        if (fim > end_max) {
            end_max = fim;
        }
    }

    // calculando quantos blocos de 4kb seráo necessários
    blocos_a_alocar = end_max / MM_TAM_PAGINA + 1;
    if (blocos_a_alocar < (mem_a_alocar / MM_TAM_PAGINA + 1)) {
        blocos_a_alocar = mem_a_alocar / MM_TAM_PAGINA + 1;
    }

    // zerando o espaço de endereçamento (endereço físico da page directory)
    pdir = mem_fisica.alocar(1);
    if (pdir == 0) {
        return PROC_SEM_MEMORIA;
    }

    // mapeando endereço físico da nova page table para o endereço virtual temporário
    mem_virtual.mapear_page_table(pdir, mem_virtual.pt_aux, MM_FLAGS_USUARIO);

    // zerando o conteúdo da page directory
    memset((uint8_t*)mem_virtual.pt_aux, 0, sizeof(uint32_t) * MM_ENTRADAS_TABELA);

    // faz uma copia da page directory do kernel para a nova page directory do processo
    criar_espaco_enderecamento(mem_virtual.obter_pdir());

    // Carrega a page directory do processo para copiar
    // as seções do arquivo para o novo espaço de endereçamento
    mem_virtual.carregar_page_directory(pdir);

    // alocando a memória física e mapeando a memória virtual
    for (uint32_t i = 0; i < blocos_a_alocar; i++) {
        // alocando um bloco de endereços físicos
        uint32_t end_fisico = mem_fisica.alocar(1);
        if (end_fisico == 0) {
            return PROC_SEM_MEMORIA;
        }
        enderecos_fisicos.adicionar(end_fisico);

        // mapeando novo endereço físico em um endereço virtual
        uint32_t end_pt = (uint32_t)mem_virtual.mapear_page_table_espaco_end(
            end_fisico, end_virtual, MM_FLAGS_USUARIO, mem_virtual.pt_aux);
        enderecos_fisicos.adicionar(end_pt);

        // aumentando o endereço virtual
        end_virtual += MM_TAM_PAGINA;
    }

    // mapeando a Page Directory no novo espaço de endereços
    uint32_t end_pt;
    pdir_virtual = end_virtual;
    end_pt = (uint32_t)mem_virtual.mapear_page_table_espaco_end(pdir, pdir_virtual, MM_FLAGS_USUARIO,
                                                                    mem_virtual.pt_aux);
    end_virtual += MM_TAM_PAGINA;

    // alocando pilha (grows down from POS_INICIAL_KERNEL; map pages below that)
    for (int32_t i = 1; i <= QTD_FRAMES_PILHA; i++) {
        // mapeando a pilha no novo espaço de endereços
        uint32_t stack = mem_fisica.alocar(1);
        if (stack == 0) {
            return PROC_SEM_MEMORIA;
        }
        end_pt = (uint32_t)mem_virtual.mapear_page_table_espaco_end(
            stack, POS_INICIAL_KERNEL - (MM_TAM_PAGINA * i), MM_FLAGS_USUARIO, mem_virtual.pt_aux);
        enderecos_fisicos.adicionar(stack);
        enderecos_fisicos.adicionar(end_pt);
    }

    // Apontando a pilha para o final do espaço de endereçamento
    registradores.esp = POS_INICIAL_KERNEL - 4;
    registradores.ebp = POS_INICIAL_KERNEL - 4;

    // calculando a posição do começo da próxima pilha
    proxima_pilha = POS_INICIAL_KERNEL - QTD_FRAMES_PILHA * MM_TAM_PAGINA;

    // alocando primeiro bloco para o HEAP
    uint32_t inicio_heap = mem_fisica.alocar(1);
    end_pt = (uint32_t)mem_virtual.mapear_page_table_espaco_end(inicio_heap, end_virtual, MM_FLAGS_USUARIO,
                                                                    mem_virtual.pt_aux);
    enderecos_fisicos.adicionar(end_pt);
    enderecos_fisicos.adicionar(inicio_heap);

    // zerando heap;
    heap = 0;
    ult_end_ret = end_virtual;
    memset((uint8_t*)ult_end_ret, 0, MM_TAM_PAGINA);

    // configurando a pilha
    // nos primeiros endereços do heap, deve existir um array que aponte para os parâmetros
    uint8_t** end_args = end_virtual;
    uint8_t* inicio_parametros = end_virtual + sizeof(char*) * argc;

    // copiando parâmetros para espaço de endereços do processo
    for (int32_t i = 0; i < argc; i++) {
        // obtendo o tamanho do parametro
        size_t tam = strlen(args[i]) + 1;

        // criando o array de ponteiros que aponta para cada parâmetro
        end_args[i] = (uint8_t*)((uint32_t)inicio_parametros + heap);

        // copiando os dados para o heap do processo. Fazendo com que seja possível acessar os dados
        // de dentro do processo
        memcpy((uint8_t*)((uint32_t)inicio_parametros + heap), args[i], tam);

        // incrementando o topo do heap
        heap += tam;
    }

    // adicionando parâmetros na pilha
    int32_t* ptr_pilha = (uint32_t)registradores.esp;
    registradores.esp -= 4;

    // adicionando ponteiro para array de parametros;
    *ptr_pilha = end_args;

    // diminuindo pilha para armazenar próximo ponteiro
    ptr_pilha = (uint32_t)registradores.esp;
    registradores.esp -= 4;

    // adicionando qtd de argumentos na pilha
    *ptr_pilha = argc;
    registradores.ebp = registradores.esp;
    ult_end_ret += heap;
    end_virtual += MM_TAM_PAGINA;

    // copiando os dados do heap do kernel para a nova área da memória
    for (uint32_t i = 0; i < secoes.tamanho(); i++) {
        uint8_t* pos = (uint8_t*)imagem;
        pos += secoes[i].offset;

        // caso o tamanho na memória seja maior que o tamanho no disco, setor BSS
        if (secoes[i].mem_size > secoes[i].disk_size) {
            memset(secoes[i].virt_adr, 0, secoes[i].mem_size);
        }

        memcpy(secoes[i].virt_adr, pos, secoes[i].disk_size);
    }

    // limpando lista de seções
    secoes.limpar();

    // restaurando espaço de endereçamento do kernel
    mem_virtual.carregar_page_directory(backup_pdir);

    // liberando o espaço ocupado pelo arquivo no heap do kernel
    free(imagem);

    // criando thread inicial para o processo
    thread_inicial = criar_thread(p, entrada, registradores.esp);

    return PROC_SUCESSO;
}

// cria uma nova thread
Thread Processo::criar_thread(PID id, uint32_t ponto_entrada, uint32_t pilha) {
    Thread thread;

    // atribuindo pid do processo ao qual a thread está atrelada
    thread.id_processo = pid;

    // atribuindo id da thread
    thread.pid = id;

    // zerando valor dos registradores
    memset((uint8_t*)&thread.registradores, 0, sizeof(REGS));

    // atribuindo valores a thread
    thread.tipo = tipo;
    thread.estado = estado;
    thread.pdir = pdir;

    // atribuindo ponto de entrada
    thread.entrada = ponto_entrada;

    // atribuindo endereço do começo da pilha
    thread.registradores.esp = pilha;
    thread.registradores.ebp = pilha;

    // adicionando id da thread a lista de threads
    threads.adicionar(id);

    // retornando thread
    return thread;
}

// Aumenta a quantidade de memória no heap do processo
void Processo::aumentar_heap(uint32_t* end, uint32_t tam) {
    mem_virtual.mapear_page_table(pdir, mem_virtual.pt_aux, MM_FLAGS_USUARIO);

    const uint32_t start = ult_end_ret;
    const uint32_t break_end = start + tam;
    const uint32_t old_end_virtual = end_virtual;

    // Não chamar kmalloc/Lista aqui: morecore ainda não fez free() deste bloco.
    // Um malloc aninhado dividiria as mesmas páginas e corromperia a freelist.
    while (end_virtual < break_end) {
        uint32_t frame = mem_fisica.alocar(1);
        if (frame == 0) {
            *end = 0;
            return;
        }

        mem_virtual.mapear_page_table_espaco_end(frame, end_virtual, MM_FLAGS_USUARIO, mem_virtual.pt_aux);

        end_virtual += MM_TAM_PAGINA;
    }

    heap += tam;
    ult_end_ret += tam;

    if (heap >= MM_TAM_PAGINA) {
        heap %= MM_TAM_PAGINA;
    }

    mem_virtual.recarregar_tlb();

    for (uint32_t addr = old_end_virtual; addr < end_virtual; addr += MM_TAM_PAGINA) {
        memset((uint8_t*)addr, 0, MM_TAM_PAGINA);
    }

    *end = start;
}

// cria uma nova pilha para uma thread
int32_t Processo::obter_nova_pilha() {
    uint32_t aux;

    if (pilhas_livres.tamanho() > 0) {
        aux = pilhas_livres[0];
        pilhas_livres.remover(0);
    } else {
        aux = proxima_pilha;

        // mapeando endereço físico da nova page table para o endereço virtual temporário
        mem_virtual.mapear_page_table(pdir, mem_virtual.pt_aux, MM_FLAGS_USUARIO);

        // alocando pilha (grows down from aux; map pages below aux)
        for (int32_t i = 1; i <= QTD_FRAMES_PILHA; i++) {
            uint32_t stack = mem_fisica.alocar(1);
            if (stack == 0) {
                return PROC_SEM_MEMORIA;
            }
            mem_virtual.mapear_page_table_espaco_end(stack, aux - (MM_TAM_PAGINA * i), MM_FLAGS_USUARIO,
                                                     mem_virtual.pt_aux);
        }
        mem_virtual.recarregar_tlb();

        proxima_pilha = proxima_pilha - QTD_FRAMES_PILHA * MM_TAM_PAGINA;
        return aux - 4;
    }

    return aux;
}

// Desaloca todos os frames de memória física ocupados pelo processo
void Processo::destruir() {
    // liberando memória física ocupada pelo processo
    for (uint32_t i = 0; i < enderecos_fisicos.tamanho(); i++) {
        uint32_t end = enderecos_fisicos[i];
        mem_fisica.desalocar(end, 1);
    }

    // liberando memória ocupada pela page directory do processo
    mem_fisica.desalocar(pdir, 1);

    // liberando memória da lista de endereços físicos
    enderecos_fisicos.limpar();

    // liberando memória da lista pilhas livres
    pilhas_livres.limpar();

    // limpando a lista de threads
    threads.limpar();
}

//========================================================================================================================
// Escalonador
Escalonador escalonador;

// Inicializa o escalonador
void Escalonador::inicializar() {
    mutex = 0;
    id_dono = -1;
    prox_pid = 1;
    rec_num = 8;
    threads.rec_num = 1;
    processos.rec_num = 2;

    memset((char*)thread_em_execucao, 0, sizeof(int32_t) * 16);
    escalonamento_ativo = 0;

    // libera as instruções de E/S para os processos do anel 1 (drivers)
    hal::cpu_habilitar_io_anel1();
}

void Escalonador::ativar() {
    escalonamento_ativo = 1;
}

// Adiciona um novo processo
int32_t Escalonador::adicionar_processo(uint8_t* nome, uint8_t* imagem, int32_t tipo, int32_t argc,
                                    char* args[]) {
    // Declarando um novo processo
    Processo novo_processo;

    // Criando processo
    int32_t retorno = novo_processo.criar_processo(prox_pid, nome, imagem, tipo, argc, args);

    // incrementando contador para atribuição do próximo PID
    prox_pid++;

    // Verificando se o processo foi carregado com sucesso
    if (retorno == PROC_SUCESSO) {
        // Atribuindo pid do processo pai
        novo_processo.pid_pai = obter_pid_em_execucao();

        // adicionando a lista de processos, sendo o PID a chave para acessá-lo
        processos.adicionar(novo_processo.pid, novo_processo);

        // adicionando thread principal a lista de threads
        threads.adicionar(novo_processo.thread_inicial.pid, novo_processo.thread_inicial);

        // colocando o processo na lista dos processos prontos
        if (novo_processo.tipo == Processo::USUARIO) {
            threads_prontas.adicionar(novo_processo.thread_inicial.pid);
        } else if (novo_processo.tipo == Processo::DRIVER) {
            drivers_prontos.adicionar(novo_processo.thread_inicial.pid);
        }

        if (escalonamento_ativo) {
            // criando evento
            Evento evt;
            evt.num = KERNEL_PORTA_PROC_CRIADO;
            evt.param1 = novo_processo.pid;

            char msg[100];
            memcpy(msg, (char*)&evt, sizeof(Evento));
            entregador.notificar_evento(msg, KERNEL_PORTA_PROC_CRIADO);
        }
    }

    return retorno;
}

// Escalonador adicionar thread
int32_t Escalonador::adicionar_thread(Processo& p, uint32_t ponto_entrada) {
    if (&p != NULL) {
        // criando nova thread
        Thread nova_thread = p.criar_thread(prox_pid++, ponto_entrada, p.obter_nova_pilha());

        // adicionando thread  a lista de threads
        threads.adicionar(nova_thread.pid, nova_thread);

        // adicionando thread a lista de threads prontas
        if (nova_thread.tipo == Processo::USUARIO) {
            threads_prontas.adicionar(nova_thread.pid);
        } else if (nova_thread.tipo == Processo::DRIVER) {
            drivers_prontos.adicionar(nova_thread.pid);
        }

        return nova_thread.pid;
    } else {
        return 0;
    }
}

// Configura processo IDLE(tempo ocioso do sistema)
void Escalonador::adicionar_idle(uint8_t* imagem) {
    // Declarando um novo processo
    Processo novo_processo;

    // Criando processo
    int32_t retorno = novo_processo.criar_processo(prox_pid++, "idle", imagem, Processo::IDLE, 0, NULL);

    // Verificando se o processo foi carregado com sucesso
    if (retorno == PROC_SUCESSO) {
        // adicionando a lista de processos, sendo o PID a chave para acessá-lo
        processos.adicionar(novo_processo.pid, novo_processo);

        // adicionando a thread principal a lista de threads
        threads.adicionar(novo_processo.thread_inicial.pid, novo_processo.thread_inicial);
    }

    pid_idle = novo_processo.pid;
}

// Eliminar processo
void Escalonador::eliminar_processo(PID pid) {
    eliminar_processo(processos[pid]);
}

void Escalonador::eliminar_processo(Processo& p) {
    // Verificando se o processo existe
    if (&p != NULL) {
        // lista temporaria de threads
        Lista<PID> threads_tmp;

        // Obtendo pid
        PID pid = p.pid;

        // copiando para a lista auxiliar
        for (uint32_t i = 0; i < p.threads.tamanho(); i++) {
            threads_tmp.adicionar(p.threads[i]);
        }

        // colocando o estado das threads em finalizado
        for (uint32_t i = 0; i < threads_tmp.tamanho(); i++) {
            Thread& t = escalonador.obter_thread(threads_tmp[i]);

            if (&t != NULL) {
                t.estado = Processo::FINALIZADO;
                escalonador.eliminar_thread(t);
            }
        }

        // limpando lista temporária
        threads_tmp.limpar();

        // Liberando memória ocupada pelo processo
        p.destruir();

        // Removendo processo da lista de processos
        processos.remover(pid);

        // up no mutex
        up();

        // criando evento
        Evento evt;
        evt.num = KERNEL_PORTA_PROC_DESTRUIDO;
        evt.param1 = pid;

        char msg[100];
        memcpy(msg, (char*)&evt, sizeof(Evento));

        entregador.notificar_evento(msg, KERNEL_PORTA_PROC_DESTRUIDO);
    }
}

// Elmina uma thread
void Escalonador::eliminar_thread(Thread& t) {
    if (&t != NULL) {
        // destruindo thread
        t.destruir();

        // removendo thread da lista
        threads.remover(t.pid);
    }
}

// Método que escalona a próxima thread a ser executada
void Escalonador::executar_prox_thread(REGS* r) {
    // obtendo id do processador
    int32_t id_processador = multiproc.obter_apicid();

    // Obtendo a thread atualmente em execução na lista de processos
    Thread& atual = threads[thread_em_execucao[id_processador]];

    if (!((thread_em_execucao[id_processador] == pid_idle) && (drivers_prontos.tamanho() == 0) &&
          (threads_prontas.tamanho() == 0) && (atual.estado == Processo::PRONTO))) {
        if (&atual != NULL) {
            // Em caso da thread estar no estado pronto(thread atual sofrendo preempção)
            if (atual.estado == Processo::PRONTO) {
                // salvando contexto (copiando os registradores da pilha para o PCB)
                memcpy((uint8_t*)&atual.registradores, (uint8_t*)r, sizeof(REGS));

                // colocando a thread de volta a lista de threads prontas
                if (atual.tipo == Processo::USUARIO) {
                    threads_prontas.adicionar(atual.pid);
                } else if (atual.tipo == Processo::DRIVER) {
                    drivers_prontos.adicionar(atual.pid);
                }
            }
            // Em caso de threads que executaram uma chamada bloqueante
            else if (atual.estado == Processo::ESPERANDO) {
                // salvando contexto
                memcpy((uint8_t*)&atual.registradores, (uint8_t*)r, sizeof(REGS));
            }
        }

        // declarando próxima thread
        Thread* prox;
        static uint32_t sched_rodada = 0;
        sched_rodada++;

        do {
            // Drivers first; user apps only after console port 80 is up (avoid boot race).
            const int32_t tem_driver = drivers_prontos.tamanho() > 0;
            const int32_t console_pronta = (&entregador.obter_porta(80) != NULL);
            const int32_t tem_user = threads_prontas.tamanho() > 0 && console_pronta;
            const int32_t prefer_user = tem_user && (!tem_driver || (sched_rodada % 2) == 0);

            if (tem_driver && !prefer_user) {
                thread_em_execucao[id_processador] = drivers_prontos[0];
                drivers_prontos.remover(0);
            } else if (tem_user) {
                thread_em_execucao[id_processador] = threads_prontas[0];
                threads_prontas.remover(0);
            } else {
                thread_em_execucao[id_processador] = pid_idle;
            }

            // obtendo próximo processo da fila
            prox = &threads[thread_em_execucao[id_processador]];

        } while (prox == NULL);

        // inicia a thread caso ela não tenha sido iniciada
        if ((prox->estado != Processo::PRONTO) && (prox->estado != Processo::FINALIZADO)) {
            // executando tarefa pela primeira vez
            prox->iniciar(r->eflags);
        }

        // alternando para próxima thread
        prox->alternar_para(r);
    }
}

// Método que adiciona processo a lista de processos prontos
void Escalonador::adicionar_thread_pronta(Thread t) {
    if (t.tipo == Processo::DRIVER) {
        drivers_prontos.adicionar(t.pid);
    } else {
        threads_prontas.adicionar(t.pid);
    }
}

// Altera o estado da thread para PRONTO
void Escalonador::acordar_thread(PID pid) {
    ////down no mutex
    down();

    Thread& t = threads[pid];

    if (&t != NULL) {
        if (t.estado == Processo::ESPERANDO) {
            // alterando o estado do thread destinatéria para pronto
            t.estado = Processo::PRONTO;

            // adicionando a lista de prontos
            adicionar_thread_pronta(t);
        }
    }

    // up no mutex
    up();
}

// Coloca thread atualmente em execução em estado de espera
void Escalonador::colocar_thread_atual_em_espera() {
    // obtendo instância da thread atual
    Thread& t_atual = threads[obter_pid_em_execucao()];

    // alterando estado para ESPERANDO
    t_atual.estado = Processo::ESPERANDO;
}

// adiciona uma mensagem a um processo
int32_t Escalonador::adicionar_mensagem(PID pid, Mensagem m) {
    int32_t ret = 0;

    // down no mutex
    down();

    Thread& t = threads[pid];

    if (&t != NULL) {
        // adicionando mensagem a lista
        t.adicionar_mensagem(m);

        // verificando se o processo está em estado de espera
        if (t.estado == Processo::ESPERANDO) {
            // alterando o estado do thread destinatéria para pronto
            t.estado = Processo::PRONTO;

            // adicionando a lista de prontos
            adicionar_thread_pronta(t);
        }

        ret = true;
    }

    // up no mutex
    up();

    return ret;
}

// obtem mensagem
Mensagem& Escalonador::obter_mensagem(PID pid, uint32_t porta, PID pid_responsavel) {
    Thread& t = threads[pid];

    if (&t != NULL) {
        // Obtendo última mensagem
        if (porta == MSG_QLQR_PORTA) {
            pid_responsavel = 0;
        }

        return t.obter_mensagem(pid_responsavel, porta);
    }
}

// Método que retorna processo pelo PID
Processo& Escalonador::obter_processo(PID pid) {
    return processos[pid];
}

Thread& Escalonador::obter_thread(PID pid) {
    return threads[pid];
}

// Retorna o pid do processo em execução no momento
PID Escalonador::obter_pid_em_execucao() {
    return thread_em_execucao[multiproc.obter_apicid()];
}

// Método para notificar o Escalonador da ocorrência de uma Exception
void Escalonador::notificar_exception(uint32_t int_no, REGS* r) {
    Thread& thread = threads[thread_em_execucao[multiproc.obter_apicid()]];
    Processo& atual = processos[thread.id_processo];
    eliminar_processo(atual);
    executar_prox_thread(r);
}

// Retorna 1 caso uma thread de um processo servidor (Driver) esteja em execução, e 0 caso não
// esteja
int32_t Escalonador::driver_em_execucao() {
    return threads[thread_em_execucao[multiproc.obter_apicid()]].tipo == Processo::DRIVER;
}

// Obtém lista de processos em memória
void Escalonador::obter_info(uint8_t* arq) {
    down();
    DESCRITOR descritor;
    char linha[150], buf[32];

    virtual_fs.abrir(arq, 'a', &descritor);

    for (int32_t i = 1; i < prox_pid; i++) {
        Processo& proc = processos[i];

        if (&proc != NULL) {
            struct Proc {
                PID pid;
                char nome[40];
                int32_t threads;
                int32_t tamanho;
            };

            Proc p;
            p.pid = proc.pid;
            p.threads = proc.threads.tamanho();

            memset(p.nome, ' ', 40);
            p.nome[39] = '\0';
            memcpy(p.nome, proc.nome, strlen(proc.nome));

            p.tamanho = 0;

            for (int32_t cont = 0; cont < proc.enderecos_fisicos.tamanho(); cont++) {
                if (proc.enderecos_fisicos[cont] != 0) {
                    p.tamanho += 4;
                }
            }

            virtual_fs.escrever(descritor, (char*)&p, sizeof(Proc));
        }
    }

    virtual_fs.fechar(descritor);

    up();
}
