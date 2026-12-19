/* BoLinux - comparação de versões. */
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>

#include "bopac/versao.h"

/* 0 = separador, 1 = dígito, 2 = letra */
static int tipo(char c)
{
    if (isdigit((unsigned char)c))
        return 1;
    if (isalpha((unsigned char)c))
        return 2;
    return 0;
}

int versao_comparar(const char *a, const char *b)
{
    if (a == NULL || b == NULL)
        return a == b ? 0 : (a == NULL ? -1 : 1);

    size_t i = 0, j = 0;

    for (;;) {
        while (a[i] != '\0' && tipo(a[i]) == 0)
            i++;
        while (b[j] != '\0' && tipo(b[j]) == 0)
            j++;

        if (a[i] == '\0' || b[j] == '\0')
            break;

        int ta = tipo(a[i]);
        int tb = tipo(b[j]);
        size_t ia = i, jb = j;

        while (a[i] != '\0' && tipo(a[i]) == ta)
            i++;
        while (b[j] != '\0' && tipo(b[j]) == tb)
            j++;

        int r;
        if (ta == 1 && tb == 1) {
            /* Números: compara pelo valor (sem os zeros à esquerda). */
            const char *pa = a + ia, *pb = b + jb;
            size_t na = i - ia, nb = j - jb;

            while (na > 1 && *pa == '0') { pa++; na--; }
            while (nb > 1 && *pb == '0') { pb++; nb--; }

            if (na != nb)
                r = na < nb ? -1 : 1;
            else
                r = memcmp(pa, pb, na);
        } else if (ta == 2 && tb == 2) {
            size_t na = i - ia, nb = j - jb;
            size_t n = na < nb ? na : nb;
            r = strncasecmp(a + ia, b + jb, n);
            if (r == 0 && na != nb)
                r = na < nb ? -1 : 1;
        } else {
            /* Número contra letra: o número é mais novo. */
            r = ta == 1 ? 1 : -1;
        }

        if (r != 0)
            return r;
    }

    while (a[i] != '\0' && tipo(a[i]) == 0)
        i++;
    while (b[j] != '\0' && tipo(b[j]) == 0)
        j++;

    if (a[i] == '\0' && b[j] == '\0')
        return 0;
    return a[i] != '\0' ? 1 : -1;
}

int versao_valida(const char *versao)
{
    if (versao == NULL || *versao == '\0')
        return 0;

    int tem_algo = 0;
    for (const char *p = versao; *p != '\0'; p++) {
        if (isalnum((unsigned char)*p)) {
            tem_algo = 1;
        } else if (*p != '.' && *p != '-' && *p != '_' && *p != '+') {
            return 0;
        }
    }

    return tem_algo;
}

int versao_atende(const char *versao, const char *restricao)
{
    if (versao == NULL)
        return 0;
    if (restricao == NULL || *restricao == '\0')
        return 1;

    const char *p = restricao;

    while (*p != '\0') {
        while (*p == ' ' || *p == '\t' || *p == ',')
            p++;
        if (*p == '\0')
            break;

        char operador[3] = { 0, 0, 0 };
        int n = 0;
        while ((*p == '<' || *p == '>' || *p == '=' || *p == '!') && n < 2)
            operador[n++] = *p++;
        while (*p == ' ')
            p++;

        char alvo[128];
        size_t m = 0;
        while (*p != '\0' && *p != ' ' && *p != '\t' && *p != ',' && m < sizeof alvo - 1)
            alvo[m++] = *p++;
        alvo[m] = '\0';

        if (m == 0)
            return 0;

        int c = versao_comparar(versao, alvo);
        int ok;

        if (n == 0 || strcmp(operador, "=") == 0 || strcmp(operador, "==") == 0)
            ok = c == 0;
        else if (strcmp(operador, ">=") == 0)
            ok = c >= 0;
        else if (strcmp(operador, ">") == 0)
            ok = c > 0;
        else if (strcmp(operador, "<=") == 0)
            ok = c <= 0;
        else if (strcmp(operador, "<") == 0)
            ok = c < 0;
        else if (strcmp(operador, "!=") == 0)
            ok = c != 0;
        else
            return 0;

        if (!ok)
            return 0;
    }

    return 1;
}
