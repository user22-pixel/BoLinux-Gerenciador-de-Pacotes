#ifndef BOPAC_INDICE_H
#define BOPAC_INDICE_H

/* BoLinux - índice de pacotes de um repositório.
 *
 * O índice é o catálogo publicado por cada repositório: lista os pacotes
 * disponíveis com versão, arquitetura, dependências, tamanho, hash e o
 * caminho relativo do arquivo do pacote. O caminho é relativo para que o
 * mesmo índice funcione em qualquer servidor ou espelho.
 */

#include <stddef.h>

typedef struct {
    char nome[64];
    char versao[64];
    char build[64];
    char arquitetura[32];
    char descricao[256];
    char data[40];          /* data de publicação (ISO 8601, UTC) */
    char dependencias[512]; /* "nome >= 1.0, outro" */
    char conflitos[512];
    char fornece[512];
    unsigned long long tamanho;
    char sha256[65];
    char caminho[512];      /* ex.: pacotes/bolsh/bolsh-0.1.0-x86_64.bop */
} PacoteIndice;

typedef struct {
    char repositorio[64];
    char gerado[40];
    PacoteIndice *pacotes;
    int total;
} Indice;

Indice *indice_criar(const char *repositorio);
void indice_liberar(Indice *indice);

/* Analisa o texto do índice (o arquivo é assinado como está, byte a byte). */
Indice *indice_analisar(const char *texto, size_t tamanho,
                        char *erro, size_t tamanho_erro);
Indice *indice_carregar(const char *caminho, char *erro, size_t tamanho_erro);

int indice_salvar(const Indice *indice, const char *caminho);

int indice_adicionar(Indice *indice, const PacoteIndice *pacote);

/* Ordena os pacotes (nome; versão mais nova primeiro). */
void indice_ordenar(Indice *indice);

/* Melhor pacote com esse nome que atende à restrição e à arquitetura. */
const PacoteIndice *indice_encontrar(const Indice *indice, const char *nome,
                                    const char *restricao, const char *arquitetura);

/* Valida os campos obrigatórios de um pacote; retorna 0 em sucesso. */
int indice_validar_pacote(const PacoteIndice *pacote, char *erro, size_t tamanho_erro);

#endif
