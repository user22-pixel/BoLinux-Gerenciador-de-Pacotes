/* BoLinux - cache local. */
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "bopac/cache.h"
#include "bopac/texto.h"

int cache_iniciar(Cache *cache, const char *base_personalizada)
{
    if (cache == NULL)
        return -1;

    if (base_personalizada != NULL && *base_personalizada != '\0') {
        texto_copiar(cache->base, sizeof cache->base, base_personalizada);
        return 0;
    }

    const char *ambiente = getenv("BOPAC_CACHE");
    if (ambiente != NULL && *ambiente != '\0') {
        texto_copiar(cache->base, sizeof cache->base, ambiente);
        return 0;
    }

    const char *lar = getenv("HOME");
    if (lar != NULL && *lar != '\0') {
        snprintf(cache->base, sizeof cache->base, "%s/.cache/bopac", lar);
        return 0;
    }

    texto_copiar(cache->base, sizeof cache->base, "/var/cache/bopac");
    return 0;
}

int cache_criar_diretorios(const char *caminho_arquivo)
{
    char copia[1024];
    texto_copiar(copia, sizeof copia, caminho_arquivo);

    for (char *p = copia + 1; *p != '\0'; p++) {
        if (*p != '/')
            continue;
        *p = '\0';
        if (mkdir(copia, 0755) != 0 && errno != EEXIST)
            return -1;
        *p = '/';
    }

    return 0;
}

static int juntar(char *saida, size_t tamanho, const char *formato, ...)
{
    va_list argumentos;
    va_start(argumentos, formato);
    int escrito = vsnprintf(saida, tamanho, formato, argumentos);
    va_end(argumentos);

    return (escrito > 0 && (size_t)escrito < tamanho) ? 0 : -1;
}

int cache_caminho_indice(const Cache *cache, const char *repositorio, char *saida, size_t tamanho)
{
    return juntar(saida, tamanho, "%s/indices/%s/indice.bop", cache->base, repositorio);
}

int cache_caminho_assinatura(const Cache *cache, const char *repositorio, char *saida, size_t tamanho)
{
    return juntar(saida, tamanho, "%s/indices/%s/indice.bop.assinatura",
                  cache->base, repositorio);
}

int cache_caminho_meta(const Cache *cache, const char *repositorio, char *saida, size_t tamanho)
{
    return juntar(saida, tamanho, "%s/indices/%s/meta.bop", cache->base, repositorio);
}

int cache_caminho_chave(const Cache *cache, const char *repositorio, char *saida, size_t tamanho)
{
    return juntar(saida, tamanho, "%s/chaves/%s.pem", cache->base, repositorio);
}

int cache_caminho_pacote(const Cache *cache, const char *sha256, char *saida, size_t tamanho)
{
    char prefixo[3] = { sha256[0], sha256[1], '\0' };
    return juntar(saida, tamanho, "%s/pacotes/%s/%s.bop", cache->base, prefixo, sha256);
}

int cache_caminho_parcial(const Cache *cache, const char *nome_arquivo, char *saida, size_t tamanho)
{
    return juntar(saida, tamanho, "%s/parciais/%s.parte", cache->base, nome_arquivo);
}
