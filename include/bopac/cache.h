#ifndef BOPAC_CACHE_H
#define BOPAC_CACHE_H

/* BoLinux - cache local.
 *
 * Guarda índices baixados, assinaturas, chaves públicas e pacotes, para
 * não repetir downloads. Estrutura:
 *
 *   <base>/indices/<repositorio>/indice.bop
 *   <base>/indices/<repositorio>/indice.bop.assinatura
 *   <base>/indices/<repositorio>/meta.bop      (ETag, Last-Modified...)
 *   <base>/chaves/<repositorio>.pem
 *   <base>/pacotes/<ab>/<sha256>.bop
 *   <base>/parciais/<arquivo>.parte            (transferência em andamento)
 *
 * A base padrão é $BOPAC_CACHE, depois ~/.cache/bopac, depois
 * /var/cache/bopac.
 */

#include <stddef.h>

typedef struct {
    char base[512];
} Cache;

int cache_iniciar(Cache *cache, const char *base_personalizada);

int cache_caminho_indice(const Cache *cache, const char *repositorio, char *saida, size_t tamanho);
int cache_caminho_assinatura(const Cache *cache, const char *repositorio, char *saida, size_t tamanho);
int cache_caminho_meta(const Cache *cache, const char *repositorio, char *saida, size_t tamanho);
int cache_caminho_chave(const Cache *cache, const char *repositorio, char *saida, size_t tamanho);
int cache_caminho_pacote(const Cache *cache, const char *sha256, char *saida, size_t tamanho);
int cache_caminho_parcial(const Cache *cache, const char *nome_arquivo, char *saida, size_t tamanho);

/* Cria os diretórios que faltam para o arquivo indicado. */
int cache_criar_diretorios(const char *caminho_arquivo);

#endif
