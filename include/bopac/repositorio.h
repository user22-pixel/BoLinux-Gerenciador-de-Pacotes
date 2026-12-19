#ifndef BOPAC_REPOSITORIO_H
#define BOPAC_REPOSITORIO_H

/* BoLinux - acesso aos repositórios.
 *
 * Reúne catálogo + cache e oferece as operações de alto nível:
 * atualizar índices pela internet (com validação de assinatura),
 * procurar pacotes e baixá-los.
 */

#include <stddef.h>

#include "bopac/cache.h"
#include "bopac/catalogo.h"
#include "bopac/indice.h"

typedef struct {
    Catalogo catalogo;
    Cache cache;
} Gerenciador;

typedef struct {
    char repositorio[64];
    PacoteIndice pacote;
} ResultadoBusca;

int gerenciador_iniciar(Gerenciador *gerenciador, const char *caminho_catalogo,
                        const char *base_cache, char *erro, size_t tamanho_erro);
void gerenciador_encerrar(Gerenciador *gerenciador);

/* Baixa e valida o índice do repositório.
 * "atualizado" recebe 1 se o índice mudou e 0 se o cache já estava em dia
 * (resposta HTTP 304). */
int repositorio_atualizar(Gerenciador *gerenciador, const char *nome,
                          int *atualizado, char *erro, size_t tamanho_erro);

/* Carrega o índice do cache local (sem acessar a rede; o chamador libera). */
Indice *repositorio_indice(Gerenciador *gerenciador, const char *nome,
                           char *erro, size_t tamanho_erro);

/* Procura o melhor pacote em todos os repositórios do catálogo. */
int repositorio_buscar(Gerenciador *gerenciador, const char *nome,
                       const char *restricao, const char *arquitetura,
                       ResultadoBusca *saida, char *erro, size_t tamanho_erro);

/* Garante o pacote no cache local (baixa se preciso, com hash verificado)
 * e devolve o caminho em "saida". */
int repositorio_obter_pacote(Gerenciador *gerenciador, const char *nome_repositorio,
                             const PacoteIndice *pacote,
                             char *saida, size_t tamanho_saida,
                             char *erro, size_t tamanho_erro);

#endif
