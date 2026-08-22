#ifndef _MULTIBOOT
#define _MULTIBOOT

#include "hal/tipos.hpp"

/**
 * Estrutura utilizadas pelo GRUB.
 */
typedef struct ELF_SECTION_HEADER_TABLE {
    uint32_t num;
    uint32_t size;
    uint32_t addr;
    uint32_t shndx;
};

/**
 * Estrutura utilizadas pelo GRUB.
 */
typedef struct AOUT_SYMBOL_TABLE {
    uint32_t tabsize;
    uint32_t strsize;
    uint32_t addr;
    uint32_t reserved;
};

/**
 * Estrutura que contém informações sobre a memória obtidas pelo GRUB.
 */
struct MULTIBOOT_INFO {
    uint32_t flags;
    uint32_t mem_lower;
    uint32_t mem_upper;
    uint32_t boot_device;
    uint32_t cmdline;
    uint32_t mods_count;
    uint32_t mods_addr;
    union {
        AOUT_SYMBOL_TABLE aout_sym;
        ELF_SECTION_HEADER_TABLE elf_sec;
    } u;
    uint32_t mmap_length;
    uint32_t mmap_addr;
};

/**
 * Estrutura do mapa de memória gerado pelo GRUB.
 */
typedef struct MULTIBOOT_MEMORY_MAP {
    uint32_t size;
    uint32_t base_addr_low, base_addr_high;
    uint32_t length_low, length_high;
    uint32_t type;

} multiboot_memory_map_t;

typedef struct MULTIBOOT_MEMORY_MAP MULTIBOOT_MEMORY_MAP;

/**
 * Estrutura que armazena informações dos módulos carregados pelo GRUB.
 */
struct MULTIBOOT_MOD_LIST {
    uint32_t mod_start; /*!<Posição inicial de memória usada pelo módulo.*/
    uint32_t mod_end;   /*!<Posição final de memória usada pelo módulo.*/
    uint32_t cmdline;   /*!<Linha de comando usada pelo módulo.*/
    uint32_t pad;       /*!<Enchimento.*/
};
typedef struct MULTIBOOT_MOD_LIST MULTIBOOT_MOD_LIST_T;

#endif
