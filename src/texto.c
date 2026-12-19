/* BoLinux - utilitários de texto. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bopac/texto.h"

char *texto_aparar(char *texto)
{
    if (texto == NULL)
        return NULL;

    while (*texto != '\0' && isspace((unsigned char)*texto))
        texto++;

    size_t tamanho = strlen(texto);
    while (tamanho > 0 && isspace((unsigned char)texto[tamanho - 1]))
        texto[--tamanho] = '\0';

    return texto;
}

char *texto_duplicar(const char *texto)
{
    if (texto == NULL)
        return NULL;

    size_t tamanho = strlen(texto) + 1;
    char *copia = malloc(tamanho);
    if (copia != NULL)
        memcpy(copia, texto, tamanho);

    return copia;
}

size_t texto_copiar(char *destino, size_t tamanho, const char *origem)
{
    if (destino == NULL || tamanho == 0)
        return 0;

    size_t comprimento = origem != NULL ? strlen(origem) : 0;
    if (comprimento >= tamanho)
        comprimento = tamanho - 1;

    if (comprimento > 0)
        memcpy(destino, origem, comprimento);
    destino[comprimento] = '\0';

    return comprimento;
}

int texto_igual(const char *a, const char *b)
{
    if (a == NULL || b == NULL)
        return a == b;
    return strcmp(a, b) == 0;
}

int texto_comeca_com(const char *texto, const char *prefixo)
{
    if (texto == NULL || prefixo == NULL)
        return 0;
    return strncmp(texto, prefixo, strlen(prefixo)) == 0;
}

int texto_dividir(char *texto, char separador, char **itens, int maximo)
{
    int total = 0;
    char *inicio = texto;

    while (inicio != NULL && *inicio != '\0') {
        char *fim = strchr(inicio, separador);
        if (fim != NULL)
            *fim = '\0';

        char *item = texto_aparar(inicio);
        if (*item != '\0') {
            if (total >= maximo)
                return -1;
            itens[total++] = item;
        }

        inicio = fim != NULL ? fim + 1 : NULL;
    }

    return total;
}

char *texto_ler_arquivo(const char *caminho, size_t *tamanho)
{
    FILE *arquivo = fopen(caminho, "rb");
    if (arquivo == NULL)
        return NULL;

    if (fseek(arquivo, 0, SEEK_END) != 0) {
        fclose(arquivo);
        return NULL;
    }
    long final = ftell(arquivo);
    rewind(arquivo);

    if (final < 0) {
        fclose(arquivo);
        return NULL;
    }

    char *conteudo = malloc((size_t)final + 1);
    if (conteudo == NULL) {
        fclose(arquivo);
        return NULL;
    }

    size_t lidos = fread(conteudo, 1, (size_t)final, arquivo);
    int erro = ferror(arquivo);
    fclose(arquivo);

    if (erro || lidos != (size_t)final) {
        free(conteudo);
        return NULL;
    }

    conteudo[lidos] = '\0';
    if (tamanho != NULL)
        *tamanho = lidos;

    return conteudo;
}

int texto_gravar_arquivo(const char *caminho, const void *dados, size_t tamanho)
{
    char temporario[1024];
    int escrito = snprintf(temporario, sizeof temporario, "%s.tmp", caminho);
    if (escrito < 0 || (size_t)escrito >= sizeof temporario)
        return -1;

    FILE *arquivo = fopen(temporario, "wb");
    if (arquivo == NULL)
        return -1;

    size_t escritos = fwrite(dados, 1, tamanho, arquivo);
    int resultado = (escritos == tamanho && fflush(arquivo) == 0) ? 0 : -1;
    fclose(arquivo);

    if (resultado != 0 || rename(temporario, caminho) != 0) {
        remove(temporario);
        return -1;
    }

    return 0;
}

size_t texto_base64(const void *dados, size_t tamanho, char *saida, size_t tamanho_saida)
{
    static const char tabela[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    const unsigned char *p = dados;
    size_t necessario = 4 * ((tamanho + 2) / 3) + 1;

    if (saida == NULL || tamanho_saida < necessario)
        return 0;

    size_t usado = 0;

    for (size_t i = 0; i < tamanho; i += 3) {
        unsigned int valor = (unsigned int)p[i] << 16;
        if (i + 1 < tamanho) valor |= (unsigned int)p[i + 1] << 8;
        if (i + 2 < tamanho) valor |= p[i + 2];

        saida[usado++] = tabela[(valor >> 18) & 0x3F];
        saida[usado++] = tabela[(valor >> 12) & 0x3F];
        saida[usado++] = i + 1 < tamanho ? tabela[(valor >> 6) & 0x3F] : '=';
        saida[usado++] = i + 2 < tamanho ? tabela[valor & 0x3F] : '=';
    }

    saida[usado] = '\0';
    return usado;
}
