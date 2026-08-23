#include "editor.hpp"
#include "io.h"
#include "sistema.h"

int32_t main(int32_t argc, char** args) {
    uint8_t arquivo[TAM_MAX_CAMINHO];
    uint8_t tecla;

    AreaDeTexto area(AREA_X_INI, AREA_Y_INI, AREA_X_FIM, AREA_Y_FIM);

    // o único parâmetro aceito é o caminho do arquivo a editar
    if (argc == 1) {
        memcpy(arquivo, args[0], strlen(args[0]) + 1);
    } else {
        memcpy(arquivo, ARQUIVO_PADRAO, strlen(ARQUIVO_PADRAO) + 1);
    }

    area.inicializar(arquivo);
    area.carregar_arquivo(arquivo);

    while (TRUE) {
        getchar(&tecla);

        area.executar_operacao(tecla);

        if (tecla == F1) {
            // F1: começar um texto vazio
            area.pos_x = 0;
            area.pos_y_texto = 0;
            area.pos_y_tela = 0;
            area.prim_linha_exibida = 0;
            area.texto.conteudo.limpar();
            area.texto.adicionar_linha();
            area.reescrever();
        } else if (tecla == F2) {
            area.salvar(arquivo);
        } else if (tecla == F3) {
            area.carregar_arquivo(arquivo);
        } else if (tecla == ESC) {
            break;
        }
    }

    sair();
}

//--------------------------------------------------------------------------------------------------------
/* Definições da classe AreaDeTexto */

AreaDeTexto::AreaDeTexto() {}

AreaDeTexto::AreaDeTexto(int16_t x_i, int16_t y_i, int16_t x_f, int16_t y_f) {
    carregar(x_i, y_i, x_f, y_f);
}

void AreaDeTexto::carregar(int16_t x_i, int16_t y_i, int16_t x_f, int16_t y_f) {
    x_ini = x_i;
    x_fim = x_f;
    y_ini = y_i;
    y_fim = y_f;

    colunas_max = x_fim - x_ini - 1;
    linhas_max = y_fim - y_ini - 1;

    pos_x = 0;
    pos_y_texto = 0;
    pos_y_tela = 0;
    prim_linha_exibida = 0;

    texto.adicionar_linha();
}

void AreaDeTexto::inicializar(char* titulo) {
    uint8_t fundo = VID_COLOR_PRETO;
    uint8_t cor = VID_COLOR_BRANCO;

    frame.criar_frame(x_ini, y_ini, VID_COLOR_PRETO, VID_COLOR_BRANCO, (x_fim - x_ini) + 1,
                      (y_fim - y_ini) + 1, dados);
    config_cursor(CURSOR_VISIVEL);
    posicionar_cursor(obter_x_abs(0), obter_y_abs(0));

    desenhar_barra_rolagem(LINHA_BARRA_INICIO);

    frame.escrever(titulo, fundo, cor, (LARGURA_TELA - strlen(titulo)) / 2, 0);
    frame.escrever(TEXTO_RODAPE, fundo, cor, COLUNA_RODAPE, frame.ult_linha);

    frame.atualizar();
}

/*
 * Lê o arquivo em blocos e reconstrói o texto aplicando cada byte como se
 * tivesse sido digitado, sem redesenhar a tela a cada caractere.
 */
void AreaDeTexto::carregar_arquivo(char* nome) {
    uint8_t bloco[TAM_BLOCO_DISCO];

    pos_x = 0;
    pos_y_texto = 0;
    pos_y_tela = 0;
    prim_linha_exibida = 0;

    texto.conteudo.limpar();
    texto.adicionar_linha();

    DESCRITOR arq = abrir(nome, VFS_MODO_ABRIR_EXISTENTE);

    if (arq > 0) {
        InfoArquivo info;
        obter_info_arq(arq, (char*)&info);

        while (true) {
            if (info.tamanho <= 0)
                break;

            int32_t qtd_bytes = (info.tamanho >= TAM_BLOCO_DISCO ? TAM_BLOCO_DISCO : info.tamanho);

            ler(arq, bloco, qtd_bytes);

            for (int32_t i = 0; i < qtd_bytes; i++) {
                executar_operacao_sem_redesenhar(bloco[i]);
            }

            info.tamanho -= qtd_bytes;
        }
    } else {
        arq = abrir(nome, VFS_MODO_ABRIR_OU_CRIAR);
    }

    fechar(arq);

    reescrever();
}

// Grava o texto no arquivo, uma linha por vez, terminada em '\n'.
void AreaDeTexto::salvar(char* nome) {
    DESCRITOR arq = abrir(nome, VFS_MODO_CRIAR);
    uint8_t bloco[TAM_BLOCO_DISCO];

    if (arq > 0) {
        for (int32_t i = 0; i < texto.tamanho(); i++) {
            Lista<uint8_t>& linha = texto[i];

            for (int32_t j = 0; j < linha.tamanho(); j++) {
                bloco[j] = linha[j];
            }

            bloco[linha.tamanho()] = '\n';

            escrever(arq, bloco, linha.tamanho() + 1);
        }

        fechar(arq);
    }
}

/*
 * Aplica a tecla ao texto e atualiza o cursor e a tela. Teclas fora das tratadas
 * aqui são ignoradas.
 */
void AreaDeTexto::executar_operacao(uint8_t c) {
    if (c == ENTER) {
        // divide a linha em duas
        texto.dividir_linha(pos_x, pos_y_texto, colunas_max);
        pos_x = 0;
        pos_y_tela++;
        pos_y_texto++;

        // rola a tela caso o cursor esteja na última linha disponível
        if (pos_y_tela + 1 > linhas_max) {
            pos_y_tela--;
            prim_linha_exibida++;
        }

        posicionar_cursor(obter_x_abs(pos_x), obter_y_abs(pos_y_tela));
        reescrever();
    } else if (c == BACKSPACE) {
        // com pos_y_texto em zero (cursor na 1ª linha) pos_x tem de ser maior que 0
        if (((pos_x == 0) && (pos_y_texto > 0)) || (pos_x > 0)) {
            if (pos_x > 0) {
                pos_x--;
            } else {
                // levar pos_x para o fim da linha anterior
                uint32_t tam = texto.conteudo[pos_y_texto - 1].tamanho();
                pos_x = (tam == 0) ? 0 : tam - 1;

                // unir linha atual com a linha anterior
                texto.unir_linhas(pos_y_texto, colunas_max);

                pos_y_tela--;
                pos_y_texto--;

                if (pos_y_tela < 0) {
                    pos_y_tela++;
                    prim_linha_exibida--;
                }
            }

            texto.remover_char(pos_x, pos_y_texto);
        } else if (texto[0].tamanho() > 0) {
            // primeiro caractere do texto
            texto.remover_char(pos_x, pos_y_texto);
        }

        posicionar_cursor(obter_x_abs(pos_x), obter_y_abs(pos_y_tela));
        reescrever();

    } else if (c == SETA_ESQ) {
        if (pos_x > 0) {
            pos_x--;
        } else if (pos_y_texto > 0) {
            // levar pos_x para o fim da linha anterior
            uint32_t tam_linha_anterior = texto[pos_y_texto - 1].tamanho();
            pos_x = (tam_linha_anterior == 0) ? 0 : tam_linha_anterior - 1;

            pos_y_texto--;
            pos_y_tela--;

            // ao atingir o começo da tela, rolar para cima
            if (pos_y_tela < 0) {
                pos_y_tela++;
                prim_linha_exibida--;
                reescrever();
            }
        }

        posicionar_cursor(obter_x_abs(pos_x), obter_y_abs(pos_y_tela));
    } else if (c == SETA_DIR) {
        // enquanto não atingir o fim da linha
        if (((pos_x + 1) <= texto[pos_y_texto].tamanho()) && ((pos_x + 1) < colunas_max)) {
            pos_x++;
        }
        // fim da linha: descer para a linha seguinte
        else if (texto.conteudo.tamanho() > pos_y_texto + 1) {
            pos_y_texto++;
            pos_y_tela++;
            pos_x = 0;

            // ao atingir o fim da tela, rolar para baixo
            if (pos_y_tela + 1 > linhas_max) {
                pos_y_tela--;
                prim_linha_exibida++;
                reescrever();
            }
        }
        posicionar_cursor(obter_x_abs(pos_x), obter_y_abs(pos_y_tela));
    } else if (c == SETA_PARA_CIMA) {
        if (pos_y_texto > 0) {
            pos_y_texto--;
            pos_y_tela--;

            if (pos_y_tela < 0) {
                pos_y_tela++;
                prim_linha_exibida--;
                reescrever();
            }

            uint32_t tam = texto[pos_y_texto].tamanho();

            if (pos_x > tam)
                pos_x = (tam == 0) ? 0 : tam - 1;
        }
        posicionar_cursor(obter_x_abs(pos_x), obter_y_abs(pos_y_tela));
    } else if (c == SETA_PARA_BAIXO) {
        if ((pos_y_texto + 1) < texto.conteudo.tamanho()) {
            pos_y_texto++;
            pos_y_tela++;

            if ((pos_y_tela + 1) > linhas_max) {
                pos_y_tela--;
                prim_linha_exibida++;
                reescrever();
            }

            uint32_t tam = texto[pos_y_texto].tamanho();
            if (pos_x > tam)
                pos_x = (tam == 0) ? 0 : tam - 1;

            posicionar_cursor(obter_x_abs(pos_x), obter_y_abs(pos_y_tela));
        }

    } else if (c >= CARACTERE_MIN && c <= CARACTERE_MAX) {
        // caractere comum: inserir na posição do cursor
        texto.adicionar_char(c, pos_x, pos_y_texto);
        pos_x++;

        // linha cheia: quebrar antes da última palavra
        if (pos_x + 1 > colunas_max) {
            uint32_t i = pos_x - 1;

            while ((texto.conteudo[pos_y_texto][i] != ' ') && (i > 0))
                i--;

            if (i != 0) {
                texto.dividir_linha(i + 1, pos_y_texto, colunas_max);
                pos_x = colunas_max - i - 1;
            } else {
                pos_x = 0;
            }

            pos_y_tela++;
            pos_y_texto++;

            // se a linha pos_y_texto não existe, acrescentá-la ao fim do texto
            if (pos_y_texto == texto.conteudo.tamanho()) {
                texto.adicionar_linha();
            }

            // ao passar da última linha da tela, rolar para baixo
            if (pos_y_tela + 1 > linhas_max) {
                pos_y_tela--;
                prim_linha_exibida++;
            }
        }

        posicionar_cursor(obter_x_abs(pos_x), obter_y_abs(pos_y_tela));
        reescrever();
    }
}

/*
 * Mesma lógica de executar_operacao(), sem mexer no cursor nem redesenhar. Usada
 * na carga do arquivo, em que só o fim do processo precisa aparecer na tela.
 */
void AreaDeTexto::executar_operacao_sem_redesenhar(uint8_t c) {
    if (c == ENTER) {
        texto.dividir_linha(pos_x, pos_y_texto, colunas_max);
        pos_x = 0;
        pos_y_tela++;
        pos_y_texto++;

        if (pos_y_tela + 1 > linhas_max) {
            pos_y_tela--;
            prim_linha_exibida++;
        }

    } else if (c == BACKSPACE) {
        if (((pos_x == 0) && (pos_y_texto > 0)) || (pos_x > 0)) {
            if (pos_x > 0) {
                texto.remover_char(pos_x, pos_y_texto);
                pos_x--;
            } else {
                pos_x = texto.conteudo[pos_y_texto - 1].tamanho() - 1;

                texto.unir_linhas(pos_y_texto, colunas_max);

                pos_y_tela--;
                pos_y_texto--;

                if (pos_y_tela < 0) {
                    pos_y_tela++;
                    prim_linha_exibida--;
                }
            }
        } else {
            // primeiro caractere do texto
            texto.remover_char(pos_x, pos_y_texto);
        }

    } else if (c == SETA_ESQ) {
        if (pos_x > 0) {
            pos_x--;
        } else if (pos_y_texto > 0) {
            uint32_t tam_linha_anterior = texto[pos_y_texto - 1].tamanho();
            pos_x = (tam_linha_anterior == 0) ? 0 : tam_linha_anterior - 1;

            pos_y_texto--;
            pos_y_tela--;

            if (pos_y_tela < 0) {
                pos_y_tela++;
                prim_linha_exibida--;
                reescrever();
            }
        }
    } else if (c == SETA_DIR) {
        if (((pos_x + 1) < texto[pos_y_texto].tamanho()) && ((pos_x + 1) < colunas_max)) {
            pos_x++;
        } else if (texto.conteudo.tamanho() > pos_y_texto + 1) {
            pos_y_texto++;
            pos_y_tela++;
            pos_x = 0;

            if (pos_y_tela + 1 > linhas_max) {
                pos_y_tela--;
                prim_linha_exibida++;
                reescrever();
            }
        }
    } else if (c == SETA_PARA_CIMA) {
        if (pos_y_texto > 0) {
            pos_y_texto--;
            pos_y_tela--;

            if (pos_y_tela < 0) {
                pos_y_tela++;
                prim_linha_exibida--;
                reescrever();
            }

            uint32_t tam = texto[pos_y_texto].tamanho();

            if (pos_x > tam)
                pos_x = (tam == 0) ? 0 : tam - 1;
        }
    } else if (c == SETA_PARA_BAIXO) {
        if ((pos_y_texto + 1) < texto.conteudo.tamanho()) {
            pos_y_texto++;
            pos_y_tela++;

            if ((pos_y_tela + 1) > linhas_max) {
                pos_y_tela--;
                prim_linha_exibida++;
                reescrever();
            }

            uint32_t tam = texto[pos_y_texto].tamanho();
            if (pos_x > tam)
                pos_x = (tam == 0) ? 0 : tam - 1;
        }

    } else if (c >= CARACTERE_MIN && c <= CARACTERE_MAX) {
        texto.adicionar_char(c, pos_x, pos_y_texto);
        pos_x++;
    }
}

/*
 * Redesenha a janela visível do texto. Linhas maiores que a área são quebradas
 * na última palavra, empurrando o excedente para a linha de baixo.
 */
void AreaDeTexto::reescrever() {
    Lista<uint8_t> linha_vazia;
    uint32_t i;
    uint32_t j;

    // varre as linhas a partir da primeira que aparece na tela
    for (i = prim_linha_exibida; i < linhas_max + prim_linha_exibida; i++) {
        // além do fim do texto, desenhar uma linha vazia
        Lista<uint8_t>* linha = (i < texto.conteudo.tamanho()) ? &texto[i] : &linha_vazia;

        // caracteres que excedem a largura descem para a linha inferior
        if (linha->tamanho() > colunas_max) {
            uint32_t pos_espaco;
            for (pos_espaco = linha->tamanho() - 2; pos_espaco > 0; pos_espaco--) {
                if ((*linha)[pos_espaco] == ' ')
                    break;
            }

            // linha sem espaço: quebrar no limite da largura
            if (pos_espaco == 0) {
                while (linha->tamanho() > colunas_max) {
                    // sendo a última linha, uma nova precisa ser criada
                    if ((i + 1) == texto.conteudo.tamanho()) {
                        texto.adicionar_linha();
                    }

                    // move o último caractere para o começo da linha inferior
                    texto.adicionar_char((*linha)[linha->tamanho() - 1], 0, i + 1);
                    texto.remover_char(linha->tamanho() - 1, i);

                    linha = &texto[i];
                }
            } else {
                uint32_t tam_ult_palavra = 0;
                while ((linha->tamanho() > colunas_max) || (*linha)[linha->tamanho() - 1] != ' ') {
                    if ((i + 1) == texto.conteudo.tamanho()) {
                        texto.adicionar_linha();
                    }

                    texto.adicionar_char((*linha)[linha->tamanho() - 1], 0, i + 1);
                    texto.remover_char(linha->tamanho() - 1, i);

                    linha = &texto[i];
                    tam_ult_palavra++;
                }

                // o cursor acompanha a palavra que desceu
                if (pos_y_texto == i) {
                    if ((colunas_max - pos_x) < tam_ult_palavra) {
                        pos_x = colunas_max - pos_x;
                        pos_y_texto++;

                        if (pos_y_tela + 1 < linhas_max) {
                            pos_y_tela++;
                        } else {
                            prim_linha_exibida++;
                            reescrever();
                        }

                        posicionar_cursor(obter_x_abs(pos_x), obter_y_abs(pos_y_tela));
                    }
                }
            }
        }

        for (j = 0; j < colunas_max; j++) {
            // sem caractere para imprimir, escrever espaço
            if ((i < texto.conteudo.tamanho()) && (j < linha->tamanho())) {
                frame.escrever((*linha)[j], VID_COLOR_PRETO, VID_COLOR_BRANCO, (j + 1),
                               i - prim_linha_exibida + 1);
            } else {
                frame.escrever(' ', VID_COLOR_PRETO, VID_COLOR_BRANCO, (j + 1),
                               i - prim_linha_exibida + 1);
            }
        }
    }

    // marcador proporcional à parte do texto já rolada
    int32_t linha_marcador =
        (int32_t)(((float)prim_linha_exibida / texto.conteudo.tamanho()) * ALTURA_BARRA_ROLAGEM) +
        1;
    desenhar_barra_rolagem(linha_marcador);

    frame.atualizar();
}

int16_t AreaDeTexto::obter_x_abs(int16_t x_rel) {
    return x_rel + x_ini + 1;
}

int16_t AreaDeTexto::obter_y_abs(int16_t y_rel) {
    return y_rel + y_ini + 1;
}

// Desenha a trilha da barra de rolagem e o marcador na linha indicada.
void AreaDeTexto::desenhar_barra_rolagem(int32_t linha_marcador) {
    int16_t celula_trilha = ((VID_COLOR_PRETO & MASCARA_COR) << DESLOC_COR_FUNDO) |
                            ((VID_COLOR_BRANCO & MASCARA_COR) << DESLOC_COR_TEXTO) |
                            GLIFO_TRILHA_ROLAGEM;

    for (int32_t i = LINHA_BARRA_INICIO; i <= ALTURA_BARRA_ROLAGEM; i++) {
        dados[i * frame.qtd_colunas + COLUNA_BARRA_ROLAGEM] = celula_trilha;
    }

    int16_t celula_marcador = ((VID_COLOR_PRETO & MASCARA_COR) << DESLOC_COR_FUNDO) |
                              ((VID_COLOR_BRANCO & MASCARA_COR) << DESLOC_COR_TEXTO) |
                              GLIFO_MARCADOR_ROLAGEM;

    dados[linha_marcador * frame.qtd_colunas + COLUNA_BARRA_ROLAGEM] = celula_marcador;
}

//--------------------------------------------------------------------------------------------------------
/* Definições da classe Texto */

void Texto::adicionar_linha() {
    Lista<uint8_t> nova_linha;
    conteudo.adicionar(nova_linha);
}

void Texto::remover_char(uint32_t pos_x, uint32_t pos_y) {
    conteudo[pos_y].remover(pos_x);
}

void Texto::adicionar_char(uint8_t c, uint32_t pos_x, uint32_t pos_y) {
    conteudo[pos_y].adicionar_em(pos_x, c);
}

// Move o trecho a partir de pos_x para uma nova linha, logo abaixo de pos_y.
void Texto::dividir_linha(uint32_t pos_x, uint32_t pos_y, uint32_t tam_max) {
    Lista<uint8_t> nova_linha;
    Lista<uint8_t>& linha = conteudo[pos_y];

    uint32_t tam_ini = linha.tamanho();
    for (uint32_t i = pos_x; i < tam_ini; i++) {
        uint8_t caractere = linha[pos_x];
        linha.remover(pos_x);
        nova_linha.adicionar(caractere);
    }

    conteudo.adicionar_em(pos_y + 1, nova_linha);
}

/*
 * Puxa os caracteres da linha pos_linha para o fim da linha de cima, até
 * preenchê-la. A linha de baixo é removida se ficar vazia.
 */
void Texto::unir_linhas(uint32_t pos_linha, uint32_t tam_max) {
    Lista<uint8_t>* linha_superior = &conteudo[pos_linha - 1];
    Lista<uint8_t>* linha = &conteudo[pos_linha];

    // linha de cima já cheia: abre espaço removendo o último caractere
    if (linha_superior->tamanho() == tam_max) {
        linha_superior->remover(linha_superior->tamanho() - 1);
    }

    while ((linha_superior->tamanho() < tam_max) && (linha->tamanho() > 0)) {
        linha_superior->adicionar((*linha)[0]);
        linha->remover(0);
    }

    conteudo.remover(pos_linha - 1);
    conteudo.adicionar_em(pos_linha - 1, *linha_superior);

    conteudo.remover(pos_linha);

    if (linha->tamanho() > 0)
        conteudo.adicionar_em(pos_linha, *linha);
}

Lista<uint8_t>& Texto::operator[](uint32_t indice) {
    return conteudo[indice];
}

int32_t Texto::tamanho() {
    return conteudo.tamanho();
}

//--------------------------------------------------------------------------------------------------------
/* Definições da classe Frame */

// Preenche o buffer e desenha a moldura de linha dupla em volta da área.
void Frame::criar_frame(int32_t x, int32_t y, uint8_t cor_fundo, uint8_t cor_margem,
                        int32_t tam_colunas, int32_t tam_linhas, int16_t* buffer) {
    fundo = cor_fundo;
    cor = cor_margem;
    pos_x = x;
    pos_y = y;
    qtd_linhas = tam_linhas;
    qtd_colunas = tam_colunas;
    ult_linha = qtd_linhas - 1;
    ult_coluna = qtd_colunas - 1;
    dados = buffer;

    int16_t celula = (fundo << DESLOC_COR_FUNDO) | (cor << DESLOC_COR_TEXTO) | ' ';
    memsetw(dados, celula, TAM_BUFFER_VIDEO);

    celula = montar_celula(fundo, cor, GLIFO_BORDA_HORIZONTAL);
    for (int32_t i = 1; i < qtd_colunas - 1; i++) {
        dados[0 * qtd_colunas + i] = celula;
        dados[ult_linha * qtd_colunas + i] = celula;
    }

    celula = montar_celula(fundo, cor, GLIFO_BORDA_VERTICAL);
    for (int32_t i = 1; i < qtd_linhas - 1; i++) {
        dados[i * qtd_colunas + 0] = celula;
        dados[i * qtd_colunas + ult_coluna] = celula;
    }

    dados[0] = montar_celula(fundo, cor, GLIFO_CANTO_SUP_ESQ);
    dados[ult_linha * qtd_colunas] = montar_celula(fundo, cor, GLIFO_CANTO_INF_ESQ);
    dados[ult_coluna] = montar_celula(fundo, cor, GLIFO_CANTO_SUP_DIR);
    dados[ult_linha * qtd_colunas + ult_coluna] = montar_celula(fundo, cor, GLIFO_CANTO_INF_DIR);

    esc_mem_video(dados, x, y, x + qtd_colunas - 1, y + qtd_linhas - 1);
}

void Frame::escrever(const char* texto, uint8_t cor_fundo, uint8_t cor_texto, int32_t x,
                     int32_t y) {
    size_t tam = strlen(texto);
    int32_t pos = y * qtd_colunas + x;

    for (size_t i = 0; i < tam; i++) {
        dados[pos++] = montar_celula(cor_fundo, cor_texto, texto[i]);
    }
}

void Frame::escrever(char c, uint8_t cor_fundo, uint8_t cor_texto, int32_t x, int32_t y) {
    int32_t pos = y * qtd_colunas + x;
    dados[pos] = montar_celula(cor_fundo, cor_texto, c);
}

void Frame::atualizar() {
    esc_mem_video(dados, pos_x, pos_y, pos_x + qtd_colunas - 1, pos_y + qtd_linhas - 1);
}

int16_t Frame::montar_celula(uint8_t cor_fundo, uint8_t cor_texto, uint8_t caractere) {
    return ((cor_fundo & MASCARA_COR) << DESLOC_COR_FUNDO) |
           ((cor_texto & MASCARA_COR) << DESLOC_COR_TEXTO) | caractere;
}
