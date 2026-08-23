#ifndef _TESTE
#define _TESTE

#include "memoria.h"
#include "processo.h"
#include "mensagem.h"
#include "virtual_fs.h"

class Testes {
  public:
    void inicializar();
    void testar_mem_fisica();
    void testar_mem_virtual();
    void testar_escalonador();
    void testar_processo(Processo& p, DESCRITOR desc);
    void testar_entregador();
    void testar_vfs();
};

extern Testes testes;

#endif