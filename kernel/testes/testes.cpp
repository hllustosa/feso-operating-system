#include "hal/tipos.hpp"
#include "testes.h"
#include "hal/io.hpp"
#include "hal/mm.hpp"

using hal::MM_FLAGS_KERNEL;
using hal::MM_TAM_PAGINA;

Testes testes;

void Testes::inicializar() {
    DESCRITOR desc;
    virtual_fs.abrir("/testes", 'D', &desc);
    virtual_fs.fechar(desc);

    testar_mem_fisica();
    testar_mem_virtual();
    testar_escalonador();

#ifdef FESO_TESTES_BOOT
    hal::serial_escrever("TESTES_OK\n");
#endif
}

void Testes::testar_mem_fisica() {
    uint32_t blocos_alocados[10], erro[5] = {0, 0, 0, 0, 0};
    int32_t blocos_livres_ini, blocos_livres_fim, desc;

    virtual_fs.abrir("/testes/mem_fisica", 'a', &desc);

    blocos_livres_ini = mem_fisica.obter_blocos_livres();
    for (int32_t i = 0; i < 10; i++) {
        blocos_alocados[i] = mem_fisica.alocar(1);

        if ((blocos_alocados[i] % MM_TAM_PAGINA) != 0) {
            erro[0] = 1;
        }

        if (i > 0) {
            if (blocos_alocados[i] != (blocos_alocados[i - 1] + MM_TAM_PAGINA)) {
                erro[1] = 1;
            }
        }
    }

    blocos_livres_fim = mem_fisica.obter_blocos_livres();

    if (blocos_livres_ini != (blocos_livres_fim + 10)) {
        erro[2] = 1;
    }

    for (int32_t i = 0; i < 10; i++) {
        mem_fisica.desalocar(blocos_alocados[i], 1);
    }

    blocos_livres_fim = mem_fisica.obter_blocos_livres();
    if (blocos_livres_ini != blocos_livres_fim) {
        erro[3] = 1;
    }

    mem_fisica.desalocar(0x420042, 1);
    mem_fisica.desalocar(0x324212, 1);
    mem_fisica.desalocar(0, 1);

    blocos_livres_fim = mem_fisica.obter_blocos_livres();
    if (blocos_livres_ini != blocos_livres_fim) {
        erro[4] = 1;
    }

    char msg[100];

    for (int32_t i = 0; i < 5; i++) {
        switch (i) {
        case 0:
            memcpy(msg, "Alinhamento dos blocos ", 25);
            break;
        case 1:
            memcpy(msg, "Enderecos dos blocos ", 22);
            break;
        case 2:
            memcpy(msg, "Contabilizacao alocacao ", 25);
            break;
        case 3:
            memcpy(msg, "Contabilizacao desalocacao ", 28);
            break;
        case 4:
            memcpy(msg, "Contabilizacao desalocacao falsa ", 33);
            break;
        }

        virtual_fs.escrever(desc, msg, strlen(msg));
        virtual_fs.escrever(desc, " ", 1);

        if (erro[i]) {
            virtual_fs.escrever(desc, "erro\n", 6);
        } else {
            virtual_fs.escrever(desc, "ok\n", 4);
        }
    }

    virtual_fs.fechar(desc);
}

void Testes::testar_mem_virtual() {
    uint32_t pdir_atual, pdir_copia, pdir_atual_fisico;
    uint32_t pdir_aux, desc;
    uint32_t erro[4] = {0, 0, 0, 0};
    uint8_t msg[100];

    virtual_fs.abrir("/testes/mem_virtual", 'a', &desc);

    // backup do endereço físico
    pdir_atual_fisico = hal::mm_ler_page_directory();

    // criando nova pdir
    pdir_copia = mem_fisica.alocar(1);

    // mapeando em um endereço virtual auxiliar
    mem_virtual.mapear_page_table(pdir_copia, mem_virtual.pt_aux, MM_FLAGS_KERNEL);

    // obtendo pdir atual e clonando com recursive mapping
    pdir_atual = mem_virtual.obter_pdir();
    mem_virtual.clonar_diretorio(mem_virtual.pt_aux, (uint32_t*)pdir_atual, pdir_copia,
                                 MM_FLAGS_KERNEL);

    // alterando pdir
    mem_virtual.carregar_page_directory(pdir_copia);

    // obtendo pdir_atual
    pdir_aux = hal::mm_ler_page_directory();

    if (pdir_copia != pdir_aux) {
        erro[0] = 1;
    }

    for (int32_t i = 0; i < 3; i++) {
        uint32_t end_virtual, end_fisico;

        end_virtual = end_fisico = MM_TAM_PAGINA * i;
        mem_virtual.mapear_page_table_espaco_end(end_fisico, end_virtual, MM_FLAGS_KERNEL, mem_virtual.pt_aux);

        if (end_fisico != mem_virtual.obter_end_fisico(end_virtual)) {
            erro[i + 1] = 1;
        }

        // Escrevendo e lendo valor em endereço virtual recém mapeando
        // A inicialização do kernel pode falhar aqui, caso haja erro
        *((uint32_t*)end_virtual) = *((uint32_t*)end_virtual) + 0x42;
    }

    for (int32_t i = 0; i < 4; i++) {
        switch (i) {
        case 0:
            memcpy(msg, "Alteracao de page directory ", 29);
            break;
        case 1:
            memcpy(msg, "Mapeamento 1 ", 14);
            break;
        case 2:
            memcpy(msg, "Mapeamento 2 ", 14);
            break;
        case 3:
            memcpy(msg, "Mapeamento 3 ", 14);
            break;
        }

        virtual_fs.escrever(desc, msg, strlen(msg));
        virtual_fs.escrever(desc, " ", 1);

        if (erro[i]) {
            virtual_fs.escrever(desc, "erro\n", 6);
        } else {
            virtual_fs.escrever(desc, "ok\n", 4);
        }
    }

    virtual_fs.fechar(desc);

    // retornando ao pdir padrão
    mem_virtual.carregar_page_directory(pdir_atual_fisico);
    mem_fisica.desalocar(pdir_copia, 1);
    virtual_fs.fechar(desc);
}

void Testes::testar_escalonador() {
    DESCRITOR desc, desc_imagem, desc_imagem_falsa;
    PID pid, erro[4] = {0, 0, 0, 0};
    uint8_t msg[100], *imagem;

    virtual_fs.abrir("/testes/escalonador", 'a', &desc);

    virtual_fs.abrir("/modulos/editor.o", 'A', &desc_imagem);
    imagem = virtual_fs.obter_imagem(desc_imagem);
    virtual_fs.fechar(desc_imagem);

    pid = escalonador.prox_pid;
    escalonador.adicionar_processo("proc_teste", imagem, Processo::USUARIO, 0, NULL);

    if (escalonador.prox_pid != (pid + 1)) {
        erro[0] = 1;
    }

    Processo& p = escalonador.obter_processo(pid);

    if (&p != NULL) {
        testar_processo(p, desc);
        escalonador.eliminar_processo(p);
    } else {
        erro[1] = 1;
    }

    pid = escalonador.prox_pid;

    virtual_fs.abrir("/testes/arquivo_falos", 'a', &desc_imagem_falsa);
    imagem = virtual_fs.obter_imagem(desc_imagem_falsa);
    virtual_fs.fechar(desc_imagem_falsa);
    escalonador.adicionar_processo("proc_teste", imagem, Processo::USUARIO, 0, NULL);

    Processo& p2 = escalonador.obter_processo(pid);

    if (&p2 != NULL) {
        erro[2] = 1;
    }

    for (int32_t i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            memcpy(msg, "Incremento do PID ", 19);
            break;
        case 1:
            memcpy(msg, "Criacao do Processo ", 21);
            break;
        case 2:
            memcpy(msg, "Criacao do Processo falso ", 27);
            break;
        }

        virtual_fs.escrever(desc, msg, strlen(msg));
        virtual_fs.escrever(desc, " ", 1);

        if (erro[i]) {
            virtual_fs.escrever(desc, "erro\n", 6);
        } else {
            virtual_fs.escrever(desc, "ok\n", 4);
        }
    }

    virtual_fs.fechar(desc);
}

void Testes::testar_processo(Processo& p, DESCRITOR desc) {
    uint32_t qtd_threads_proc, qtd_threads_prontas, pdir_atual_fisico;
    PID pid_thread1, pid_thread2, pilha_thread1, pilha_thread2;
    uint32_t erro[4] = {0, 0, 0, 0};
    uint8_t msg[100], *imagem;

    qtd_threads_proc = p.threads.tamanho();
    qtd_threads_prontas = escalonador.threads_prontas.tamanho();

    pdir_atual_fisico = hal::mm_ler_page_directory();
    mem_virtual.carregar_page_directory(p.pdir);

    pid_thread1 = escalonador.adicionar_thread(p, p.entrada);
    Thread& thread1 = escalonador.obter_thread(pid_thread1);

    if (&thread1 != NULL) {
        pilha_thread1 = thread1.inicio_pilha;
        escalonador.eliminar_thread(thread1);

        pid_thread2 = escalonador.adicionar_thread(p, p.entrada);
        Thread& thread2 = escalonador.obter_thread(pid_thread2);

        if (&thread2 != NULL) {
            if (thread2.inicio_pilha != pilha_thread1) {
                erro[2] = 1;
            }

            escalonador.eliminar_thread(thread2);
        } else {
            erro[1] = 1;
        }
    } else {
        erro[1] = 1;
    }

    if (qtd_threads_proc != p.threads.tamanho()) {
        erro[0] = 1; // contabilização das threads
    }

    for (int32_t i = 0; i < 3; i++) {
        switch (i) {
        case 0:
            memcpy(msg, "contabilizacao dos threads ", 28);
            break;
        case 1:
            memcpy(msg, "Criacao de thread ", 19);
            break;
        case 2:
            memcpy(msg, "Enderecos das pilhas ", 22);
            break;
        }

        virtual_fs.escrever(desc, msg, strlen(msg));
        virtual_fs.escrever(desc, " ", 1);

        if (erro[i]) {
            virtual_fs.escrever(desc, "erro\n", 6);
        } else {
            virtual_fs.escrever(desc, "ok\n", 4);
        }
    }

    mem_virtual.carregar_page_directory(pdir_atual_fisico);
}
