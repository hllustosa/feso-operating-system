#ifndef KERNEL_SERVICOS_HPP
#define KERNEL_SERVICOS_HPP

#include "Memoria.h"
#include "Processo.h"
#include "Mensagem.h"
#include "Vfs.h"
#include "Testes.h"
#include "Syscall.h"

class Gdt;
class Idt;
class Irq;
class Multiproc;

extern volatile MemoriaFisica  mem_fisica;
extern volatile MemoriaVirtual mem_virtual;
extern volatile Escalonador    escalonador;
extern volatile Entregador     entregador;
extern volatile Vfs            vfs;
extern Testes                  testes;
extern Syscall                 syscall;
extern Gdt                     gdt;
extern Idt                     idt;
extern Irq                     irq;
extern volatile Multiproc      multiproc;

#endif
