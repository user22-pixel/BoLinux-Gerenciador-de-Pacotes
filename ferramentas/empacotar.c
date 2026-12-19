/* BoLinux - monta um pacote .bop a partir de um diretório.
 *
 * Uso: empacotar <diretorio> <saida.bop>
 *
 * O diretório deve conter:
 *   PACOTE      manifesto base (seções [pacote] e [arquivo])
 *   arquivos/   árvore de arquivos citada no manifesto
 *
 * As seções [arquivo] podem vir só com "caminho" e "modo": tamanho e
 * sha256 são calculados na hora.
 */
#include <stdio.h>
#include <stdlib.h>

#include "bopac/pacote.h"
#include "bopac/texto.h"

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "Uso: %s <diretorio> <saida.bop>\n", argv[0]);
        return 2;
    }

    char caminho_manifesto[1024];
    char raiz_arquivos[1024];
    snprintf(caminho_manifesto, sizeof caminho_manifesto, "%s/PACOTE", argv[1]);
    snprintf(raiz_arquivos, sizeof raiz_arquivos, "%s/arquivos", argv[1]);

    size_t tamanho = 0;
    char *manifesto = texto_ler_arquivo(caminho_manifesto, &tamanho);
    if (manifesto == NULL) {
        fprintf(stderr, "empacotar: não foi possível ler %s\n", caminho_manifesto);
        return 1;
    }

    char erro[512];
    int resultado = pacote_criar(argv[2], manifesto, raiz_arquivos, erro, sizeof erro);
    free(manifesto);

    if (resultado != 0) {
        fprintf(stderr, "empacotar: %s\n", erro);
        return 1;
    }

    printf("Pacote criado: %s\n", argv[2]);
    return 0;
}
