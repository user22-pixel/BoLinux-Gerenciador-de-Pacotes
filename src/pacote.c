/* BoLinux - formato do pacote binário (.bop). */
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bopac/bopac.h"
#include "bopac/formato.h"
#include "bopac/pacote.h"
#include "bopac/sha256.h"
#include "bopac/texto.h"

static unsigned int ler_uint32(const unsigned char *p)
{
    return ((unsigned int)p[0] << 24) | ((unsigned int)p[1] << 16) |
           ((unsigned int)p[2] << 8) | (unsigned int)p[3];
}

static void gravar_uint32(unsigned char *p, unsigned int valor)
{
    p[0] = (unsigned char)(valor >> 24);
    p[1] = (unsigned char)(valor >> 16);
    p[2] = (unsigned char)(valor >> 8);
    p[3] = (unsigned char)valor;
}

/* Preenche tamanho/sha256 das seções [arquivo] a partir da árvore. */
static int preparar_manifesto(Formato *manifesto, const char *raiz,
                              char *erro, size_t tamanho_erro)
{
    int total = formato_total_secoes(manifesto, "arquivo");

    for (int i = 0; i < total; i++) {
        FormatoSecao *secao = (FormatoSecao *)formato_secao(manifesto, "arquivo", i);

        const char *caminho = NULL;
        const char *modo = NULL;
        for (size_t c = 0; c < secao->total; c++) {
            if (strcmp(secao->campos[c].chave, "caminho") == 0)
                caminho = secao->campos[c].valor;
            else if (strcmp(secao->campos[c].chave, "modo") == 0)
                modo = secao->campos[c].valor;
        }

        if (caminho == NULL || *caminho == '\0' || caminho[0] == '/') {
            snprintf(erro, tamanho_erro, "seção [arquivo] %d sem caminho relativo", i + 1);
            return -1;
        }

        char completo[1024];
        snprintf(completo, sizeof completo, "%s/%s", raiz, caminho);

        struct stat info;
        if (stat(completo, &info) != 0 || !S_ISREG(info.st_mode)) {
            snprintf(erro, tamanho_erro, "arquivo não encontrado: %s", completo);
            return -1;
        }

        char hex[SHA256_HEX];
        if (sha256_arquivo_hex(completo, hex) != 0) {
            snprintf(erro, tamanho_erro, "não foi possível ler %s", completo);
            return -1;
        }

        char numero[32];
        snprintf(numero, sizeof numero, "%llu", (unsigned long long)info.st_size);

        if (modo == NULL)
            formato_definir(secao, "modo", "0644");
        formato_definir(secao, "tamanho", numero);
        formato_definir(secao, "sha256", hex);
    }

    return 0;
}

int pacote_criar(const char *saida, const char *manifesto_texto,
                 const char *raiz_arquivos, char *erro, size_t tamanho_erro)
{
    if (saida == NULL || manifesto_texto == NULL || raiz_arquivos == NULL)
        return BOPAC_ERRO_ARGUMENTO;

    Formato *manifesto = formato_analisar(manifesto_texto, strlen(manifesto_texto),
                                          erro, tamanho_erro);
    if (manifesto == NULL)
        return BOPAC_ERRO_FORMATO;

    if (preparar_manifesto(manifesto, raiz_arquivos, erro, tamanho_erro) != 0) {
        formato_destruir(manifesto);
        return BOPAC_ERRO_FORMATO;
    }

    size_t tamanho_manifesto = 0;
    char *texto = formato_serializar(manifesto, &tamanho_manifesto);
    if (texto == NULL) {
        formato_destruir(manifesto);
        return BOPAC_ERRO_MEMORIA;
    }

    FILE *arquivo = fopen(saida, "wb");
    if (arquivo == NULL) {
        snprintf(erro, tamanho_erro, "não foi possível criar %s: %s", saida, strerror(errno));
        free(texto);
        formato_destruir(manifesto);
        return BOPAC_ERRO_ARQUIVO;
    }

    int resultado = BOPAC_OK;

    fwrite(PACOTE_MAGIA, 1, PACOTE_MAGIA_TAMANHO, arquivo);

    unsigned char cabecalho[4];
    gravar_uint32(cabecalho, (unsigned int)tamanho_manifesto);
    fwrite(cabecalho, 1, sizeof cabecalho, arquivo);
    fwrite(texto, 1, tamanho_manifesto, arquivo);

    int total = formato_total_secoes(manifesto, "arquivo");
    for (int i = 0; i < total && resultado == BOPAC_OK; i++) {
        const FormatoSecao *secao = formato_secao(manifesto, "arquivo", i);
        const char *caminho = NULL;

        for (size_t c = 0; c < secao->total; c++) {
            if (strcmp(secao->campos[c].chave, "caminho") == 0)
                caminho = secao->campos[c].valor;
        }

        char completo[1024];
        snprintf(completo, sizeof completo, "%s/%s", raiz_arquivos, caminho);

        FILE *origem = fopen(completo, "rb");
        if (origem == NULL) {
            snprintf(erro, tamanho_erro, "não foi possível ler %s", completo);
            resultado = BOPAC_ERRO_ARQUIVO;
            break;
        }

        char bloco[65536];
        size_t lidos;
        while ((lidos = fread(bloco, 1, sizeof bloco, origem)) > 0) {
            if (fwrite(bloco, 1, lidos, arquivo) != lidos) {
                snprintf(erro, tamanho_erro, "falha ao gravar %s", saida);
                resultado = BOPAC_ERRO_ARQUIVO;
                break;
            }
        }
        if (ferror(origem)) {
            snprintf(erro, tamanho_erro, "falha ao ler %s", completo);
            resultado = BOPAC_ERRO_ARQUIVO;
        }
        fclose(origem);
    }

    if (fclose(arquivo) != 0 && resultado == BOPAC_OK) {
        snprintf(erro, tamanho_erro, "falha ao fechar %s", saida);
        resultado = BOPAC_ERRO_ARQUIVO;
    }

    if (resultado != BOPAC_OK)
        remove(saida);

    free(texto);
    formato_destruir(manifesto);
    return resultado;
}

int pacote_ler_manifesto(const char *caminho, char **manifesto, size_t *tamanho,
                         char *erro, size_t tamanho_erro)
{
    if (manifesto == NULL)
        return BOPAC_ERRO_ARGUMENTO;

    *manifesto = NULL;
    if (tamanho != NULL)
        *tamanho = 0;

    size_t total_arquivo = 0;
    unsigned char *conteudo = (unsigned char *)texto_ler_arquivo(caminho, &total_arquivo);

    if (conteudo == NULL) {
        snprintf(erro, tamanho_erro, "não foi possível ler %s", caminho);
        return BOPAC_ERRO_ARQUIVO;
    }

    if (total_arquivo < PACOTE_MAGIA_TAMANHO + 4 ||
        memcmp(conteudo, PACOTE_MAGIA, PACOTE_MAGIA_TAMANHO) != 0) {
        snprintf(erro, tamanho_erro, "%s não é um pacote BoLinux válido", caminho);
        free(conteudo);
        return BOPAC_ERRO_FORMATO;
    }

    unsigned int tamanho_manifesto =
        ler_uint32(conteudo + PACOTE_MAGIA_TAMANHO);

    if (tamanho_manifesto == 0 ||
        (size_t)tamanho_manifesto > total_arquivo - PACOTE_MAGIA_TAMANHO - 4) {
        snprintf(erro, tamanho_erro, "%s tem manifesto truncado", caminho);
        free(conteudo);
        return BOPAC_ERRO_FORMATO;
    }

    char *texto = malloc((size_t)tamanho_manifesto + 1);
    if (texto == NULL) {
        free(conteudo);
        return BOPAC_ERRO_MEMORIA;
    }

    memcpy(texto, conteudo + PACOTE_MAGIA_TAMANHO + 4, tamanho_manifesto);
    texto[tamanho_manifesto] = '\0';

    *manifesto = texto;
    if (tamanho != NULL)
        *tamanho = tamanho_manifesto;

    free(conteudo);
    return BOPAC_OK;
}

static int criar_diretorios(const char *caminho)
{
    char copia[1024];
    texto_copiar(copia, sizeof copia, caminho);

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

int pacote_extrair(const char *caminho, const char *destino,
                   char *erro, size_t tamanho_erro)
{
    size_t total_arquivo = 0;
    unsigned char *conteudo = (unsigned char *)texto_ler_arquivo(caminho, &total_arquivo);
    if (conteudo == NULL) {
        snprintf(erro, tamanho_erro, "não foi possível ler %s", caminho);
        return BOPAC_ERRO_ARQUIVO;
    }

    if (total_arquivo < PACOTE_MAGIA_TAMANHO + 4 ||
        memcmp(conteudo, PACOTE_MAGIA, PACOTE_MAGIA_TAMANHO) != 0) {
        snprintf(erro, tamanho_erro, "%s não é um pacote BoLinux válido", caminho);
        free(conteudo);
        return BOPAC_ERRO_FORMATO;
    }

    unsigned int tamanho_manifesto = ler_uint32(conteudo + PACOTE_MAGIA_TAMANHO);
    size_t inicio_corpo = PACOTE_MAGIA_TAMANHO + 4 + tamanho_manifesto;

    if (tamanho_manifesto == 0 || inicio_corpo > total_arquivo) {
        snprintf(erro, tamanho_erro, "%s tem manifesto truncado", caminho);
        free(conteudo);
        return BOPAC_ERRO_FORMATO;
    }

    Formato *manifesto = formato_analisar((const char *)conteudo + PACOTE_MAGIA_TAMANHO + 4,
                                          tamanho_manifesto, erro, tamanho_erro);
    if (manifesto == NULL) {
        free(conteudo);
        return BOPAC_ERRO_FORMATO;
    }

    int resultado = BOPAC_OK;
    size_t deslocamento = inicio_corpo;
    int total = formato_total_secoes(manifesto, "arquivo");

    for (int i = 0; i < total && resultado == BOPAC_OK; i++) {
        const FormatoSecao *secao = formato_secao(manifesto, "arquivo", i);
        const char *caminho_rel = NULL;
        const char *sha_esperado = NULL;
        const char *modo_texto = NULL;
        unsigned long long tamanho = 0;

        for (size_t c = 0; c < secao->total; c++) {
            const char *chave = secao->campos[c].chave;
            const char *valor = secao->campos[c].valor;

            if (strcmp(chave, "caminho") == 0) caminho_rel = valor;
            else if (strcmp(chave, "sha256") == 0) sha_esperado = valor;
            else if (strcmp(chave, "modo") == 0) modo_texto = valor;
            else if (strcmp(chave, "tamanho") == 0) tamanho = strtoull(valor, NULL, 10);
        }

        if (caminho_rel == NULL || caminho_rel[0] == '/' || strstr(caminho_rel, "..") != NULL) {
            snprintf(erro, tamanho_erro, "caminho inválido no manifesto: %s",
                     caminho_rel != NULL ? caminho_rel : "(vazio)");
            resultado = BOPAC_ERRO_FORMATO;
            break;
        }

        if (deslocamento + tamanho > total_arquivo) {
            snprintf(erro, tamanho_erro, "conteúdo truncado em %s", caminho_rel);
            resultado = BOPAC_ERRO_FORMATO;
            break;
        }

        unsigned char hash[SHA256_TAMANHO];
        char hex[SHA256_HEX];
        sha256(conteudo + deslocamento, (size_t)tamanho, hash);
        sha256_para_hex(hash, hex);

        if (sha_esperado != NULL && strcmp(hex, sha_esperado) != 0) {
            snprintf(erro, tamanho_erro, "hash não confere para %s", caminho_rel);
            resultado = BOPAC_ERRO_HASH;
            break;
        }

        char completo[1024];
        snprintf(completo, sizeof completo, "%s/%s", destino, caminho_rel);

        if (criar_diretorios(completo) != 0 ||
            texto_gravar_arquivo(completo, conteudo + deslocamento, (size_t)tamanho) != 0) {
            snprintf(erro, tamanho_erro, "não foi possível gravar %s", completo);
            resultado = BOPAC_ERRO_ARQUIVO;
            break;
        }

        if (modo_texto != NULL)
            chmod(completo, (mode_t)strtoul(modo_texto, NULL, 8));

        deslocamento += (size_t)tamanho;
    }

    formato_destruir(manifesto);
    free(conteudo);
    return resultado;
}
