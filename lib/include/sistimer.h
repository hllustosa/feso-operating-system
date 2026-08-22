#ifndef _SISTIMER
#define _SISTIMER

struct Bloco_Timer {
    int codigo;
    int pid;
    int param1;
    int param2;
};

struct Relogio {
    unsigned int hora;
    unsigned int min;
    unsigned int seg;
    unsigned int ms;
    unsigned int ms_dia;
    int bcd;
    int hora24;
};

void esperar(int milisegundos);
void obter_relogio(Relogio&);
double pit();
int rand();
void srand(unsigned int semente);

#endif