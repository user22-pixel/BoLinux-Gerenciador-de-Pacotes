/* BoLinux - acesso aos repositórios (catálogo + cache + rede). */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "bopac/assinatura.h"
#include "bopac/bopac.h"
#include "bopac/formato.h"
#include "bopac/http.h"
#include "bopac/repositorio.h"
#include "bopac/sha256.h"
#include "bopac/texto.h"
#include "bopac/transferencia.h"
#include "bopac/url.h"
#include "bopac/versao.h"

int gerenciador_iniciar(Gerenciador *gerenciador, const char *caminho_catalogo,
                        const char *base_cache, char *erro, size_t tamanho_erro)
{
    if (gerenciador == NULL)
        return BOPAC_ERRO_ARGUMENTO;

    memset(gerenciador, 0, sizeof *gerenciador);

    if (catalogo_carregar(caminho_catalogo, &gerenciador->catalogo,
                          erro, tamanho_erro) != 0)
        return BOPAC_ERRO;

    if (cache_iniciar(&gerenciador->cache, base_cache) != 0) {
        catalogo_liberar(&gerenciador->catalogo);
        snprintf(erro, tamanho_erro, "não foi possível iniciar o cache");
        return BOPAC_ERRO;
    }

    return BOPAC_OK;
}

void gerenciador_encerrar(Gerenciador *gerenciador)
{
    if (gerenciador != NULL)
        catalogo_liberar(&gerenciador->catalogo);
}

/* Junta um caminho relativo à URL base do repositório. A base é sempre
 * um diretório (mesmo sem a barra final). */
static int resolver_em(const char *base, const char *relativo,
                       char *saida, size_t tamanho)
{
    char diretorio[1024];
    size_t comprimento = strlen(base);

    snprintf(diretorio, sizeof diretorio, "%s%s", base,
             comprimento > 0 && base[comprimento - 1] == '/' ? "" : "/");

    return url_resolver(diretorio, relativo, saida, tamanho);
}

static int bases_do_repositorio(const CatalogoRepositorio *repo,
                                const char *bases[], int maximo)
{
    int total = 0;
    bases[total++] = repo->url;

    for (int i = 0; i < repo->total_espelhos && total < maximo; i++)
        bases[total++] = repo->espelhos[i];

    return total;
}

static void montar_autorizacao(const CatalogoRepositorio *repo,
                               char *saida, size_t tamanho)
{
    saida[0] = '\0';

    if (repo->usuario[0] == '\0' || repo->senha_ambiente[0] == '\0')
        return;

    const char *senha = getenv(repo->senha_ambiente);
    if (senha == NULL)
        return;

    char credenciais[256];
    snprintf(credenciais, sizeof credenciais, "%s:%s", repo->usuario, senha);

    char codificado[512];
    if (texto_base64(credenciais, strlen(credenciais),
                     codificado, sizeof codificado) > 0)
        snprintf(saida, tamanho, "Basic %s", codificado);
}

static int obter_memoria(const char *url, const char *etag, const char *desde,
                         const char *autorizacao, HttpMemoria *memoria,
                         HttpResposta *resposta)
{
    HttpPedido pedido;
    memset(&pedido, 0, sizeof pedido);

    pedido.seguir_redirecionamentos = 1;
    pedido.tempo_limite = 30;
    pedido.etag_se = etag;
    pedido.desde = desde;
    pedido.autorizacao = autorizacao;
    pedido.destino = http_destino_memoria;
    pedido.contexto = memoria;

    return http_obter(url, &pedido, resposta);
}

/* Caminho local da chave pública; baixa se o catálogo indicar uma URL. */
static int caminho_da_chave(Gerenciador *gerenciador, const CatalogoRepositorio *repo,
                            char *saida, size_t tamanho, char *erro, size_t tamanho_erro)
{
    if (texto_comeca_com(repo->chave, "http://") ||
        texto_comeca_com(repo->chave, "https://")) {
        if (cache_caminho_chave(&gerenciador->cache, repo->nome, saida, tamanho) != 0)
            return -1;

        struct stat info;
        if (stat(saida, &info) == 0)
            return 0;

        HttpMemoria memoria = { 0 };
        HttpResposta resposta;
        if (obter_memoria(repo->chave, NULL, NULL, NULL, &memoria, &resposta) != 0 ||
            resposta.status != 200 || memoria.dados == NULL) {
            snprintf(erro, tamanho_erro, "não foi possível baixar a chave de %s",
                     repo->chave);
            free(memoria.dados);
            return -1;
        }

        if (cache_criar_diretorios(saida) != 0 ||
            texto_gravar_arquivo(saida, memoria.dados, memoria.total) != 0) {
            snprintf(erro, tamanho_erro, "não foi possível gravar a chave em %s", saida);
            free(memoria.dados);
            return -1;
        }

        free(memoria.dados);
        return 0;
    }

    /* Caminho relativo ao arquivo do catálogo, ou absoluto. */
    if (repo->chave[0] == '/') {
        texto_copiar(saida, tamanho, repo->chave);
        return 0;
    }

    char diretorio[512];
    texto_copiar(diretorio, sizeof diretorio, gerenciador->catalogo.caminho);

    char *barra = strrchr(diretorio, '/');
    if (barra != NULL)
        *barra = '\0';
    else
        diretorio[0] = '\0';

    int escrito = snprintf(saida, tamanho, "%s%s%s",
                           diretorio, diretorio[0] != '\0' ? "/" : "", repo->chave);
    if (escrito < 0 || (size_t)escrito >= tamanho)
        return -1;

    return 0;
}

int repositorio_atualizar(Gerenciador *gerenciador, const char *nome,
                          int *atualizado, char *erro, size_t tamanho_erro)
{
    if (atualizado != NULL)
        *atualizado = 0;

    const CatalogoRepositorio *repo = catalogo_buscar(&gerenciador->catalogo, nome);
    if (repo == NULL) {
        snprintf(erro, tamanho_erro, "repositório '%s' não está no catálogo", nome);
        return BOPAC_ERRO_NAO_ENCONTRADO;
    }

    char caminho_indice[1024], caminho_assinatura[1024], caminho_meta[1024];
    if (cache_caminho_indice(&gerenciador->cache, nome, caminho_indice, sizeof caminho_indice) != 0 ||
        cache_caminho_assinatura(&gerenciador->cache, nome, caminho_assinatura, sizeof caminho_assinatura) != 0 ||
        cache_caminho_meta(&gerenciador->cache, nome, caminho_meta, sizeof caminho_meta) != 0) {
        snprintf(erro, tamanho_erro, "caminhos do cache grandes demais");
        return BOPAC_ERRO;
    }

    if (cache_criar_diretorios(caminho_indice) != 0) {
        snprintf(erro, tamanho_erro, "não foi possível criar o cache em %s",
                 gerenciador->cache.base);
        return BOPAC_ERRO_ARQUIVO;
    }

    /* Metadados da última atualização (para ETag/Last-Modified). */
    char etag[256] = "", desde[128] = "", fingerprint_anterior[65] = "";
    Formato *meta = formato_carregar(caminho_meta, erro, tamanho_erro);
    if (meta != NULL) {
        const char *valor;
        if ((valor = formato_valor(meta, NULL, "etag", 0)) != NULL)
            texto_copiar(etag, sizeof etag, valor);
        if ((valor = formato_valor(meta, NULL, "ultima-modificacao", 0)) != NULL)
            texto_copiar(desde, sizeof desde, valor);
        if ((valor = formato_valor(meta, NULL, "chave-fingerprint", 0)) != NULL)
            texto_copiar(fingerprint_anterior, sizeof fingerprint_anterior, valor);
    }

    char autorizacao[600];
    montar_autorizacao(repo, autorizacao, sizeof autorizacao);

    const char *bases[1 + CATALOGO_MAXIMO_ESPELHOS];
    int total_bases = bases_do_repositorio(repo, bases, 1 + CATALOGO_MAXIMO_ESPELHOS);

    /* 1. Índice: tenta a URL principal e os espelhos. */
    HttpMemoria memoria = { 0 };
    HttpResposta resposta;
    memset(&resposta, 0, sizeof resposta);

    const char *base_ok = NULL;
    int houve_304 = 0;
    int ultimo_status = 0;

    for (int i = 0; i < total_bases && !houve_304 && base_ok == NULL; i++) {
        char url[1024];
        if (resolver_em(bases[i], "indice.bop", url, sizeof url) != 0)
            continue;

        memoria.total = 0;
        HttpResposta r;
        if (obter_memoria(url, etag[0] != '\0' ? etag : NULL,
                          desde[0] != '\0' ? desde : NULL,
                          autorizacao[0] != '\0' ? autorizacao : NULL,
                          &memoria, &r) != 0)
            continue;

        ultimo_status = r.status;
        if (r.status == 304) {
            houve_304 = 1;
            resposta = r;
        } else if (r.status == 200) {
            base_ok = bases[i];
            resposta = r;
        }
        /* 404/5xx: tenta o próximo espelho. */
    }

    if (houve_304) {
        free(memoria.dados);
        formato_destruir(meta);
        return BOPAC_OK;
    }

    if (base_ok == NULL) {
        if (ultimo_status != 0)
            snprintf(erro, tamanho_erro, "os servidores responderam %d (índice indisponível)",
                     ultimo_status);
        else
            snprintf(erro, tamanho_erro, "nenhum servidor do repositório %s respondeu", nome);
        free(memoria.dados);
        formato_destruir(meta);
        return ultimo_status != 0 ? BOPAC_ERRO_HTTP : BOPAC_ERRO_CONEXAO;
    }

    /* 2. Assinatura do índice. */
    HttpMemoria assinatura = { 0 };
    int tem_assinatura = 0;

    for (int i = 0; i < total_bases && !tem_assinatura; i++) {
        char url[1024];
        if (resolver_em(bases[i], "indice.bop.assinatura", url, sizeof url) != 0)
            continue;

        assinatura.total = 0;
        HttpResposta r;
        if (obter_memoria(url, NULL, NULL,
                          autorizacao[0] != '\0' ? autorizacao : NULL,
                          &assinatura, &r) == 0 && r.status == 200)
            tem_assinatura = 1;
    }

    if (!tem_assinatura || assinatura.total != ASSINATURA_TAMANHO) {
        snprintf(erro, tamanho_erro, "assinatura do índice não encontrada ou inválida");
        free(assinatura.dados);
        free(memoria.dados);
        formato_destruir(meta);
        return BOPAC_ERRO_ASSINATURA;
    }

    /* 3. Chave pública e verificação. */
    char caminho_chave[1024];
    if (caminho_da_chave(gerenciador, repo, caminho_chave, sizeof caminho_chave,
                         erro, tamanho_erro) != 0) {
        free(assinatura.dados);
        free(memoria.dados);
        formato_destruir(meta);
        return BOPAC_ERRO_ASSINATURA;
    }

    size_t tamanho_pem = 0;
    char *pem = texto_ler_arquivo(caminho_chave, &tamanho_pem);
    if (pem == NULL || tamanho_pem == 0) {
        snprintf(erro, tamanho_erro, "chave pública não encontrada em %s", caminho_chave);
        free(pem);
        free(assinatura.dados);
        free(memoria.dados);
        formato_destruir(meta);
        return BOPAC_ERRO_ASSINATURA;
    }

    char fingerprint[ASSINATURA_FINGERPRINT];
    if (assinatura_fingerprint(pem, fingerprint, sizeof fingerprint) != 0) {
        snprintf(erro, tamanho_erro, "chave pública inválida: %s", caminho_chave);
        goto falha_seguranca;
    }

    if (fingerprint_anterior[0] != '\0' && strcmp(fingerprint, fingerprint_anterior) != 0) {
        snprintf(erro, tamanho_erro,
                 "a chave pública do repositório %s mudou (esperada %s, obtida %s)",
                 nome, fingerprint_anterior, fingerprint);
        goto falha_seguranca;
    }

    if (assinatura_verificar(memoria.dados, memoria.total,
                             (const unsigned char *)assinatura.dados, assinatura.total,
                             pem) != BOPAC_OK) {
        snprintf(erro, tamanho_erro,
                 "assinatura inválida para o índice de %s (chave %s)", nome, fingerprint);
        goto falha_seguranca;
    }

    /* 4. Índice válido: analisa para garantir que o formato está correto. */
    {
        Indice *indice = indice_analisar(memoria.dados, memoria.total,
                                         erro, tamanho_erro);
        if (indice == NULL)
            goto falha_seguranca;
        indice_liberar(indice);
    }

    /* 5. Publica no cache (bytes crus: a assinatura cobre o arquivo inteiro). */
    if (texto_gravar_arquivo(caminho_indice, memoria.dados, memoria.total) != 0 ||
        texto_gravar_arquivo(caminho_assinatura, assinatura.dados, assinatura.total) != 0) {
        snprintf(erro, tamanho_erro, "não foi possível gravar o índice no cache");
        goto falha_seguranca;
    }

    Formato *nova = formato_criar();
    if (nova != NULL) {
        FormatoSecao *raiz = formato_adicionar_secao(nova, "");
        formato_definir(raiz, "url", base_ok);
        if (resposta.etag[0] != '\0')
            formato_definir(raiz, "etag", resposta.etag);
        if (resposta.ultima_modificacao[0] != '\0')
            formato_definir(raiz, "ultima-modificacao", resposta.ultima_modificacao);
        formato_definir(raiz, "chave-fingerprint", fingerprint);
        formato_salvar(nova, caminho_meta);
        formato_destruir(nova);
    }

    if (atualizado != NULL)
        *atualizado = 1;

    free(pem);
    free(assinatura.dados);
    free(memoria.dados);
    formato_destruir(meta);
    return BOPAC_OK;

falha_seguranca:
    free(pem);
    free(assinatura.dados);
    free(memoria.dados);
    formato_destruir(meta);
    return BOPAC_ERRO_ASSINATURA;
}

Indice *repositorio_indice(Gerenciador *gerenciador, const char *nome,
                           char *erro, size_t tamanho_erro)
{
    char caminho[1024];
    if (cache_caminho_indice(&gerenciador->cache, nome, caminho, sizeof caminho) != 0) {
        snprintf(erro, tamanho_erro, "caminho do índice grande demais");
        return NULL;
    }

    return indice_carregar(caminho, erro, tamanho_erro);
}

int repositorio_buscar(Gerenciador *gerenciador, const char *nome,
                       const char *restricao, const char *arquitetura,
                       ResultadoBusca *saida, char *erro, size_t tamanho_erro)
{
    const CatalogoRepositorio *ordenados[CATALOGO_MAXIMO_REPOSITORIOS];
    int total = catalogo_ordenar(&gerenciador->catalogo, ordenados,
                                 CATALOGO_MAXIMO_REPOSITORIOS);

    PacoteIndice melhor;
    char melhor_repositorio[64] = "";
    int tem_melhor = 0;
    int algum_indice = 0;

    memset(&melhor, 0, sizeof melhor);

    for (int i = 0; i < total; i++) {
        char erro_local[256];
        Indice *indice = repositorio_indice(gerenciador, ordenados[i]->nome,
                                            erro_local, sizeof erro_local);
        if (indice == NULL)
            continue;

        algum_indice = 1;
        const PacoteIndice *pacote = indice_encontrar(indice, nome, restricao, arquitetura);

        if (pacote != NULL &&
            (!tem_melhor || versao_comparar(pacote->versao, melhor.versao) > 0)) {
            melhor = *pacote;
            texto_copiar(melhor_repositorio, sizeof melhor_repositorio,
                         ordenados[i]->nome);
            tem_melhor = 1;
        }

        indice_liberar(indice);
    }

    if (!algum_indice) {
        snprintf(erro, tamanho_erro,
                 "nenhum índice em cache; atualize os repositórios primeiro");
        return BOPAC_ERRO_NAO_ENCONTRADO;
    }

    if (!tem_melhor) {
        snprintf(erro, tamanho_erro, "pacote '%s' não encontrado", nome);
        return BOPAC_ERRO_NAO_ENCONTRADO;
    }

    if (saida != NULL) {
        texto_copiar(saida->repositorio, sizeof saida->repositorio, melhor_repositorio);
        saida->pacote = melhor;
    }

    return BOPAC_OK;
}

int repositorio_obter_pacote(Gerenciador *gerenciador, const char *nome_repositorio,
                             const PacoteIndice *pacote,
                             char *saida, size_t tamanho_saida,
                             char *erro, size_t tamanho_erro)
{
    const CatalogoRepositorio *repo =
        catalogo_buscar(&gerenciador->catalogo, nome_repositorio);
    if (repo == NULL) {
        snprintf(erro, tamanho_erro, "repositório '%s' não está no catálogo", nome_repositorio);
        return BOPAC_ERRO_NAO_ENCONTRADO;
    }

    if (cache_caminho_pacote(&gerenciador->cache, pacote->sha256,
                             saida, tamanho_saida) != 0) {
        snprintf(erro, tamanho_erro, "caminho do pacote grande demais");
        return BOPAC_ERRO;
    }

    char hex[SHA256_HEX];
    struct stat info;
    if (stat(saida, &info) == 0 && S_ISREG(info.st_mode) &&
        sha256_arquivo_hex(saida, hex) == 0 && strcmp(hex, pacote->sha256) == 0)
        return BOPAC_OK; /* já está no cache e íntegro */

    if (cache_criar_diretorios(saida) != 0) {
        snprintf(erro, tamanho_erro, "não foi possível criar o cache de pacotes");
        return BOPAC_ERRO_ARQUIVO;
    }

    char autorizacao[600];
    montar_autorizacao(repo, autorizacao, sizeof autorizacao);

    const char *bases[1 + CATALOGO_MAXIMO_ESPELHOS];
    int total_bases = bases_do_repositorio(repo, bases, 1 + CATALOGO_MAXIMO_ESPELHOS);

    for (int i = 0; i < total_bases; i++) {
        char url[1024];
        if (resolver_em(bases[i], pacote->caminho, url, sizeof url) != 0)
            continue;

        Transferencia pedido;
        memset(&pedido, 0, sizeof pedido);
        pedido.url = url;
        pedido.destino = saida;
        pedido.sha256_esperado = pacote->sha256;
        pedido.tentativas = 2;
        pedido.retomar = 1;
        pedido.autorizacao = autorizacao[0] != '\0' ? autorizacao : NULL;

        ResultadoTransferencia resultado;
        char erro_local[256];

        if (transferencia_baixar(&pedido, &resultado, erro_local, sizeof erro_local) == 0)
            return BOPAC_OK;

        snprintf(erro, tamanho_erro, "%s", erro_local);
    }

    return BOPAC_ERRO_CONEXAO;
}
