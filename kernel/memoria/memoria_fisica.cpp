#include "memoria_fisica.hpp"
#include "virtual_fs.h"
#include "util.h"
#include "hal/mm.hpp"
#include "hal/boot_info.hpp"
#include "hal/constants.hpp"

using hal::fis_de_virt;
using hal::MEMORIA_LIMITE_CONVENCIONAL;
using hal::MEMORIA_TIPO_DISPONIVEL;
using hal::MM_TAM_PAGINA;
using hal::POS_INICIAL_KERNEL;
using hal::virt_de_fisico;

namespace {

constexpr uint32_t TAM_BLOC = MM_TAM_PAGINA;
/* Um byte do bitmap cobre 8 páginas → passo de endereço entre índices de byte. */
constexpr uint32_t TAM_BLOC32 = 8 * MM_TAM_PAGINA;

} // namespace

MemoriaFisica mem_fisica;

/*
 * Monta o bitmap na memória após o kernel/módulos.
 * Usa a primeira região disponível acima de MEMORIA_LIMITE_CONVENCIONAL.
 * O bitmap precisa caber na janela de identidade já mapeada no bootstrap.
 */
void MemoriaFisica::inicializar(const InformacaoBoot& info) {
    uint32_t end_final_modulos = 0;
    uint32_t comprimento_regiao = 0;
    uint32_t end_fim_kernel = static_cast<uint32_t>(info.fim_kernel);
    pos_x_ult_bloco = 0;
    pos_y_ult_bloco = 0;
    mutex = 0;
    id_dono = -1;
    rec_num = 4;

    for (size_t i = 0; i < info.qtd_regioes; i++) {
        if ((info.regioes[i].tipo == MEMORIA_TIPO_DISPONIVEL) &&
            (info.regioes[i].endereco_base >= MEMORIA_LIMITE_CONVENCIONAL)) {
            comprimento_regiao = static_cast<uint32_t>(info.regioes[i].tamanho);
            break;
        }
    }

    if (info.qtd_modulos > 0) {
        end_final_modulos = info.modulos[info.qtd_modulos - 1].fim;
    }

    inicio = (end_fim_kernel > end_final_modulos ? end_fim_kernel : end_final_modulos) +
             POS_INICIAL_KERNEL;
    inicio = (inicio + TAM_BLOC);
    inicio = inicio + TAM_BLOC - (inicio % TAM_BLOC);

    tamanho = (comprimento_regiao - end_fim_kernel);

    memoria = (uint8_t*)(inicio) + TAM_BLOC;

    int32_t num_bits_necessario = blocos_livres = tamanho / TAM_BLOC;
    tamanho_bitmap = num_bits_necessario / 8;

    memset(memoria, 0, tamanho_bitmap);

    if (tamanho_bitmap / TAM_BLOC <= 0) {
        alocar(1);
    } else {
        alocar(tamanho_bitmap / TAM_BLOC);
    }
}

/*
 * Primeira sequência de tam bits livres no bitmap → marca ocupado e devolve o físico.
 * Sem frames suficientes (ou falha na busca): retorna 0.
 */
void* MemoriaFisica::alocar(uint32_t tam) {
    if (blocos_livres < tam) {
        return (void*)0;
    }

    blocos_livres -= tam;

    int32_t qtd_livres_seguidos = 0;
    int32_t pos_x = 0;
    int32_t pos_y = 0;
    uint8_t achou = 0;

    for (int32_t i = 0; i < (int32_t)tamanho_bitmap && !achou; i++) {
        uint32_t valor = (uint32_t)memoria[i];

        for (int32_t j = 0; j < 8; j++) {
            if (obter_estado_bit(valor, j) != 0) {
                qtd_livres_seguidos = 0;
                continue;
            }

            if (qtd_livres_seguidos == 0) {
                pos_x = i;
                pos_y = j;
            }
            qtd_livres_seguidos++;

            if (qtd_livres_seguidos >= (int32_t)tam) {
                achou = 1;
                break;
            }
        }
    }

    if (!achou) {
        return (void*)0;
    }

    uint32_t pos = (uint32_t)(pos_x * 8 + pos_y);
    for (uint32_t n = 0; n < tam; n++, pos++) {
        setar_byte(&memoria[pos / 8], pos % 8, 1);
    }

    return (void*)fis_de_virt(inicio + pos_x * TAM_BLOC32 + pos_y * TAM_BLOC);
}

/*
 * Converte físico → índice no bitmap e limpa os bits correspondentes.
 */
void MemoriaFisica::desalocar(void* end, uint32_t num_blocos) {
    if ((end != 0) && (((uint32_t)end % MM_TAM_PAGINA) == 0)) {
        uint32_t aux = virt_de_fisico((END_FISICO)end) - inicio;
        uint32_t pos_y = (aux % TAM_BLOC32) / TAM_BLOC;
        uint32_t pos_x = (aux - pos_y * TAM_BLOC) / TAM_BLOC32;
        uint32_t pos = pos_x * 8 + pos_y;

        for (uint32_t i = 0; i < num_blocos; i++) {
            setar_byte(&memoria[pos / 8], pos % 8, 0);
            pos++;
            blocos_livres++;
        }
    }
}

/*
 * Grava "tamanho_total bytes_livres" no arquivo VFS indicado.
 */
void MemoriaFisica::obter_info(char* arq) {
    DESCRITOR descritor;
    char linha[150];

    virtual_fs.abrir(arq, 'a', &descritor);

    strcat(linha, itoa(tamanho, 10));
    strcat(linha, " ");
    strcat(linha, itoa(blocos_livres * TAM_BLOC, 10));
    strcat(linha, "\n");

    virtual_fs.escrever(descritor, linha, strlen(linha));

    virtual_fs.fechar(descritor);
}

int32_t MemoriaFisica::obter_blocos_livres() {
    return blocos_livres;
}
