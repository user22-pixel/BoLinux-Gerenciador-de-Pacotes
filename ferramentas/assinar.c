/* BoLinux - assina um arquivo com a chave privada de um repositório.
 *
 * Uso: assinar <arquivo> <chave-privada.pem> [saida]
 *
 * Sem "saida", grava <arquivo>.assinatura (64 bytes crus).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bopac/assinatura.h"
#include "bopac/texto.h"

int main(int argc, char **argv)
{
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Uso: %s <arquivo> <chave-privada.pem> [saida]\n", argv[0]);
        return 2;
    }

    size_t tamanho_dados = 0, tamanho_chave = 0;
    char *dados = texto_ler_arquivo(argv[1], &tamanho_dados);
    char *chave = texto_ler_arquivo(argv[2], &tamanho_chave);

    if (dados == NULL || chave == NULL) {
        fprintf(stderr, "assinar: não foi possível ler %s\n",
                dados == NULL ? argv[1] : argv[2]);
        free(dados);
        free(chave);
        return 1;
    }

    unsigned char assinatura[ASSINATURA_TAMANHO];
    if (assinatura_assinar(dados, tamanho_dados, chave, assinatura) != 0) {
        fprintf(stderr, "assinar: falha ao assinar %s\n", argv[1]);
        free(dados);
        free(chave);
        return 1;
    }

    char caminho_saida[1024];
    if (argc == 4)
        snprintf(caminho_saida, sizeof caminho_saida, "%s", argv[3]);
    else
        snprintf(caminho_saida, sizeof caminho_saida, "%s.assinatura", argv[1]);

    if (texto_gravar_arquivo(caminho_saida, assinatura, sizeof assinatura) != 0) {
        fprintf(stderr, "assinar: não foi possível gravar %s\n", caminho_saida);
        free(dados);
        free(chave);
        return 1;
    }

    printf("Assinatura gravada em %s\n", caminho_saida);

    free(dados);
    free(chave);
    return 0;
}
