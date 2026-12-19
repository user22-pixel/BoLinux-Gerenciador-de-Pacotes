#ifndef BOPAC_CATALOGO_H
#define BOPAC_CATALOGO_H

/* BoLinux - catálogo de repositórios.
 *
 * O catálogo é a lista local de repositórios que o BoLinux conhece:
 * nome, URL base, espelhos, chave pública e prioridade. Ele é o único
 * lugar que conhece endereços de servidores - o índice de cada
 * repositório guarda apenas caminhos relativos.
 */

#include <stddef.h>

#define CATALOGO_MAXIMO_REPOSITORIOS 16
#define CATALOGO_MAXIMO_ESPELHOS 8

typedef struct {
    char nome[64];
    char url[512];
    char espelhos[CATALOGO_MAXIMO_ESPELHOS][512];
    int total_espelhos;
    char chave[512];          /* caminho local (relativo ao catálogo) ou URL */
    int prioridade;           /* maior = consultado antes */
    char usuario[64];         /* autenticação básica opcional */
    char senha_ambiente[64];   /* nome da variável de ambiente com a senha */
} CatalogoRepositorio;

typedef struct {
    char caminho[512];        /* arquivo de onde o catálogo veio */
    CatalogoRepositorio *repositorios;
    int total;
} Catalogo;

/* Carrega o catálogo (formato texto: seções [repositorio]). */
int catalogo_carregar(const char *caminho, Catalogo *saida,
                      char *erro, size_t tamanho_erro);

void catalogo_liberar(Catalogo *catalogo);

/* Procura um repositório pelo nome. */
const CatalogoRepositorio *catalogo_buscar(const Catalogo *catalogo, const char *nome);

/* Ordena por prioridade (maior primeiro) em "saida" e devolve o total. */
int catalogo_ordenar(const Catalogo *catalogo, const CatalogoRepositorio **saida,
                     int maximo);

#endif
