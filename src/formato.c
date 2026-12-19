/* BoLinux - formato textual de metadados (seções e chave = valor). */
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bopac/bopac.h"
#include "bopac/formato.h"
#include "bopac/texto.h"

/* ------------------------------- Memória -------------------------------- */

static int crescer(void **lista, size_t *capacidade, size_t total, size_t item)
{
    if (total < *capacidade)
        return 0;

    size_t nova = *capacidade == 0 ? 8 : *capacidade * 2;
    void *ampliado = realloc(*lista, nova * item);
    if (ampliado == NULL)
        return -1;

    *lista = ampliado;
    *capacidade = nova;
    return 0;
}

static FormatoSecao *nova_secao(Formato *formato, const char *nome)
{
    if (crescer((void **)&formato->secoes, &formato->capacidade,
                formato->total, sizeof(FormatoSecao)) != 0)
        return NULL;

    FormatoSecao *secao = &formato->secoes[formato->total];
    memset(secao, 0, sizeof *secao);
    secao->nome = texto_duplicar(nome != NULL ? nome : "");
    if (secao->nome == NULL)
        return NULL;

    formato->total++;
    return secao;
}

Formato *formato_criar(void)
{
    Formato *formato = calloc(1, sizeof *formato);
    if (formato == NULL)
        return NULL;

    /* Seção raiz sempre existe. */
    if (nova_secao(formato, "") == NULL) {
        formato_destruir(formato);
        return NULL;
    }

    return formato;
}

void formato_destruir(Formato *formato)
{
    if (formato == NULL)
        return;

    for (size_t i = 0; i < formato->total; i++) {
        FormatoSecao *secao = &formato->secoes[i];
        for (size_t j = 0; j < secao->total; j++) {
            free(secao->campos[j].chave);
            free(secao->campos[j].valor);
        }
        free(secao->campos);
        free(secao->nome);
    }
    free(formato->secoes);
    free(formato);
}

/* ------------------------------- Análise -------------------------------- */

Formato *formato_analisar(const char *texto, size_t tamanho,
                          char *erro, size_t tamanho_erro)
{
    Formato *formato = formato_criar();
    if (formato == NULL) {
        texto_copiar(erro, tamanho_erro, "memória insuficiente");
        return NULL;
    }

    FormatoSecao *atual = &formato->secoes[0];
    size_t linha_numero = 0;
    size_t inicio = 0;

    while (inicio < tamanho) {
        size_t fim = inicio;
        while (fim < tamanho && texto[fim] != '\n')
            fim++;

        size_t comprimento = fim - inicio;
        char *linha = malloc(comprimento + 1);
        if (linha == NULL)
            goto falha_memoria;
        memcpy(linha, texto + inicio, comprimento);
        linha[comprimento] = '\0';

        inicio = fim + 1;
        linha_numero++;

        char *conteudo = texto_aparar(linha);

        if (*conteudo == '\0' || *conteudo == '#') {
            free(linha);
            continue;
        }

        if (*conteudo == '[') {
            char *fecha = strchr(conteudo, ']');
            if (fecha == NULL) {
                snprintf(erro, tamanho_erro, "linha %zu: seção sem ']'", linha_numero);
                free(linha);
                formato_destruir(formato);
                return NULL;
            }
            *fecha = '\0';
            char *nome = texto_aparar(conteudo + 1);
            if (*nome == '\0') {
                snprintf(erro, tamanho_erro, "linha %zu: seção sem nome", linha_numero);
                free(linha);
                formato_destruir(formato);
                return NULL;
            }
            atual = nova_secao(formato, nome);
            if (atual == NULL)
                goto falha_memoria;
        } else {
            char *igual = strchr(conteudo, '=');
            if (igual == NULL) {
                snprintf(erro, tamanho_erro,
                         "linha %zu: esperado 'chave = valor'", linha_numero);
                free(linha);
                formato_destruir(formato);
                return NULL;
            }
            *igual = '\0';
            char *chave = texto_aparar(conteudo);
            char *valor = texto_aparar(igual + 1);

            if (*chave == '\0') {
                snprintf(erro, tamanho_erro, "linha %zu: chave vazia", linha_numero);
                free(linha);
                formato_destruir(formato);
                return NULL;
            }

            if (formato_adicionar(atual, chave, valor) != 0)
                goto falha_memoria;
        }

        free(linha);
    }

    return formato;

falha_memoria:
    texto_copiar(erro, tamanho_erro, "memória insuficiente");
    formato_destruir(formato);
    return NULL;
}

Formato *formato_carregar(const char *caminho, char *erro, size_t tamanho_erro)
{
    FILE *arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        snprintf(erro, tamanho_erro, "não foi possível abrir %s: %s",
                 caminho, strerror(errno));
        return NULL;
    }

    if (fseek(arquivo, 0, SEEK_END) != 0) {
        fclose(arquivo);
        snprintf(erro, tamanho_erro, "não foi possível ler %s", caminho);
        return NULL;
    }
    long tamanho = ftell(arquivo);
    rewind(arquivo);

    if (tamanho < 0) {
        fclose(arquivo);
        snprintf(erro, tamanho_erro, "não foi possível ler %s", caminho);
        return NULL;
    }

    char *conteudo = malloc((size_t)tamanho + 1);
    if (conteudo == NULL) {
        fclose(arquivo);
        snprintf(erro, tamanho_erro, "memória insuficiente");
        return NULL;
    }

    size_t lidos = fread(conteudo, 1, (size_t)tamanho, arquivo);
    fclose(arquivo);
    conteudo[lidos] = '\0';

    Formato *formato = formato_analisar(conteudo, lidos, erro, tamanho_erro);
    free(conteudo);
    return formato;
}

/* ----------------------------- Serialização ----------------------------- */

static void escrever_escapado(FILE *saida, const char *texto)
{
    for (const char *p = texto; *p != '\0'; p++) {
        if (*p == '\n' || *p == '\r')
            fputc(' ', saida);
        else
            fputc(*p, saida);
    }
}

static void escrever_secao(FILE *saida, const FormatoSecao *secao)
{
    if (secao->nome[0] != '\0')
        fprintf(saida, "[%s]\n", secao->nome);

    for (size_t i = 0; i < secao->total; i++) {
        fprintf(saida, "%s = ", secao->campos[i].chave);
        escrever_escapado(saida, secao->campos[i].valor);
        fputc('\n', saida);
    }
}

char *formato_serializar(const Formato *formato, size_t *tamanho)
{
    char *conteudo = NULL;
    size_t comprimento = 0;
    FILE *saida = open_memstream(&conteudo, &comprimento);

    if (saida == NULL)
        return NULL;

    for (size_t i = 0; i < formato->total; i++) {
        if (i > 0)
            fputc('\n', saida);
        escrever_secao(saida, &formato->secoes[i]);
    }

    if (fclose(saida) != 0) {
        free(conteudo);
        return NULL;
    }

    if (tamanho != NULL)
        *tamanho = comprimento;

    return conteudo;
}

/* Grava no lugar de forma atômica: temporário no mesmo diretório + rename. */
int formato_salvar(const Formato *formato, const char *caminho)
{
    size_t tamanho = 0;
    char *conteudo = formato_serializar(formato, &tamanho);
    if (conteudo == NULL)
        return BOPAC_ERRO_MEMORIA;

    char *temporario = NULL;
    if (asprintf(&temporario, "%s.tmp", caminho) < 0) {
        free(conteudo);
        return BOPAC_ERRO_MEMORIA;
    }

    FILE *arquivo = fopen(temporario, "wb");
    if (arquivo == NULL) {
        free(temporario);
        free(conteudo);
        return BOPAC_ERRO_ARQUIVO;
    }

    size_t escritos = fwrite(conteudo, 1, tamanho, arquivo);
    int resultado = (escritos == tamanho && fflush(arquivo) == 0) ? 0 : -1;
    fclose(arquivo);
    free(conteudo);

    if (resultado != 0 || rename(temporario, caminho) != 0) {
        remove(temporario);
        free(temporario);
        return BOPAC_ERRO_ARQUIVO;
    }

    free(temporario);
    return BOPAC_OK;
}

/* ------------------------------ Consulta -------------------------------- */

const char *formato_valor(const Formato *formato, const char *secao,
                          const char *chave, int ocorrencia)
{
    if (formato == NULL)
        return NULL;

    int contador = 0;
    for (size_t i = 0; i < formato->total; i++) {
        const FormatoSecao *s = &formato->secoes[i];
        if (!texto_igual(s->nome, secao != NULL ? secao : ""))
            continue;

        for (size_t j = 0; j < s->total; j++) {
            if (strcmp(s->campos[j].chave, chave) != 0)
                continue;
            if (contador == ocorrencia)
                return s->campos[j].valor;
            contador++;
        }
    }

    return NULL;
}

int formato_total_secoes(const Formato *formato, const char *secao)
{
    int total = 0;
    for (size_t i = 0; formato != NULL && i < formato->total; i++) {
        if (texto_igual(formato->secoes[i].nome, secao != NULL ? secao : ""))
            total++;
    }
    return total;
}

const FormatoSecao *formato_secao(const Formato *formato, const char *secao,
                                  int indice)
{
    int contador = 0;
    for (size_t i = 0; formato != NULL && i < formato->total; i++) {
        if (!texto_igual(formato->secoes[i].nome, secao != NULL ? secao : ""))
            continue;
        if (contador == indice)
            return &formato->secoes[i];
        contador++;
    }
    return NULL;
}

/* ---------------------------- Construção --------------------------------- */

FormatoSecao *formato_adicionar_secao(Formato *formato, const char *nome)
{
    if (formato == NULL)
        return NULL;
    return nova_secao(formato, nome);
}

static int adicionar_campo(FormatoSecao *secao, const char *chave, const char *valor)
{
    if (secao == NULL || chave == NULL || valor == NULL)
        return BOPAC_ERRO_ARGUMENTO;

    if (crescer((void **)&secao->campos, &secao->capacidade,
                secao->total, sizeof(FormatoCampo)) != 0)
        return BOPAC_ERRO_MEMORIA;

    FormatoCampo *campo = &secao->campos[secao->total];
    campo->chave = texto_duplicar(chave);
    campo->valor = texto_duplicar(valor);
    if (campo->chave == NULL || campo->valor == NULL) {
        free(campo->chave);
        free(campo->valor);
        return BOPAC_ERRO_MEMORIA;
    }

    secao->total++;
    return BOPAC_OK;
}

int formato_adicionar(FormatoSecao *secao, const char *chave, const char *valor)
{
    return adicionar_campo(secao, chave, valor);
}

int formato_definir(FormatoSecao *secao, const char *chave, const char *valor)
{
    if (secao == NULL || chave == NULL || valor == NULL)
        return BOPAC_ERRO_ARGUMENTO;

    for (size_t i = 0; i < secao->total; i++) {
        if (strcmp(secao->campos[i].chave, chave) != 0)
            continue;

        char *copia = texto_duplicar(valor);
        if (copia == NULL)
            return BOPAC_ERRO_MEMORIA;
        free(secao->campos[i].valor);
        secao->campos[i].valor = copia;
        return BOPAC_OK;
    }

    return adicionar_campo(secao, chave, valor);
}
