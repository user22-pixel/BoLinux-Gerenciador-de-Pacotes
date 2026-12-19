#ifndef TESTE_H
#define TESTE_H

/* BoLinux - minúsculo suporte de testes unitários. */

#include <stdio.h>

static int teste_falhas;
static int teste_verificacoes;

#define VERIFICAR(condicao, mensagem)                                        \
    do {                                                                    \
        teste_verificacoes++;                                               \
        if (!(condicao)) {                                                  \
            teste_falhas++;                                                 \
            printf("  FALHOU: %s (%s:%d)\n", mensagem, __FILE__, __LINE__); \
        }                                                                   \
    } while (0)

#define VERIFICAR_TEXTO(obtido, esperado, mensagem)                          \
    VERIFICAR((obtido) != NULL && (esperado) != NULL &&                      \
              strcmp((obtido), (esperado)) == 0, mensagem)

#define RESUMO(nome)                                                        \
    do {                                                                    \
        printf("%s: %d verificações, %d falhas\n",                          \
               nome, teste_verificacoes, teste_falhas);                      \
        return teste_falhas == 0 ? 0 : 1;                                    \
    } while (0)

#endif
