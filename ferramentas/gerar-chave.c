/* BoLinux - gera o par de chaves Ed25519 de um repositório.
 *
 * Uso: gerar-chave <diretorio> <nome>
 *
 * Cria <diretorio>/<nome>.privada.pem (0600) e <diretorio>/<nome>.publica.pem
 * e mostra a impressão digital da chave pública.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "bopac/assinatura.h"
#include "bopac/texto.h"

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <diretorio> <nome>\n", argv[0]);
        return 2;
    }

    char *privada = NULL, *publica = NULL;
    if (assinatura_gerar_chave(&privada, &publica) != 0) {
        fprintf(stderr, "gerar-chave: falha ao gerar o par de chaves\n");
        return 1;
    }

    mkdir(argv[1], 0755);

    char caminho_privada[1024], caminho_publica[1024];
    snprintf(caminho_privada, sizeof caminho_privada, "%s/%s.privada.pem",
             argv[1], argv[2]);
    snprintf(caminho_publica, sizeof caminho_publica, "%s/%s.publica.pem",
             argv[1], argv[2]);

    if (texto_gravar_arquivo(caminho_privada, privada, strlen(privada)) != 0 ||
        texto_gravar_arquivo(caminho_publica, publica, strlen(publica)) != 0) {
        fprintf(stderr, "gerar-chave: não foi possível gravar as chaves em %s\n",
                argv[1]);
        free(privada);
        free(publica);
        return 1;
    }

    chmod(caminho_privada, 0600);

    char fingerprint[ASSINATURA_FINGERPRINT];
    if (assinatura_fingerprint(publica, fingerprint, sizeof fingerprint) == 0)
        printf("Chave pública: %s\nImpressão digital: %s\n",
               caminho_publica, fingerprint);

    free(privada);
    free(publica);
    return 0;
}
