#ifndef BOPAC_URL_H
#define BOPAC_URL_H

/* BoLinux - endereçamento de recursos na internet.
 *
 * Uma URL é dividida em esquema (http/https), host, porta opcional e
 * caminho. O catálogo guarda a URL base de cada repositório e os índices
 * guardam apenas caminhos relativos - assim o mesmo catálogo funciona
 * com qualquer servidor ou espelho.
 */

#include <stddef.h>

typedef struct {
    char esquema[16];   /* "http" ou "https" */
    char host[256];
    char porta[8];      /* vazio = porta padrão do esquema */
    char caminho[1024]; /* sempre começa com '/' */
} Url;

/* Divide uma URL. Retorna 0 em sucesso. */
int url_analisar(const char *texto, Url *saida);

/* Monta a URL de novo em texto. */
int url_montar(const Url *url, char *saida, size_t tamanho);

/* Resolve um caminho relativo a partir de uma URL base:
 *   base = https://host/repo/indice.bop, relativo = pacotes/a.bop
 *   -> https://host/repo/pacotes/a.bop
 * Se "relativo" já for uma URL completa ou começar com '/', ele manda. */
int url_resolver(const char *base, const char *relativo, char *saida, size_t tamanho);

/* Porta efetiva (padrão 80 para http, 443 para https). */
const char *url_porta(const Url *url);

#endif
