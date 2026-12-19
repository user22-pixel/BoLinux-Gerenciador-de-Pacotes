#ifndef BOPAC_HTTP_H
#define BOPAC_HTTP_H

/* BoLinux - cliente HTTP/HTTPS.
 *
 * Implementa o suficiente do HTTP/1.1 para consultar repositórios:
 * GET com cabeçalhos condicionais (ETag/Last-Modified), retomada por
 * faixa (Range), redirecionamentos, resposta em blocos (chunked) e
 * escrita do corpo por um destino incremental.
 *
 * HTTPS usa OpenSSL, com verificação do certificado do servidor pelas
 * autoridades do sistema (SSL_CERT_FILE/SSL_CERT_DIR são respeitados).
 */

#include <stddef.h>

/* Recebe pedaços do corpo. Deve devolver o tamanho aceito. */
typedef size_t (*HttpDestino)(void *contexto, const void *dados, size_t tamanho);

typedef struct {
    int tentativas;               /* tentativas de conexão (padrão 1) */
    int tempo_limite;             /* segundos para conexão/leitura (padrão 30) */
    const char *faixa;            /* ex.: "bytes=100-" para retomar */
    const char *etag_se;          /* If-None-Match */
    const char *desde;            /* If-Modified-Since */
    const char *autorizacao;      /* valor do cabeçalho Authorization */
    int seguir_redirecionamentos; /* padrão 1 */
    HttpDestino destino;          /* pode ser NULL (só cabeçalhos) */
    void *contexto;               /* passado ao destino */
} HttpPedido;

typedef struct {
    int status;                          /* 200, 206, 304, 404... */
    char etag[256];
    char ultima_modificacao[128];
    char tipo_conteudo[128];
    char local[1024];                    /* último Location, se houver */
    unsigned long long tamanho_conteudo;
    unsigned long long baixado;
    int aceita_faixa;
} HttpResposta;

/* Faz a requisição. Retorna 0 se a troca HTTP aconteceu (mesmo com
 * status 4xx/5xx: confira resposta->status); negativo em falha de
 * conexão, TLS ou protocolo. */
int http_obter(const char *url, const HttpPedido *pedido, HttpResposta *resposta);

/* Destinos prontos: memória e arquivo. */
typedef struct {
    char *dados;
    size_t total;
    size_t capacidade;
} HttpMemoria;

size_t http_destino_memoria(void *contexto, const void *dados, size_t tamanho);
size_t http_destino_arquivo(void *contexto, const void *dados, size_t tamanho);

#endif
