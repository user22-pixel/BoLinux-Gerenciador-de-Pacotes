/* BoLinux - cliente HTTP/1.1 com HTTPS (OpenSSL). */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>

#include "bopac/bopac.h"
#include "bopac/http.h"
#include "bopac/texto.h"
#include "bopac/url.h"

#define MAXIMO_REDIRECIONAMENTOS 5
#define TAMANHO_BUFFER 8192

typedef struct {
    int soquete;
    SSL *ssl;
    SSL_CTX *contexto_ssl;
    unsigned char buffer[TAMANHO_BUFFER];
    size_t inicio;
    size_t fim;
} Conexao;

/* ------------------------- Conexão (TCP e TLS) -------------------------- */

static void conexao_fechar(Conexao *conexao)
{
    if (conexao->ssl != NULL) {
        SSL_free(conexao->ssl);
        conexao->ssl = NULL;
    }
    if (conexao->contexto_ssl != NULL) {
        SSL_CTX_free(conexao->contexto_ssl);
        conexao->contexto_ssl = NULL;
    }
    if (conexao->soquete >= 0) {
        close(conexao->soquete);
        conexao->soquete = -1;
    }
}

static int conectar_tcp(const Url *url, int tempo_limite)
{
    char porta[16];
    snprintf(porta, sizeof porta, "%s", url_porta(url));

    struct addrinfo dicas;
    memset(&dicas, 0, sizeof dicas);
    dicas.ai_family = AF_UNSPEC;
    dicas.ai_socktype = SOCK_STREAM;

    struct addrinfo *lista = NULL;
    if (getaddrinfo(url->host, porta, &dicas, &lista) != 0)
        return -1;

    int soquete = -1;

    for (struct addrinfo *endereco = lista; endereco != NULL; endereco = endereco->ai_next) {
        soquete = socket(endereco->ai_family, endereco->ai_socktype | SOCK_CLOEXEC,
                         endereco->ai_protocol);
        if (soquete < 0)
            continue;

        /* Conecta sem bloquear, com limite de tempo. */
        int opcoes = fcntl(soquete, F_GETFL, 0);
        fcntl(soquete, F_SETFL, opcoes | O_NONBLOCK);

        int resultado = connect(soquete, endereco->ai_addr, endereco->ai_addrlen);
        if (resultado != 0 && errno == EINPROGRESS) {
            struct pollfd espera = { .fd = soquete, .events = POLLOUT };
            int pronto = poll(&espera, 1, tempo_limite * 1000);
            if (pronto > 0) {
                int erro = 0;
                socklen_t tamanho = sizeof erro;
                getsockopt(soquete, SOL_SOCKET, SO_ERROR, &erro, &tamanho);
                resultado = erro == 0 ? 0 : -1;
            } else {
                resultado = -1;
            }
        }

        fcntl(soquete, F_SETFL, opcoes);

        if (resultado == 0)
            break;

        close(soquete);
        soquete = -1;
    }

    freeaddrinfo(lista);

    if (soquete >= 0) {
        struct timeval limite = { .tv_sec = tempo_limite, .tv_usec = 0 };
        setsockopt(soquete, SOL_SOCKET, SO_RCVTIMEO, &limite, sizeof limite);
        setsockopt(soquete, SOL_SOCKET, SO_SNDTIMEO, &limite, sizeof limite);
    }

    return soquete;
}

static int conectar_tls(Conexao *conexao, const Url *url)
{
    conexao->contexto_ssl = SSL_CTX_new(TLS_client_method());
    if (conexao->contexto_ssl == NULL)
        return -1;

    SSL_CTX_set_min_proto_version(conexao->contexto_ssl, TLS1_2_VERSION);
    SSL_CTX_set_default_verify_paths(conexao->contexto_ssl);
    SSL_CTX_set_verify(conexao->contexto_ssl, SSL_VERIFY_PEER, NULL);

    conexao->ssl = SSL_new(conexao->contexto_ssl);
    if (conexao->ssl == NULL)
        return -1;

    SSL_set_tlsext_host_name(conexao->ssl, url->host);

    /* Verifica o certificado contra o host (nome ou endereço IP). */
    unsigned char endereco[16];
    if (inet_pton(AF_INET, url->host, endereco) == 1 ||
        inet_pton(AF_INET6, url->host, endereco) == 1) {
        X509_VERIFY_PARAM_set1_ip_asc(SSL_get0_param(conexao->ssl), url->host);
    } else {
        SSL_set1_host(conexao->ssl, url->host);
    }

    SSL_set_fd(conexao->ssl, conexao->soquete);

    if (SSL_connect(conexao->ssl) != 1) {
        char mensagem[256];
        ERR_error_string_n(ERR_get_error(), mensagem, sizeof mensagem);
        fprintf(stderr, "[http] falha no TLS com %s: %s\n", url->host, mensagem);
        return -1;
    }

    return 0;
}

static int conexao_abrir(Conexao *conexao, const Url *url, int tempo_limite)
{
    memset(conexao, 0, sizeof *conexao);
    conexao->soquete = -1;

    conexao->soquete = conectar_tcp(url, tempo_limite);
    if (conexao->soquete < 0)
        return BOPAC_ERRO_CONEXAO;

    if (strcmp(url->esquema, "https") == 0 && conectar_tls(conexao, url) != 0) {
        conexao_fechar(conexao);
        return BOPAC_ERRO_CONEXAO;
    }

    return 0;
}

/* ----------------------------- Leitura ---------------------------------- */

static ssize_t ler_bruto(Conexao *conexao, void *destino, size_t tamanho)
{
    if (conexao->ssl != NULL) {
        int lidos = SSL_read(conexao->ssl, destino, (int)tamanho);
        if (lidos > 0)
            return lidos;
        if (SSL_get_error(conexao->ssl, lidos) == SSL_ERROR_ZERO_RETURN)
            return 0;
        return -1;
    }

    ssize_t lidos;
    do {
        lidos = read(conexao->soquete, destino, tamanho);
    } while (lidos < 0 && errno == EINTR);

    return lidos;
}

static ssize_t conexao_ler(Conexao *conexao, void *destino, size_t tamanho)
{
    unsigned char *saida = destino;
    size_t total = 0;

    if (conexao->fim > conexao->inicio) {
        size_t disponivel = conexao->fim - conexao->inicio;
        size_t parte = disponivel < tamanho ? disponivel : tamanho;
        memcpy(saida, conexao->buffer + conexao->inicio, parte);
        conexao->inicio += parte;
        total += parte;
    }

    if (total < tamanho) {
        ssize_t lidos = ler_bruto(conexao, saida + total, tamanho - total);
        if (lidos < 0)
            return total > 0 ? (ssize_t)total : -1;
        total += (size_t)lidos;
    }

    return (ssize_t)total;
}

static ssize_t conexao_ler_linha(Conexao *conexao, char *linha, size_t tamanho)
{
    size_t usado = 0;

    while (usado + 1 < tamanho) {
        unsigned char letra;
        if (conexao_ler(conexao, &letra, 1) != 1)
            break;
        if (letra == '\n') {
            if (usado > 0 && linha[usado - 1] == '\r')
                usado--;
            linha[usado] = '\0';
            return (ssize_t)usado;
        }
        linha[usado++] = (char)letra;
    }

    linha[usado] = '\0';
    return usado > 0 ? (ssize_t)usado : -1;
}

static int conexao_escrever(Conexao *conexao, const void *dados, size_t tamanho)
{
    const unsigned char *p = dados;
    size_t feito = 0;

    while (feito < tamanho) {
        int escritos;
        if (conexao->ssl != NULL) {
            escritos = SSL_write(conexao->ssl, p + feito, (int)(tamanho - feito));
            if (escritos <= 0)
                return -1;
        } else {
            ssize_t r;
            do {
                r = write(conexao->soquete, p + feito, tamanho - feito);
            } while (r < 0 && errno == EINTR);
            if (r <= 0)
                return -1;
            escritos = (int)r;
        }
        feito += (size_t)escritos;
    }

    return 0;
}

/* ------------------------- Corpo da resposta ---------------------------- */

static int ler_corpo_com_tamanho(Conexao *conexao, unsigned long long restante,
                                 HttpDestino destino, void *contexto,
                                 unsigned long long *baixado)
{
    unsigned char bloco[TAMANHO_BUFFER];

    while (restante > 0) {
        size_t quero = restante < sizeof bloco ? (size_t)restante : sizeof bloco;
        ssize_t lidos = conexao_ler(conexao, bloco, quero);
        if (lidos <= 0)
            return BOPAC_ERRO_HTTP;

        if (destino != NULL) {
            if (destino(contexto, bloco, (size_t)lidos) != (size_t)lidos)
                return BOPAC_ERRO_ARQUIVO;
            *baixado += (unsigned long long)lidos;
        }

        restante -= (unsigned long long)lidos;
    }

    return 0;
}

static int ler_corpo_em_blocos(Conexao *conexao, HttpDestino destino, void *contexto,
                               unsigned long long *baixado)
{
    for (;;) {
        char linha[128];
        if (conexao_ler_linha(conexao, linha, sizeof linha) < 0)
            return BOPAC_ERRO_HTTP;

        char *fim = NULL;
        unsigned long tamanho = strtoul(linha, &fim, 16);
        if (fim == linha)
            return BOPAC_ERRO_HTTP;

        if (tamanho == 0) {
            /* Última parte: consome cabeçalhos finais até linha vazia. */
            while (conexao_ler_linha(conexao, linha, sizeof linha) > 0)
                ;
            return 0;
        }

        if (ler_corpo_com_tamanho(conexao, tamanho, destino, contexto, baixado) != 0)
            return BOPAC_ERRO_HTTP;

        /* CRLF depois do bloco */
        char resto[2];
        if (conexao_ler_linha(conexao, resto, sizeof resto) < 0)
            return BOPAC_ERRO_HTTP;
    }
}

static int ler_corpo_ate_o_fim(Conexao *conexao, HttpDestino destino, void *contexto,
                               unsigned long long *baixado)
{
    unsigned char bloco[TAMANHO_BUFFER];

    for (;;) {
        ssize_t lidos = conexao_ler(conexao, bloco, sizeof bloco);
        if (lidos < 0)
            return BOPAC_ERRO_HTTP;
        if (lidos == 0)
            return 0;

        if (destino != NULL) {
            if (destino(contexto, bloco, (size_t)lidos) != (size_t)lidos)
                return BOPAC_ERRO_ARQUIVO;
            *baixado += (unsigned long long)lidos;
        }
    }
}

/* --------------------------- Requisição --------------------------------- */

static int http_obter_interno(const char *url_texto, const HttpPedido *pedido,
                              HttpResposta *resposta, int profundidade)
{
    Url url;
    if (url_analisar(url_texto, &url) != 0) {
        fprintf(stderr, "[http] URL inválida: %s\n", url_texto);
        return BOPAC_ERRO_ARGUMENTO;
    }

    if (strcmp(url.esquema, "http") != 0 && strcmp(url.esquema, "https") != 0) {
        fprintf(stderr, "[http] esquema não suportado: %s\n", url.esquema);
        return BOPAC_ERRO_ARGUMENTO;
    }

    int tempo_limite = pedido->tempo_limite > 0 ? pedido->tempo_limite : 30;
    int tentativas = pedido->tentativas > 0 ? pedido->tentativas : 1;

    Conexao conexao;
    int resultado = BOPAC_ERRO_CONEXAO;

    for (int tentativa = 0; tentativa < tentativas; tentativa++) {
        resultado = conexao_abrir(&conexao, &url, tempo_limite);
        if (resultado == 0)
            break;
        if (tentativa + 1 < tentativas)
            sleep(1);
    }

    if (resultado != 0)
        return resultado;

    /* Monta e envia a requisição. */
    char requisicao[4096];
    size_t usado = 0;

    const char *porta = url_porta(&url);
    int porta_padrao = (strcmp(url.esquema, "https") == 0 && strcmp(porta, "443") == 0) ||
                       (strcmp(url.esquema, "http") == 0 && strcmp(porta, "80") == 0);

    usado += (size_t)snprintf(requisicao + usado, sizeof requisicao - usado,
                             "GET %s HTTP/1.1\r\n", url.caminho);
    if (porta_padrao)
        usado += (size_t)snprintf(requisicao + usado, sizeof requisicao - usado,
                                 "Host: %s\r\n", url.host);
    else
        usado += (size_t)snprintf(requisicao + usado, sizeof requisicao - usado,
                                 "Host: %s:%s\r\n", url.host, porta);

    usado += (size_t)snprintf(requisicao + usado, sizeof requisicao - usado,
                             "User-Agent: bopac/%s\r\n"
                             "Accept: */*\r\n"
                             "Accept-Encoding: identity\r\n"
                             "Connection: close\r\n",
                             BOPAC_VERSAO);

    if (pedido->faixa != NULL)
        usado += (size_t)snprintf(requisicao + usado, sizeof requisicao - usado,
                                 "Range: %s\r\n", pedido->faixa);
    if (pedido->etag_se != NULL)
        usado += (size_t)snprintf(requisicao + usado, sizeof requisicao - usado,
                                 "If-None-Match: %s\r\n", pedido->etag_se);
    if (pedido->desde != NULL)
        usado += (size_t)snprintf(requisicao + usado, sizeof requisicao - usado,
                                 "If-Modified-Since: %s\r\n", pedido->desde);
    if (pedido->autorizacao != NULL)
        usado += (size_t)snprintf(requisicao + usado, sizeof requisicao - usado,
                                 "Authorization: %s\r\n", pedido->autorizacao);

    usado += (size_t)snprintf(requisicao + usado, sizeof requisicao - usado, "\r\n");

    if (conexao_escrever(&conexao, requisicao, usado) != 0) {
        conexao_fechar(&conexao);
        return BOPAC_ERRO_CONEXAO;
    }

    /* Lê a linha de status e os cabeçalhos. */
    memset(resposta, 0, sizeof *resposta);
    resposta->tamanho_conteudo = (unsigned long long)-1;

    char linha[1024];
    if (conexao_ler_linha(&conexao, linha, sizeof linha) < 0) {
        conexao_fechar(&conexao);
        return BOPAC_ERRO_HTTP;
    }

    int maior = 0, menor = 0;
    if (sscanf(linha, "HTTP/%d.%d %d", &maior, &menor, &resposta->status) != 3) {
        conexao_fechar(&conexao);
        return BOPAC_ERRO_HTTP;
    }

    int em_blocos = 0;

    while (conexao_ler_linha(&conexao, linha, sizeof linha) > 0) {
        char *dois_pontos = strchr(linha, ':');
        if (dois_pontos == NULL)
            continue;

        *dois_pontos = '\0';
        char *nome = texto_aparar(linha);
        char *valor = texto_aparar(dois_pontos + 1);

        if (strcasecmp(nome, "ETag") == 0)
            texto_copiar(resposta->etag, sizeof resposta->etag, valor);
        else if (strcasecmp(nome, "Last-Modified") == 0)
            texto_copiar(resposta->ultima_modificacao, sizeof resposta->ultima_modificacao, valor);
        else if (strcasecmp(nome, "Content-Type") == 0)
            texto_copiar(resposta->tipo_conteudo, sizeof resposta->tipo_conteudo, valor);
        else if (strcasecmp(nome, "Content-Length") == 0)
            resposta->tamanho_conteudo = strtoull(valor, NULL, 10);
        else if (strcasecmp(nome, "Transfer-Encoding") == 0)
            em_blocos = strcasestr(valor, "chunked") != NULL;
        else if (strcasecmp(nome, "Accept-Ranges") == 0)
            resposta->aceita_faixa = strcasecmp(valor, "bytes") == 0;
        else if (strcasecmp(nome, "Location") == 0)
            texto_copiar(resposta->local, sizeof resposta->local, valor);
    }

    /* Redirecionamento? */
    if ((resposta->status == 301 || resposta->status == 302 ||
         resposta->status == 303 || resposta->status == 307 ||
         resposta->status == 308) && resposta->local[0] != '\0' &&
        pedido->seguir_redirecionamentos != 0 &&
        profundidade < MAXIMO_REDIRECIONAMENTOS) {

        char novo[1024];
        conexao_fechar(&conexao);

        if (url_resolver(url_texto, resposta->local, novo, sizeof novo) != 0)
            return BOPAC_ERRO_HTTP;

        return http_obter_interno(novo, pedido, resposta, profundidade + 1);
    }

    /* Corpo */
    if (resposta->status == 304 || resposta->status == 204 ||
        pedido->destino == NULL) {
        conexao_fechar(&conexao);
        return 0;
    }

    int corpo;
    if (em_blocos)
        corpo = ler_corpo_em_blocos(&conexao, pedido->destino, pedido->contexto,
                                    &resposta->baixado);
    else if (resposta->tamanho_conteudo != (unsigned long long)-1)
        corpo = ler_corpo_com_tamanho(&conexao, resposta->tamanho_conteudo,
                                      pedido->destino, pedido->contexto,
                                      &resposta->baixado);
    else
        corpo = ler_corpo_ate_o_fim(&conexao, pedido->destino, pedido->contexto,
                                    &resposta->baixado);

    conexao_fechar(&conexao);
    return corpo;
}

int http_obter(const char *url, const HttpPedido *pedido, HttpResposta *resposta)
{
    if (url == NULL || resposta == NULL)
        return BOPAC_ERRO_ARGUMENTO;

    HttpPedido padrao;
    memset(&padrao, 0, sizeof padrao);
    padrao.seguir_redirecionamentos = 1;
    if (pedido == NULL)
        pedido = &padrao;

    return http_obter_interno(url, pedido, resposta, 0);
}

/* ----------------------------- Destinos --------------------------------- */

size_t http_destino_memoria(void *contexto, const void *dados, size_t tamanho)
{
    HttpMemoria *memoria = contexto;

    if (memoria->total + tamanho + 1 > memoria->capacidade) {
        size_t nova = memoria->capacidade > 0 ? memoria->capacidade : 4096;
        while (nova < memoria->total + tamanho + 1)
            nova *= 2;

        char *ampliado = realloc(memoria->dados, nova);
        if (ampliado == NULL)
            return 0;

        memoria->dados = ampliado;
        memoria->capacidade = nova;
    }

    memcpy(memoria->dados + memoria->total, dados, tamanho);
    memoria->total += tamanho;
    memoria->dados[memoria->total] = '\0';

    return tamanho;
}

size_t http_destino_arquivo(void *contexto, const void *dados, size_t tamanho)
{
    FILE *arquivo = contexto;
    return fwrite(dados, 1, tamanho, arquivo);
}
