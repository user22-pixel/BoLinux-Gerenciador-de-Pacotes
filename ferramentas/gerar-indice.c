/* BoLinux - gera o índice de um repositório a partir dos pacotes.
 *
 * Uso: gerar-indice <raiz-repositorio> <nome-repositorio> [chave-privada.pem]
 *
 * Varre a pasta indicada procurando arquivos .bop, lê o manifesto
 * de cada pacote, calcula tamanho e sha256 e grava <raiz>/indice.bop. Com
 * a chave privada, grava também <raiz>/indice.bop.assinatura.
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "bopac/assinatura.h"
#include "bopac/formato.h"
#include "bopac/indice.h"
#include "bopac/pacote.h"
#include "bopac/sha256.h"
#include "bopac/texto.h"

static void juntar_lista(const Formato *manifesto, const char *campo,
                         char *saida, size_t tamanho)
{
    saida[0] = '\0';
    size_t usado = 0;

    for (int i = 0; ; i++) {
        const char *valor = formato_valor(manifesto, "pacote", campo, i);
        if (valor == NULL)
            break;
        int escrito = snprintf(saida + usado, tamanho - usado, "%s%s",
                               usado > 0 ? ", " : "", valor);
        if (escrito < 0 || (size_t)escrito >= tamanho - usado)
            break;
        usado += (size_t)escrito;
    }
}

static int varrer(const char *diretorio, const char *raiz, Indice *indice,
                  char *erro, size_t tamanho_erro)
{
    DIR *pasta = opendir(diretorio);
    if (pasta == NULL) {
        snprintf(erro, tamanho_erro, "não foi possível abrir %s", diretorio);
        return -1;
    }

    int resultado = 0;
    struct dirent *entrada;

    while ((entrada = readdir(pasta)) != NULL) {
        if (strcmp(entrada->d_name, ".") == 0 || strcmp(entrada->d_name, "..") == 0)
            continue;

        char caminho[1024];
        snprintf(caminho, sizeof caminho, "%s/%s", diretorio, entrada->d_name);

        struct stat info;
        if (lstat(caminho, &info) != 0)
            continue;

        if (S_ISDIR(info.st_mode)) {
            if (varrer(caminho, raiz, indice, erro, tamanho_erro) != 0)
                resultado = -1;
            continue;
        }

        if (!S_ISREG(info.st_mode))
            continue;

        size_t comprimento = strlen(entrada->d_name);
        if (comprimento < 5 || strcmp(entrada->d_name + comprimento - 4, ".bop") != 0)
            continue;

        /* O próprio índice termina em .bop, mas não é um pacote. */
        if (strcmp(entrada->d_name, "indice.bop") == 0)
            continue;

        char *manifesto_texto = NULL;
        if (pacote_ler_manifesto(caminho, &manifesto_texto, NULL,
                                 erro, tamanho_erro) != 0) {
            resultado = -1;
            continue;
        }

        Formato *manifesto = formato_analisar(manifesto_texto, strlen(manifesto_texto),
                                              erro, tamanho_erro);
        free(manifesto_texto);

        if (manifesto == NULL) {
            resultado = -1;
            continue;
        }

        PacoteIndice pacote;
        memset(&pacote, 0, sizeof pacote);

        const char *valor;
        if ((valor = formato_valor(manifesto, "pacote", "nome", 0)) != NULL)
            texto_copiar(pacote.nome, sizeof pacote.nome, valor);
        if ((valor = formato_valor(manifesto, "pacote", "versao", 0)) != NULL)
            texto_copiar(pacote.versao, sizeof pacote.versao, valor);
        if ((valor = formato_valor(manifesto, "pacote", "build", 0)) != NULL)
            texto_copiar(pacote.build, sizeof pacote.build, valor);
        if ((valor = formato_valor(manifesto, "pacote", "arquitetura", 0)) != NULL)
            texto_copiar(pacote.arquitetura, sizeof pacote.arquitetura, valor);
        if ((valor = formato_valor(manifesto, "pacote", "descricao", 0)) != NULL)
            texto_copiar(pacote.descricao, sizeof pacote.descricao, valor);
        if ((valor = formato_valor(manifesto, "pacote", "data", 0)) != NULL)
            texto_copiar(pacote.data, sizeof pacote.data, valor);
        else {
            /* Sem data no pacote: vale o momento da publicação no índice. */
            time_t agora = time(NULL);
            struct tm tm_agora;
            gmtime_r(&agora, &tm_agora);
            strftime(pacote.data, sizeof pacote.data,
                     "%Y-%m-%dT%H:%M:%SZ", &tm_agora);
        }

        juntar_lista(manifesto, "dependencia", pacote.dependencias, sizeof pacote.dependencias);
        juntar_lista(manifesto, "conflito", pacote.conflitos, sizeof pacote.conflitos);
        juntar_lista(manifesto, "fornece", pacote.fornece, sizeof pacote.fornece);

        pacote.tamanho = (unsigned long long)info.st_size;
        if (sha256_arquivo_hex(caminho, pacote.sha256) != 0) {
            snprintf(erro, tamanho_erro, "não foi possível calcular o hash de %.400s", caminho);
            formato_destruir(manifesto);
            resultado = -1;
            continue;
        }

        const char *relativo = caminho + strlen(raiz);
        while (*relativo == '/')
            relativo++;
        texto_copiar(pacote.caminho, sizeof pacote.caminho, relativo);

        if (indice_validar_pacote(&pacote, erro, tamanho_erro) != 0) {
            formato_destruir(manifesto);
            resultado = -1;
            continue;
        }

        if (indice_adicionar(indice, &pacote) != 0) {
            snprintf(erro, tamanho_erro, "memória insuficiente");
            formato_destruir(manifesto);
            resultado = -1;
            break;
        }

        formato_destruir(manifesto);
    }

    closedir(pasta);
    return resultado;
}

int main(int argc, char **argv)
{
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Uso: %s <raiz-repositorio> <nome-repositorio> [chave-privada.pem]\n",
                argv[0]);
        return 2;
    }

    const char *raiz = argv[1];
    char erro[512] = "";

    Indice *indice = indice_criar(argv[2]);
    if (indice == NULL) {
        fprintf(stderr, "gerar-indice: memória insuficiente\n");
        return 1;
    }

    time_t agora = time(NULL);
    struct tm tm_agora;
    gmtime_r(&agora, &tm_agora);
    strftime(indice->gerado, sizeof indice->gerado, "%Y-%m-%dT%H:%M:%SZ", &tm_agora);

    char pasta_pacotes[1024];
    snprintf(pasta_pacotes, sizeof pasta_pacotes, "%s", raiz);

    struct stat info;
    if (stat(pasta_pacotes, &info) != 0 || !S_ISDIR(info.st_mode)) {
        fprintf(stderr, "gerar-indice: %s não existe\n", pasta_pacotes);
        indice_liberar(indice);
        return 1;
    }

    if (varrer(pasta_pacotes, raiz, indice, erro, sizeof erro) != 0) {
        fprintf(stderr, "gerar-indice: %s\n", erro);
        /* Continua: publica o que foi encontrado, mas avisa. */
    }

    indice_ordenar(indice);

    char caminho_indice[1024];
    snprintf(caminho_indice, sizeof caminho_indice, "%s/indice.bop", raiz);

    if (indice_salvar(indice, caminho_indice) != 0) {
        fprintf(stderr, "gerar-indice: não foi possível gravar %s\n", caminho_indice);
        indice_liberar(indice);
        return 1;
    }

    printf("Índice gerado: %s (%d pacote%s)\n", caminho_indice, indice->total,
           indice->total == 1 ? "" : "s");

    indice_liberar(indice);

    if (argc == 4) {
        size_t tamanho = 0, tamanho_chave = 0;
        char *dados = texto_ler_arquivo(caminho_indice, &tamanho);
        char *chave = texto_ler_arquivo(argv[3], &tamanho_chave);

        if (dados == NULL || chave == NULL) {
            fprintf(stderr, "gerar-indice: não foi possível ler %s\n",
                    dados == NULL ? caminho_indice : argv[3]);
            free(dados);
            free(chave);
            return 1;
        }

        unsigned char assinatura[ASSINATURA_TAMANHO];
        if (assinatura_assinar(dados, tamanho, chave, assinatura) != 0) {
            fprintf(stderr, "gerar-indice: falha ao assinar o índice\n");
            free(dados);
            free(chave);
            return 1;
        }

        char caminho_assinatura[1100];
        snprintf(caminho_assinatura, sizeof caminho_assinatura,
                 "%s.assinatura", caminho_indice);

        if (texto_gravar_arquivo(caminho_assinatura, assinatura, sizeof assinatura) != 0) {
            fprintf(stderr, "gerar-indice: não foi possível gravar %s\n", caminho_assinatura);
            free(dados);
            free(chave);
            return 1;
        }

        printf("Assinatura: %s\n", caminho_assinatura);
        free(dados);
        free(chave);
    }

    return 0;
}
