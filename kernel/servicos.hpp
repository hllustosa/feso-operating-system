#ifndef KERNEL_SERVICOS_HPP
#define KERNEL_SERVICOS_HPP

#include "memoria.h"
#include "processo.h"
#include "mensagem.h"
#include "vfs.h"
#include "testes.h"
#include "syscall.h"

class Gdt;
class Idt;
class Irq;
class Multiproc;

extern volatile MemoriaFisica mem_fisica;
extern volatile MemoriaVirtual mem_virtual;
extern volatile Escalonador escalonador;
extern volatile Entregador entregador;
extern volatile Vfs vfs;
extern Testes testes;
extern Syscall syscall;
extern Gdt gdt;
extern Idt idt;
extern Irq irq;
extern volatile Multiproc multiproc;

#endif
