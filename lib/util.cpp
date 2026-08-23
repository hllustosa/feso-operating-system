#include "util.h"

// Limites do expoente binário de um double IEEE 754 de 64 bits (equivalentes a
// DBL_MIN_EXP e DBL_MAX_EXP de <float.h>). Usados por strtod para rejeitar
// expoentes fora da faixa representável.
constexpr int32_t DOUBLE_EXPOENTE_MIN = -1021;
constexpr int32_t DOUBLE_EXPOENTE_MAX = 1024;

// Buffers estáticos de conversão numérica: 32 bytes cobrem o maior int32_t em
// base 2 (31 dígitos + sinal + terminador).
constexpr size_t TAM_BUFFER_CONVERSAO = 32;

// Última posição utilizável do buffer de conversão: os dígitos são escritos de
// trás para frente a partir dela, deixando o byte final como terminador.
constexpr int32_t POS_INICIAL_CONVERSAO = static_cast<int32_t>(TAM_BUFFER_CONVERSAO) - 2;

constexpr int32_t BASE_DECIMAL = 10;

void Recurso::down() {}

void Recurso::up() {}

int32_t MAIOR(int32_t a, int32_t b) {
    return a > b ? a : b;
}

uint8_t* memcpy(uint8_t* dest, uint8_t* src, size_t count) {
    size_t i;
    for (i = 0; i < count; i++) {
        dest[i] = src[i];
    }
    return dest;
}

// comparação de strings
int32_t strcmp(const char* s1, const char* s2) {
    while (*s1 == *s2++) {
        if (*s1++ == 0) {
            return (0);
        }
    }
    return (*(const uint8_t*)s1 - *(const uint8_t*)(s2 - 1));
}

uint8_t* memset(uint8_t* dest, uint8_t val, size_t count) {
    size_t i;
    for (i = 0; i < count; i++) {
        dest[i] = val;
    }
    return dest;
}

uint16_t* memsetw(uint16_t* dest, uint16_t val, size_t count) {
    size_t i;
    for (i = 0; i < count; i++) {
        dest[i] = val;
    }
    return dest;
}

size_t strlen(const char* str) {
    size_t i = 0;
    while (str[i] != '\0') {
        i++;
    }
    return i;
}

char* strtok(char* s, const char* delim) {
    const char* spanp;
    int32_t c, sc;
    char* tok;
    static char* last;

    if (s == NULL && (s = last) == NULL) {
        return (NULL);
    }

    /*
     * Pula delimitadores iniciais (equivalente a s += strspn(s, delim)).
     */
cont:
    c = *s++;
    for (spanp = delim; (sc = *spanp++) != 0;) {
        if (c == sc) {
            goto cont;
        }
    }

    if (c == 0) { // sem caracteres que não sejam delimitadores
        last = NULL;
        return (NULL);
    }
    tok = s - 1;

    /*
     * Percorre o token (busca delimitadores; equivalente a s += strcspn(s, delim)).
     * delim deve terminar em NUL; também paramos ao encontrá-lo.
     */
    for (;;) {
        c = *s++;
        spanp = delim;
        do {
            if ((sc = *spanp++) == c) {
                if (c == 0) {
                    s = NULL;
                } else {
                    s[-1] = 0;
                }
                last = s;
                return (tok);
            }
        } while (sc != 0);
    }
}

char* strcat(char* dest, char* src) {
    size_t i, j;
    for (i = 0; dest[i] != '\0'; i++) {
        ;
    }

    for (j = 0; src[j] != '\0'; j++) {
        dest[i + j] = src[j];
    }

    dest[i + j] = '\0';
    return dest;
}

char* itoa(int32_t val, int32_t base) {
    static char buf[TAM_BUFFER_CONVERSAO] = {0};

    int32_t i = POS_INICIAL_CONVERSAO;
    int32_t negativo = 0;

    if (val < 0) {
        negativo = 1;
        val *= -1;
    }

    if (val > 0) {
        for (; val && i; --i, val /= base) {
            buf[i] = "0123456789ABCDEF"[val % base];
        }
    } else {
        buf[i--] = '0';
    }

    if (negativo) {
        buf[i--] = '-';
    }

    return &buf[i + 1];
}

char* itoa2(int32_t val, int32_t base, char* buf) {
    int32_t i = POS_INICIAL_CONVERSAO;
    int32_t negativo = 0;

    if (val < 0) {
        negativo = 1;
        val *= -1;
    }

    if (val > 0) {
        for (; val && i; --i, val /= base) {
            buf[i] = "0123456789ABCDEF"[val % base];
        }
    } else {
        buf[i--] = '0';
    }

    if (negativo) {
        buf[i--] = '-';
    }

    return &buf[i + 1];
}

char* ftoa(double valor) {
    static char fbuf[TAM_BUFFER_CONVERSAO] = {0};
    char* buf;

    buf = itoa(static_cast<int32_t>(valor), BASE_DECIMAL);

    strcat(fbuf, buf);
    strcat(fbuf, ".");

    float parte_fracionaria = valor - static_cast<int32_t>(valor);
    float limiar = 0.1;

    // Cada zero à esquerda perdido na conversão para inteiro é reposto aqui.
    while (parte_fracionaria < limiar && parte_fracionaria > 0) {
        limiar /= BASE_DECIMAL;
        strcat(fbuf, "0");
    }

    while ((parte_fracionaria - static_cast<int32_t>(parte_fracionaria)) != 0) {
        parte_fracionaria *= BASE_DECIMAL;
    }

    buf = itoa(static_cast<int32_t>(parte_fracionaria), BASE_DECIMAL);
    strcat(fbuf, buf);
    return fbuf;
}

int32_t isdigit(char c) {
    if ((c >= '0') && (c <= '9')) {
        return 1;
    } else {
        return 0;
    }
}

int32_t atoi(const char* c) {
    int32_t valor = 0, negativo = 0;

    if (*c == '-') {
        negativo = 1;
        c++;
    }

    while (isdigit(*c)) {
        valor *= BASE_DECIMAL;
        valor += static_cast<int32_t>(*c - '0');
        c++;
    }

    if (negativo) {
        valor = valor * (-1);
    }
    return valor;
}

double strtod(const char* str, char** endptr) {
    double numero;
    int32_t expoente;
    int32_t negativo;
    char* p = (char*)str;
    double potencia_de_dez;
    int32_t n;
    int32_t qtd_digitos;
    int32_t qtd_decimais;

    // ignora espaços à esquerda
    while (*p == ' ') {
        p++;
    }

    // sinal é opcional
    negativo = 0;
    switch (*p) {
    case '-':
        negativo = 1; // cai no case seguinte para avançar a posição
    case '+':
        p++;
    }

    numero = 0.;
    expoente = 0;
    qtd_digitos = 0;
    qtd_decimais = 0;

    // parte inteira
    while (isdigit(*p)) {
        numero = numero * 10. + (*p - '0');
        p++;
        qtd_digitos++;
    }

    // parte decimal
    if (*p == '.') {
        p++;

        while (isdigit(*p)) {
            numero = numero * 10. + (*p - '0');
            p++;
            qtd_digitos++;
            qtd_decimais++;
        }

        expoente -= qtd_decimais;
    }

    if (qtd_digitos == 0) {
        return 0.0;
    }

    if (negativo) {
        numero = -numero;
    }

    // expoente explícito (notação científica)
    if (*p == 'e' || *p == 'E') {
        negativo = 0;
        switch (*++p) {
        case '-':
            negativo = 1; // cai no case seguinte para avançar a posição
        case '+':
            p++;
        }

        n = 0;
        while (isdigit(*p)) {
            n = n * BASE_DECIMAL + (*p - '0');
            p++;
        }

        if (negativo) {
            expoente -= n;
        } else {
            expoente += n;
        }
    }

    if (expoente < DOUBLE_EXPOENTE_MIN || expoente > DOUBLE_EXPOENTE_MAX) {
        return -1;
    }

    // aplica a escala por exponenciação binária
    potencia_de_dez = 10.;
    n = expoente;
    if (n < 0) {
        n = -n;
    }
    while (n) {
        if (n & 1) {
            if (expoente < 0) {
                numero /= potencia_de_dez;
            } else {
                numero *= potencia_de_dez;
            }
        }
        n >>= 1;
        potencia_de_dez *= potencia_de_dez;
    }

    if (endptr) {
        *endptr = p;
    }

    return numero;
}

int32_t obter_estado_bit(uint8_t bloco, int16_t index) {
    switch (index) {
    case 0:
        return (bloco & 0x01) == 0x01;
        break;
    case 1:
        return (bloco & 0x02) == 0x02;
        break;
    case 2:
        return (bloco & 0x04) == 0x04;
        break;
    case 3:
        return (bloco & 0x08) == 0x08;
        break;
    case 4:
        return (bloco & 0x10) == 0x10;
        break;
    case 5:
        return (bloco & 0x20) == 0x20;
        break;
    case 6:
        return (bloco & 0x40) == 0x40;
        break;
    case 7:
        return (bloco & 0x80) == 0x80;
        break;
    }

    return 0;
}

void setar_byte(uint8_t* bloco, int16_t index, int16_t val) {
    if (val == 1) {
        switch (index) {
        case 0:
            *bloco = (*bloco | 0x01);
            break;
        case 1:
            *bloco = (*bloco | 0x02);
            break;
        case 2:
            *bloco = (*bloco | 0x04);
            break;
        case 3:
            *bloco = (*bloco | 0x08);
            break;
        case 4:
            *bloco = (*bloco | 0x10);
            break;
        case 5:
            *bloco = (*bloco | 0x20);
            break;
        case 6:
            *bloco = (*bloco | 0x40);
            break;
        case 7:
            *bloco = (*bloco | 0x80);
            break;
        }
    } else {
        switch (index) {
        case 0:
            *bloco = (*bloco & 0xFE);
            break;
        case 1:
            *bloco = (*bloco & 0xFD);
            break;
        case 2:
            *bloco = (*bloco & 0xFB);
            break;
        case 3:
            *bloco = (*bloco & 0xF7);
            break;
        case 4:
            *bloco = (*bloco & 0xEF);
            break;
        case 5:
            *bloco = (*bloco & 0xDF);
            break;
        case 6:
            *bloco = (*bloco & 0xBF);
            break;
        case 7:
            *bloco = (*bloco & 0x7F);
            break;
        }
    }
}
