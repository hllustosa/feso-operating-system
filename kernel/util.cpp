#include "util.h"
#include "smp.h"

#define NULL 0
#define DBL_DIG 15
#define DBL_EPSILON 2.2204460492503131e-016
#define DBL_MANT_DIG 53
#define DBL_MAX 1.7976931348623158e+308
#define DBL_MAX_10_EXP 308
#define DBL_MAX_EXP 1024
#define DBL_MIN 2.2250738585072014e-308
#define DBL_MIN_10_EXP (-307)
#define DBL_MIN_EXP (-1021)

/* Classe recurso */

void imprimir(int32_t n, int32_t pos) {
    uint16_t* textmemptr = reinterpret_cast<uint16_t*>(0xC00B8000);
    char num[] = {'0', '1', '2', '3', '4', '5', '6', '7', '8', '9'};

    textmemptr[pos] = num[n / 100] | (0x0F << 8);
    textmemptr[pos + 1] = num[n / 10] | (0x0F << 8);
    textmemptr[pos + 2] = num[n % 10] | (0x0F << 8);
}

void Recurso::down() {
    int32_t apicid = multiproc.obter_apicid();

    // if(id_dono != apicid)
    {
        //_down(&mutex);
        // id_dono = apicid;
    }
}

void Recurso::up() {
    /*int32_t apicid = multiproc.obter_apicid();

    if(id_dono == apicid)
    {
        //mutex   = 0;
        //id_dono = -1;
    }*/
}

/*
 * Funções úteis utilizadas pelos outros módulos do SO;
 * algumas são implementações da biblioteca padrão do C.
 */
int32_t MAIOR(int32_t a, int32_t b) {
    return a > b ? a : b;
}

// biblioteca padr?o
extern "C" uint8_t* memcpy(uint8_t* dest, uint8_t* src, size_t count) {
    size_t i;
    for (i = 0; i < count; i++) {
        dest[i] = src[i];
    }
    return dest;
}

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

    if (c == 0) { // sem caracteres que n?o sejam delimitadores
        last = NULL;
        return (NULL);
    }
    tok = s - 1;

    /*
     * Percorre o token (busca delimitadores; equivalente a s += strcspn(s, delim)).
     * delim deve terminar em NUL; tamb?m paramos ao encontr?-lo.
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
    // inalcançável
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

// Port I/O: arch/x86/io/ports.cpp (hal/io.hpp)

// convers?o de dados
int32_t isdigit(char c) {
    if ((c >= '0') && (c <= '9')) {
        return 1;
    } else {
        return 0;
    }
}

char* itoa(int32_t val, int32_t base) {
    static char buf[32];

    memset(reinterpret_cast<uint8_t*>(buf), '\0', 32);

    int32_t i = 30;
    int32_t negativo = 0;

    if (val < 0) {
        negativo = 1;
        val *= -1;
    }

    if (val > 0) {
        for (; val && i; --i, val /= base) {
            buf[i] = "0123456789abcdef"[val % base];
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
    int32_t i = 30;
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
    static char fbuf[32] = {0};
    char* buf;

    buf = itoa(static_cast<int32_t>(valor), 10);

    strcat(fbuf, buf);
    strcat(fbuf, ".");

    float seg_parte = valor - static_cast<int32_t>(valor);
    float aux = 0.1;

    while (seg_parte < aux && seg_parte > 0) {
        aux /= 10;
        strcat(fbuf, "0\0");
    }

    while ((seg_parte - static_cast<int32_t>(seg_parte)) != 0) {
        seg_parte *= 10;
    }

    buf = itoa(static_cast<int32_t>(seg_parte), 10);
    strcat(fbuf, buf);
    return fbuf;
}

double strtod(const char* str, char** endptr) {
    double number;
    int32_t exponent;
    int32_t negative;
    char* p = (char*)str;
    double p10;
    int32_t n;
    int32_t num_digits;
    int32_t num_decimals;

    // Skip leading whitespace
    while (*p == ' ') {
        p++;
    }

    // Handle optional sign
    negative = 0;
    switch (*p) {
    case '-':
        negative = 1; // Fall through to increment position
    case '+':
        p++;
    }

    number = 0.;
    exponent = 0;
    num_digits = 0;
    num_decimals = 0;

    // Process string of digits
    while (isdigit(*p)) {
        number = number * 10. + (*p - '0');
        p++;
        num_digits++;
    }

    // Process decimal part
    if (*p == '.') {
        p++;

        while (isdigit(*p)) {
            number = number * 10. + (*p - '0');
            p++;
            num_digits++;
            num_decimals++;
        }

        exponent -= num_decimals;
    }

    if (num_digits == 0) {
        return 0.0;
    }

    // Correct for sign
    if (negative) {
        number = -number;
    }

    // Process an exponent string
    if (*p == 'e' || *p == 'E') {
        // Handle optional sign
        negative = 0;
        switch (*++p) {
        case '-':
            negative = 1; // Fall through to increment pos
        case '+':
            p++;
        }

        // Process string of digits
        n = 0;
        while (isdigit(*p)) {
            n = n * 10 + (*p - '0');
            p++;
        }

        if (negative) {
            exponent -= n;
        } else {
            exponent += n;
        }
    }

    if (exponent < DBL_MIN_EXP || exponent > DBL_MAX_EXP) {
        return -1;
    }

    // Scale the result
    p10 = 10.;
    n = exponent;
    if (n < 0) {
        n = -n;
    }
    while (n) {
        if (n & 1) {
            if (exponent < 0) {
                number /= p10;
            } else {
                number *= p10;
            }
        }
        n >>= 1;
        p10 *= p10;
    }

    if (endptr) {
        *endptr = p;
    }

    return number;
}

int32_t atoi(const char* c) {
    int32_t value = 0, negativo = 0;

    if (*c == '-') {
        negativo = 1;
        c++;
    }

    while (isdigit(*c)) {
        value *= 10;
        value += static_cast<int32_t>(*c - '0');
        c++;
    }

    if (negativo) {
        value = value * (-1);
    }
    return value;
}

// outras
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
