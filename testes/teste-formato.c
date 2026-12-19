/* BoLinux - testes do formato textual de metadados. */
#include <stdlib.h>
#include <string.h>

#include "bopac/formato.h"
#include "teste.h"

int main(void)
{
    const char *texto =
        "# comentário\n"
        "formato = 1\n"
        "repositorio = principal\n"
        "\n"
        "[pacote]\n"
        "nome = bolsh\n"
        "versao = 0.1.0\n"
        "dependencia = libbo >= 0.1\n"
        "dependencia = libbolsh\n"
        "\n"
        "[pacote]\n"
        "nome = sergra\n";

    char erro[256] = "";
    Formato *formato = formato_analisar(texto, strlen(texto), erro, sizeof erro);
    VERIFICAR(formato != NULL, "formato válido analisado");

    if (formato != NULL) {
        VERIFICAR_TEXTO(formato_valor(formato, NULL, "formato", 0), "1", "campo raiz");
        VERIFICAR_TEXTO(formato_valor(formato, NULL, "repositorio", 0), "principal", "campo raiz 2");
        VERIFICAR(formato_total_secoes(formato, "pacote") == 2, "duas seções pacote");
        VERIFICAR_TEXTO(formato_valor(formato, "pacote", "nome", 0), "bolsh", "nome do primeiro");
        VERIFICAR_TEXTO(formato_valor(formato, "pacote", "dependencia", 1), "libbolsh", "chave repetida");
        VERIFICAR_TEXTO(formato_valor(formato, "pacote", "nome", 1), "sergra", "nome do segundo");
        VERIFICAR(formato_valor(formato, "pacote", "nome", 2) == NULL, "ocorrência inexistente");

        /* Serializa e analisa de novo: tudo igual. */
        size_t tamanho = 0;
        char *novo = formato_serializar(formato, &tamanho);
        VERIFICAR(novo != NULL && tamanho > 0, "serialização");

        if (novo != NULL) {
            Formato *outro = formato_analisar(novo, tamanho, erro, sizeof erro);
            VERIFICAR(outro != NULL, "reanálise");
            if (outro != NULL) {
                VERIFICAR_TEXTO(formato_valor(outro, "pacote", "dependencia", 1),
                                "libbolsh", "valor preservado");
                VERIFICAR(formato_total_secoes(outro, "pacote") == 2, "seções preservadas");
                formato_destruir(outro);
            }
            free(novo);
        }

        formato_destruir(formato);
    }

    /* Linha inválida */
    const char *ruim = "[pacote]\nnome sem igual\n";
    Formato *falho = formato_analisar(ruim, strlen(ruim), erro, sizeof erro);
    VERIFICAR(falho == NULL, "linha inválida recusada");
    VERIFICAR(strstr(erro, "linha 2") != NULL, "erro indica a linha");

    /* Seção sem fechamento */
    const char *ruim2 = "[pacote\n";
    falho = formato_analisar(ruim2, strlen(ruim2), erro, sizeof erro);
    VERIFICAR(falho == NULL, "seção sem ']' recusada");

    RESUMO("teste-formato");
}
