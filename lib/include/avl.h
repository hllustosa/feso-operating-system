#ifndef _AVL
#define _AVL

//#define MAIOR(X,Y) X>Y?X:Y
#include "sistema.h"
#include "util.h"

//========================================================================================================================
//árvore AVL

template <class T> class Avl {
    int32_t altura;
    uint32_t indice;

    Avl<T>* esq;
    Avl<T>* dir;

    Avl<T>* rot_esq();
    Avl<T>* rot_dir();
    Avl<T>* rot_esq_dir();
    Avl<T>* rot_dir_esq();

  public:
    T* elemento;
    uint32_t qtd_itens;

    static Avl<T>* inserir(Avl<T>** arv, uint32_t indice, T elemento);
    static Avl<T>* remover(Avl<T>* arv, uint32_t indice);
    static Avl<T>* maximo(Avl<T>* arv);
    static Avl<T>* minimo(Avl<T>* arv);
    static Avl<T>* obter_elemento(Avl<T>* arv, uint32_t indice);

    static void dump(Avl<T>* arv, int32_t n);
};

template <class T> static void Avl<T>::dump(Avl<T>* arv, int32_t n) {
    if (arv != NULL) {
        for (int32_t i = 0; i <= n; i++) {
            my_printf("--");
        }
        my_printf(" %d\n", arv->indice);

        Avl<T>::dump(arv->esq, n + 1);
        Avl<T>::dump(arv->dir, n + 1);
    }
}

template <class T> Avl<T>* Avl<T>::rot_esq() {
    Avl<T>* arv;
    arv = this->esq;
    this->esq = arv->dir;
    arv->dir = this;

    uint32_t alt1 = MAIOR(this->esq != NULL ? this->esq->altura : -1,
                          this->dir != NULL ? this->dir->altura : -1);
    this->altura = alt1 + 1;
    uint32_t alt2 = MAIOR(arv->esq != NULL ? arv->esq->altura : -1, this->altura);
    arv->altura = alt2 + 1;

    return arv;
}

template <class T> Avl<T>* Avl<T>::rot_dir() {
    Avl<T>* arv;

    arv = this->dir;
    this->dir = arv->esq;
    arv->esq = this;

    int32_t alt1 = MAIOR(this->esq != NULL ? this->esq->altura : -1,
                         this->dir != NULL ? this->dir->altura : -1);
    this->altura = alt1 + 1;

    int32_t alt2 = MAIOR(arv->dir != NULL ? arv->dir->altura : -1, this->altura);
    arv->altura = alt2 + 1;

    return arv;
}

template <class T> Avl<T>* Avl<T>::rot_esq_dir() {
    this->dir = this->dir->rot_esq();
    return this->rot_dir();
}

template <class T> Avl<T>* Avl<T>::rot_dir_esq() {
    this->esq = this->esq->rot_dir();
    return this->rot_esq();
}

template <class T> static Avl<T>* Avl<T>::maximo(Avl<T>* arv) {
    if (arv == NULL) {
        return NULL;
    } else if (arv->dir == NULL) {
        return arv;
    } else {
        return Avl<T>::maximo(arv->dir);
    }
}

template <class T> static Avl<T>* Avl<T>::minimo(Avl<T>* arv) {
    if (arv == NULL) {
        return NULL;
    } else if (arv->esq == NULL) {
        return arv;
    } else {
        return Avl<T>::minimo(arv->esq);
    }
}

template <class T> static Avl<T>* Avl<T>::inserir(Avl<T>** arv, uint32_t indice, T elemento) {
    // inserindo em nó  folha
    if ((*arv) == NULL) {
        (*arv) = (Avl<T>*)malloc(sizeof(struct Avl<T>));
        (*arv)->elemento = (T*)malloc(sizeof(T));
        *(*arv)->elemento = elemento;
        (*arv)->indice = indice;
        (*arv)->altura = 0;
        (*arv)->esq = (*arv)->dir = NULL;
    } else if (indice < (*arv)->indice) {
        // inserindo na subárvore da esquerda, caso o índice a ser inserido
        // seja menor que o índice da né raéz da subárvore atual
        (*arv)->esq = Avl<T>::inserir(&(*arv)->esq, indice, elemento);

        // verificando se a inserção deixou a árvore desbalanceada
        if ((((*arv)->esq != NULL ? (*arv)->esq->altura : -1) -
             ((*arv)->dir != NULL ? (*arv)->dir->altura : -1)) == 2) {
            if (indice < (*arv)->esq->indice)
                (*arv) = (*arv)->rot_esq();
            else
                (*arv) = (*arv)->rot_dir_esq();
        }
    } else if (indice > (*arv)->indice) {
        // inserindo na subárvore da direta, caso o índice a ser inserido
        // seja maior que o índice da né raéz da subárvore atual
        (*arv)->dir = Avl<T>::inserir(&(*arv)->dir, indice, elemento);

        // verificando se a inserção deixou a árvore desbalanceada
        if ((((*arv)->dir != NULL ? (*arv)->dir->altura : -1) -
             ((*arv)->esq != NULL ? (*arv)->esq->altura : -1)) == 2) {
            if (indice > (*arv)->dir->indice)
                (*arv) = (*arv)->rot_dir();
            else
                (*arv) = (*arv)->rot_esq_dir();
        }
    }

    int32_t aux = MAIOR((*arv)->esq != NULL ? (*arv)->esq->altura : -1,
                        (*arv)->dir != NULL ? (*arv)->dir->altura : -1);
    (*arv)->altura = aux + 1;

    return (*arv);
}

template <class T> static Avl<T>* Avl<T>::remover(Avl<T>* arv, uint32_t indice) {
    if (arv == NULL) {
        return arv;
    } else if (arv->indice < indice) {
        arv->dir = Avl<T>::remover(arv->dir, indice);

        if (((arv->dir != NULL ? arv->dir->altura : -1) -
             (arv->esq != NULL ? arv->esq->altura : -1)) == 2) {
            if (indice > arv->dir->indice)
                arv = arv->rot_dir();
            else
                arv = arv->rot_esq_dir();
        }
    } else if (arv->indice > indice) {
        arv->esq = Avl<T>::remover(arv->esq, indice);

        if ((arv->esq != NULL ? arv->esq->altura : -1) -
                (arv->dir != NULL ? arv->dir->altura : -1) ==
            2) {
            if (indice < arv->esq->indice)
                arv = arv->rot_esq();
            else
                arv = arv->rot_dir_esq();
        }
    } else if (arv->indice == indice) {
        if (arv->esq == NULL) {
            Avl<T>* ptr = arv->dir;
            free(arv);
            return ptr;
        } else if (arv->dir == NULL) {
            Avl<T>* ptr = arv->esq;
            free(arv);
            return ptr;
        } else {
            Avl<T>* min = Avl<T>::minimo(arv->dir);
            arv->indice = min->indice;
            arv->elemento = min->elemento;

            arv->dir = Avl<T>::remover(arv->dir, min->indice);

            if (((arv->dir != NULL ? arv->dir->altura : -1) -
                 (arv->esq != NULL ? arv->esq->altura : -1)) == 2) {
                if (indice > arv->dir->indice)
                    arv = arv->rot_dir();
                else
                    arv = arv->rot_esq_dir();
            }
        }
    }

    uint32_t aux =
        MAIOR(arv->esq != NULL ? arv->esq->altura : -1, arv->dir != NULL ? arv->dir->altura : -1);
    arv->altura = aux + 1;

    return arv;
}

template <class T> static Avl<T>* Avl<T>::obter_elemento(Avl<T>* arv, uint32_t indice) {
    if (arv == NULL) {
        return NULL;
    } else if (arv->indice == indice) {
        return arv;
    } else if (indice < arv->indice) {
        return Avl<T>::obter_elemento(arv->esq, indice);
    } else {
        return Avl<T>::obter_elemento(arv->dir, indice);
    }
}

//========================================================================================================================
// Arvore
template <class T> class Arvore {
    Avl<T>* arvore;

  public:
    void adicionar(uint32_t chave, T item);
    void remover(uint32_t chave);
    T& operator[](uint32_t chave);
    void dump();
};

template <class T> void Arvore<T>::adicionar(uint32_t chave, T item) {
    Avl<T>::inserir(&arvore, chave, item);
}

template <class T> void Arvore<T>::remover(uint32_t chave) {
    arvore = Avl<T>::remover(arvore, chave);
}

template <class T> T& Arvore<T>::operator[](uint32_t chave) {
    Avl<T>* arv = Avl<T>::obter_elemento(arvore, chave);

    if (arv == NULL) {
        T* ret = NULL;
        return *ret;
    } else {
        return *arv->elemento;
    }
}

template <class T> void Arvore<T>::dump() {
    Avl<T>::dump(arvore, 0);
}

#endif
