/* BoLinux - índice de pacotes de um repositório. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bopac/arquitetura.h"
#include "bopac/formato.h"
#include "bopac/indice.h"
#include "bopac/texto.h"
#include "bopac/versao.h"

#define FORMATO_INDICE "1"

Indice *indice_criar(const char *repositorio)
{
    Indice *indice = calloc(1, sizeof *indice);
    if (indice == NULL)
        return NULL;

    texto_copiar(indice->repositorio, sizeof indice->repositorio,
                 repositorio != NULL ? repositorio : "principal");
    return indice;
}

void indice_liberar(Indice *indice)
{
    if (indice == NULL)
        return;
    free(indice->pacotes);
    free(indice);
}

int indice_validar_pacote(const PacoteIndice *pacote, char *erro, size_t tamanho_erro)
{
    if (pacote->nome[0] == '\0') {
        snprintf(erro, tamanho_erro, "pacote sem nome");
        return -1;
    }
    if (!versao_valida(pacote->versao)) {
        snprintf(erro, tamanho_erro, "pacote %s com versão inválida: '%s'",
                 pacote->nome, pacote->versao);
        return -1;
    }
    if (!arquitetura_valida(pacote->arquitetura)) {
        snprintf(erro, tamanho_erro, "pacote %s com arquitetura inválida: '%s'",
                 pacote->nome, pacote->arquitetura);
        return -1;
    }
    if (strlen(pacote->sha256) != 64) {
        snprintf(erro, tamanho_erro, "pacote %s com sha256 inválido", pacote->nome);
        return -1;
    }
    for (const char *p = pacote->sha256; *p != '\0'; p++) {
        int hex = (*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f');
        if (!hex) {
            snprintf(erro, tamanho_erro, "pacote %s com sha256 inválido", pacote->nome);
            return -1;
        }
    }
    if (pacote->caminho[0] == '\0' || pacote->caminho[0] == '/') {
        snprintf(erro, tamanho_erro,
                 "pacote %s com caminho inválido (deve ser relativo)", pacote->nome);
        return -1;
    }

    return 0;
}

static void juntar_lista(char *saida, size_t tamanho, const Formato *formato,
                         const char *campo)
{
    saida[0] = '\0';
    size_t usado = 0;

    for (int i = 0; ; i++) {
        const char *valor = formato_valor(formato, "pacote", campo, i);
        if (valor == NULL)
            break;

        int escrito = snprintf(saida + usado, tamanho - usado, "%s%s",
                               usado > 0 ? ", " : "", valor);
        if (escrito < 0 || (size_t)escrito >= tamanho - usado)
            break;
        usado += (size_t)escrito;
    }
}

Indice *indice_analisar(const char *texto, size_t tamanho,
                        char *erro, size_t tamanho_erro)
{
    Formato *formato = formato_analisar(texto, tamanho, erro, tamanho_erro);
    if (formato == NULL)
        return NULL;

    const char *versao_formato = formato_valor(formato, NULL, "formato", 0);
    if (versao_formato == NULL || strcmp(versao_formato, FORMATO_INDICE) != 0) {
        snprintf(erro, tamanho_erro, "índice com formato desconhecido (esperado %s)",
                 FORMATO_INDICE);
        formato_destruir(formato);
        return NULL;
    }

    const char *repositorio = formato_valor(formato, NULL, "repositorio", 0);
    if (repositorio == NULL || *repositorio == '\0') {
        snprintf(erro, tamanho_erro, "índice sem 'repositorio'");
        formato_destruir(formato);
        return NULL;
    }

    Indice *indice = indice_criar(repositorio);
    if (indice == NULL) {
        snprintf(erro, tamanho_erro, "memória insuficiente");
        formato_destruir(formato);
        return NULL;
    }

    const char *gerado = formato_valor(formato, NULL, "gerado", 0);
    if (gerado != NULL)
        texto_copiar(indice->gerado, sizeof indice->gerado, gerado);

    int total = formato_total_secoes(formato, "pacote");
    if (total > 0) {
        indice->pacotes = calloc((size_t)total, sizeof(PacoteIndice));
        if (indice->pacotes == NULL) {
            snprintf(erro, tamanho_erro, "memória insuficiente");
            indice_liberar(indice);
            formato_destruir(formato);
            return NULL;
        }
    }

    for (int i = 0; i < total; i++) {
        PacoteIndice *pacote = &indice->pacotes[indice->total];
        const char *valor;

        memset(pacote, 0, sizeof *pacote);

        valor = formato_valor(formato, "pacote", "nome", i);
        if (valor == NULL)
            goto falha;
        texto_copiar(pacote->nome, sizeof pacote->nome, valor);

        valor = formato_valor(formato, "pacote", "versao", i);
        if (valor == NULL)
            goto falha;
        texto_copiar(pacote->versao, sizeof pacote->versao, valor);

        valor = formato_valor(formato, "pacote", "build", i);
        if (valor != NULL)
            texto_copiar(pacote->build, sizeof pacote->build, valor);

        valor = formato_valor(formato, "pacote", "arquitetura", i);
        if (valor == NULL)
            goto falha;
        texto_copiar(pacote->arquitetura, sizeof pacote->arquitetura, valor);

        valor = formato_valor(formato, "pacote", "descricao", i);
        if (valor != NULL)
            texto_copiar(pacote->descricao, sizeof pacote->descricao, valor);

        valor = formato_valor(formato, "pacote", "data", i);
        if (valor != NULL)
            texto_copiar(pacote->data, sizeof pacote->data, valor);

        juntar_lista(pacote->dependencias, sizeof pacote->dependencias, formato,
                     "dependencia");
        juntar_lista(pacote->conflitos, sizeof pacote->conflitos, formato, "conflito");
        juntar_lista(pacote->fornece, sizeof pacote->fornece, formato, "fornece");

        valor = formato_valor(formato, "pacote", "tamanho", i);
        if (valor != NULL)
            pacote->tamanho = strtoull(valor, NULL, 10);

        valor = formato_valor(formato, "pacote", "sha256", i);
        if (valor == NULL)
            goto falha;
        texto_copiar(pacote->sha256, sizeof pacote->sha256, valor);

        valor = formato_valor(formato, "pacote", "caminho", i);
        if (valor == NULL)
            goto falha;
        texto_copiar(pacote->caminho, sizeof pacote->caminho, valor);

        if (indice_validar_pacote(pacote, erro, tamanho_erro) != 0) {
            indice_liberar(indice);
            formato_destruir(formato);
            return NULL;
        }

        indice->total++;
    }

    formato_destruir(formato);
    indice_ordenar(indice);
    return indice;

falha:
    snprintf(erro, tamanho_erro, "pacote %d sem campo obrigatório", indice->total + 1);
    indice_liberar(indice);
    formato_destruir(formato);
    return NULL;
}

Indice *indice_carregar(const char *caminho, char *erro, size_t tamanho_erro)
{
    size_t tamanho = 0;
    char *conteudo = texto_ler_arquivo(caminho, &tamanho);

    if (conteudo == NULL) {
        snprintf(erro, tamanho_erro, "não foi possível ler %s", caminho);
        return NULL;
    }

    Indice *indice = indice_analisar(conteudo, tamanho, erro, tamanho_erro);
    free(conteudo);
    return indice;
}

int indice_adicionar(Indice *indice, const PacoteIndice *pacote)
{
    if (indice == NULL || pacote == NULL)
        return -1;

    PacoteIndice *novos = realloc(indice->pacotes,
                                  (size_t)(indice->total + 1) * sizeof(PacoteIndice));
    if (novos == NULL)
        return -1;

    indice->pacotes = novos;
    indice->pacotes[indice->total] = *pacote;
    indice->total++;
    return 0;
}

static void adicionar_lista(FormatoSecao *secao, const char *campo, const char *lista)
{
    if (lista == NULL || *lista == '\0')
        return;

    char copia[512];
    texto_copiar(copia, sizeof copia, lista);

    char *itens[32];
    int total = texto_dividir(copia, ',', itens, 32);
    for (int i = 0; i < total; i++)
        formato_adicionar(secao, campo, itens[i]);
}

int indice_salvar(const Indice *indice, const char *caminho)
{
    Formato *formato = formato_criar();
    if (formato == NULL)
        return -1;

    FormatoSecao *raiz = formato_adicionar_secao(formato, "");
    formato_definir(raiz, "formato", FORMATO_INDICE);
    formato_definir(raiz, "repositorio", indice->repositorio);
    if (indice->gerado[0] != '\0')
        formato_definir(raiz, "gerado", indice->gerado);

    for (int i = 0; i < indice->total; i++) {
        const PacoteIndice *pacote = &indice->pacotes[i];
        FormatoSecao *secao = formato_adicionar_secao(formato, "pacote");
        if (secao == NULL) {
            formato_destruir(formato);
            return -1;
        }

        char numero[32];
        formato_definir(secao, "nome", pacote->nome);
        formato_definir(secao, "versao", pacote->versao);
        if (pacote->build[0] != '\0')
            formato_definir(secao, "build", pacote->build);
        formato_definir(secao, "arquitetura", pacote->arquitetura);
        if (pacote->descricao[0] != '\0')
            formato_definir(secao, "descricao", pacote->descricao);
        if (pacote->data[0] != '\0')
            formato_definir(secao, "data", pacote->data);

        adicionar_lista(secao, "dependencia", pacote->dependencias);
        adicionar_lista(secao, "conflito", pacote->conflitos);
        adicionar_lista(secao, "fornece", pacote->fornece);

        snprintf(numero, sizeof numero, "%llu", pacote->tamanho);
        formato_definir(secao, "tamanho", numero);
        formato_definir(secao, "sha256", pacote->sha256);
        formato_definir(secao, "caminho", pacote->caminho);
    }

    int resultado = formato_salvar(formato, caminho);
    formato_destruir(formato);
    return resultado;
}

static int comparar_pacotes(const void *a, const void *b)
{
    const PacoteIndice *pa = a;
    const PacoteIndice *pb = b;

    int nome = strcmp(pa->nome, pb->nome);
    if (nome != 0)
        return nome;

    int versao = versao_comparar(pb->versao, pa->versao); /* mais nova primeiro */
    if (versao != 0)
        return versao;

    /* Mesma versão: a build mais nova vem antes (é sempre o número 1). */
    int build = versao_comparar(pb->build, pa->build);
    if (build != 0)
        return build;

    return strcmp(pa->arquitetura, pb->arquitetura);
}

void indice_ordenar(Indice *indice)
{
    if (indice != NULL && indice->total > 1)
        qsort(indice->pacotes, (size_t)indice->total, sizeof(PacoteIndice),
              comparar_pacotes);
}

const PacoteIndice *indice_encontrar(const Indice *indice, const char *nome,
                                    const char *restricao, const char *arquitetura)
{
    const PacoteIndice *melhor = NULL;

    if (indice == NULL || nome == NULL)
        return NULL;

    for (int i = 0; i < indice->total; i++) {
        const PacoteIndice *pacote = &indice->pacotes[i];

        if (strcmp(pacote->nome, nome) != 0)
            continue;
        if (arquitetura != NULL && !arquitetura_compativel(pacote->arquitetura, arquitetura))
            continue;
        if (!versao_atende(pacote->versao, restricao))
            continue;

        if (melhor == NULL || versao_comparar(pacote->versao, melhor->versao) > 0)
            melhor = pacote;
    }

    return melhor;
}
