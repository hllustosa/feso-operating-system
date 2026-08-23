#ifndef HAL_BOOT_INFO_HPP
#define HAL_BOOT_INFO_HPP

#include "tipos.hpp"

namespace hal {

/* Tipo de região no mapa de memória (valores alinhados ao Multiboot no x86). */
constexpr uint32_t MEMORIA_TIPO_DISPONIVEL = 1;

/* Fim da memória convencional PC (1 MiB); regiões abaixo costumam ser reservadas. */
constexpr END_FISICO MEMORIA_LIMITE_CONVENCIONAL = 1024u * 1024u;

struct ModuloBoot {
    END_FISICO inicio;
    END_FISICO fim;
    const char* linha_comando;
};

struct RegiaoMemoria {
    END_FISICO endereco_base;
    size_t tamanho;
    uint32_t tipo;
};

struct InformacaoBoot {
    uint32_t memoria_inferior_kb;
    uint32_t memoria_superior_kb;
    const RegiaoMemoria* regioes;
    size_t qtd_regioes;
    const ModuloBoot* modulos;
    size_t qtd_modulos;

    /* Fim físico da imagem do kernel (símbolo do linker). */
    END_FISICO fim_kernel;

    /* Topo da pilha inicial do BSP (para TSS / esp0). */
    uint32_t endereco_pilha;

    /* Linha de comando do bootloader (pode ser vazia). */
    const char* linha_comando;

    /* argc/argv derivados da linha de comando (argv[0] = "kernel" se vazia). */
    int32_t argc;
    char** argv;

    const void* multiboot_bruto;
};

/*
 * Monta InformacaoBoot a partir do Multiboot bruto e dos símbolos do linker
 * (fim do kernel e pilha). Só o adaptador de boot da arquitetura deve chamar.
 * Também preenche argc/argv a partir da cmdline.
 */
InformacaoBoot boot_info_de_multiboot(const void* multiboot_bruto, END_FISICO fim_kernel,
                                      uint32_t endereco_pilha);

/* InformacaoBoot da sessão (preenchida em boot_entrada). Registra argc/argv do kmain. */
const InformacaoBoot& boot_info(int32_t argc, char** argv);

/* Só consulta o InformacaoBoot já montado (sem alterar argc/argv). */
const InformacaoBoot& boot_info();

} // namespace hal

/*
 * Ponto de entrada chamado pelo asm de boot (x86). Converte Multiboot e chama kmain.
 * Assinatura cdecl: (multiboot_bruto, fim_kernel, endereco_pilha).
 */
extern "C" void boot_entrada(void* multiboot_bruto, uint32_t fim_kernel, uint32_t endereco_pilha);

/* Entrada portável do kernel (implementada em kernel/main.cpp). */
int32_t kmain(int32_t argc, char** argv);

#endif
