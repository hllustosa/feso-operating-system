#ifndef _LOADER_H
#define _LOADER_H

#include "lista.h"

// Tipos de seções em um arquivo ELF
#define SF_ZERO 0x10  // BSS
#define SF_LOAD 0x08  // carregar do arquivo
#define SF_READ 0x04  // readable
#define SF_WRITE 0x02 // writable
#define SF_EXEC 0x01  // executável
#define SF_BSS (SF_ZERO | SF_READ | SF_WRITE)

/**
 *Estrutura do cabeçalho do arquivo ELF. Valores especficados em: https://wiki.osdev.org/ELF
 */
typedef struct ELF_FILE {
    uint8_t magic[4];
    uint8_t bitness;
    uint8_t endian;
    uint8_t ver_1;
    uint8_t res[9];
    uint16_t file_type;
    uint16_t machine;
    uint32_t ver_2;
    uint32_t entry;
    uint32_t phtab_offset;
    uint32_t shtab_offset;
    uint32_t flags;
    uint16_t file_hdr_size;
    uint16_t phtab_ent_size;
    uint16_t num_phs;
    uint16_t shtab_ent_size;
    uint16_t num_shs;
    uint16_t shstrtab_index;
} __attribute__((packed));

typedef ELF_FILE ELF_FILE_T;

/**
 *Estrutura do cabeçalho de um segmento de arquivo ELF.
 */
struct ELF_SEG {
    uint32_t type;
    uint32_t offset;
    uint32_t virt_adr;
    uint32_t phys_adr;
    uint32_t disk_size;
    uint32_t mem_size;
    uint32_t flags;
    uint32_t align;
} __attribute__((packed));

typedef ELF_SEG ELF_SEG_T;

/**
 *Estrutura do cabeçalho de um seção de um arquivo ELF.
 */
struct ELF32_SHDR_S {
    uint32_t sh_name;      /*!<Nome da seção.*/
    uint32_t sh_type;      /*!<Tipo da seção.*/
    uint32_t sh_flags;     /*!<Flags.*/
    uint32_t sh_addr;      /*!<Endereço virtual para execução.*/
    uint32_t sh_offset;    /*!<Offset da seção dentro do arquivo.*/
    uint32_t sh_size;      /*!<Tamanho da seção em bytes.*/
    uint32_t sh_link;      /*!<Link para outra seção.*/
    uint32_t sh_info;      /*!<Informações Adicionais.*/
    uint32_t sh_addralign; /*!<Alinhamento da seção.*/
    uint32_t sh_entsize;   /*!<Tamanho do registro.*/
};

typedef ELF32_SHDR_S ELF32_SHDR;
/**
 *Função para carregamento de arquivos elf.
 */
Lista<ELF_SEG_T> load_elf_exec(uint8_t* imagem, uint32_t* ponto_entrada,
                               Lista<ELF_SEG_T> secoes);

#endif
