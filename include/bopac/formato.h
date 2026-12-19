#ifndef BOPAC_FORMATO_H
#define BOPAC_FORMATO_H

/* BoLinux - formato textual de metadados.
 *
 * Arquivos de texto organizados em seções:
 *
 *   # comentário
 *   chave = valor
 *
 *   [pacote]
 *   nome = bolsh
 *   versao = 0.1.0
 *
 * É o formato dos índices, do catálogo, do manifesto dos pacotes e dos
 * arquivos de controle do cache. Chaves repetidas são permitidas
 * (ex.: vários "espelho" no catálogo).
 */

#include <stddef.h>

typedef struct {
    char *chave;
    char *valor;
} FormatoCampo;

typedef struct {
    char *nome; /* "" é a seção raiz */
    FormatoCampo *campos;
    size_t total;
    size_t capacidade;
} FormatoSecao;

typedef struct {
    FormatoSecao *secoes;
    size_t total;
    size_t capacidade;
} Formato;

/* Cria um formato vazio (com a seção raiz). */
Formato *formato_criar(void);

/* Analisa/carrega um arquivo. Em erro de formato devolve NULL e
 * preenche "erro" com a linha e o motivo. */
Formato *formato_analisar(const char *texto, size_t tamanho,
                          char *erro, size_t tamanho_erro);
Formato *formato_carregar(const char *caminho, char *erro, size_t tamanho_erro);

/* Serializa/salva (salva de forma atômica: arquivo temporário + rename). */
char *formato_serializar(const Formato *formato, size_t *tamanho);
int formato_salvar(const Formato *formato, const char *caminho);

/* Consulta: devolve o valor da ocorrência indicada ou NULL. */
const char *formato_valor(const Formato *formato, const char *secao,
                          const char *chave, int ocorrencia);

/* Total de seções com esse nome e acesso por índice. */
int formato_total_secoes(const Formato *formato, const char *secao);
const FormatoSecao *formato_secao(const Formato *formato, const char *secao,
                                  int indice);

/* Construção: adiciona seção (a mesma seção pode se repetir) e campos. */
FormatoSecao *formato_adicionar_secao(Formato *formato, const char *nome);
int formato_definir(FormatoSecao *secao, const char *chave, const char *valor);
int formato_adicionar(FormatoSecao *secao, const char *chave, const char *valor);

void formato_destruir(Formato *formato);

#endif
