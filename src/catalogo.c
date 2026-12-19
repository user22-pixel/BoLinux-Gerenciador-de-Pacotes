/* BoLinux - catálogo de repositórios. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bopac/catalogo.h"
#include "bopac/formato.h"
#include "bopac/texto.h"

int catalogo_carregar(const char *caminho, Catalogo *saida,
                      char *erro, size_t tamanho_erro)
{
    if (caminho == NULL || saida == NULL)
        return -1;

    memset(saida, 0, sizeof *saida);
    texto_copiar(saida->caminho, sizeof saida->caminho, caminho);

    Formato *formato = formato_carregar(caminho, erro, tamanho_erro);
    if (formato == NULL)
        return -1;

    int total = formato_total_secoes(formato, "repositorio");
    if (total <= 0) {
        snprintf(erro, tamanho_erro, "catálogo sem nenhum [repositorio]");
        formato_destruir(formato);
        return -1;
    }
    if (total > CATALOGO_MAXIMO_REPOSITORIOS) {
        snprintf(erro, tamanho_erro, "catálogo com mais de %d repositórios",
                 CATALOGO_MAXIMO_REPOSITORIOS);
        formato_destruir(formato);
        return -1;
    }

    saida->repositorios = calloc((size_t)total, sizeof(CatalogoRepositorio));
    if (saida->repositorios == NULL) {
        formato_destruir(formato);
        snprintf(erro, tamanho_erro, "memória insuficiente");
        return -1;
    }

    for (int i = 0; i < total; i++) {
        const FormatoSecao *secao = formato_secao(formato, "repositorio", i);
        CatalogoRepositorio *repo = &saida->repositorios[i];
        const char *valor;

        valor = formato_valor(formato, "repositorio", "nome", i);
        if (valor == NULL || *valor == '\0') {
            snprintf(erro, tamanho_erro, "repositório %d sem 'nome'", i + 1);
            goto falha;
        }
        texto_copiar(repo->nome, sizeof repo->nome, valor);

        valor = formato_valor(formato, "repositorio", "url", i);
        if (valor == NULL || *valor == '\0') {
            snprintf(erro, tamanho_erro, "repositório %s sem 'url'", repo->nome);
            goto falha;
        }
        texto_copiar(repo->url, sizeof repo->url, valor);

        valor = formato_valor(formato, "repositorio", "chave", i);
        if (valor == NULL || *valor == '\0') {
            snprintf(erro, tamanho_erro,
                     "repositório %s sem 'chave' (chave pública de assinatura)", repo->nome);
            goto falha;
        }
        texto_copiar(repo->chave, sizeof repo->chave, valor);

        /* Espelhos: percorre os campos da própria seção. */
        for (size_t c = 0; c < secao->total; c++) {
            if (strcmp(secao->campos[c].chave, "espelho") != 0)
                continue;
            if (repo->total_espelhos >= CATALOGO_MAXIMO_ESPELHOS)
                break;
            texto_copiar(repo->espelhos[repo->total_espelhos],
                         sizeof repo->espelhos[0], secao->campos[c].valor);
            repo->total_espelhos++;
        }

        valor = formato_valor(formato, "repositorio", "prioridade", i);
        repo->prioridade = valor != NULL ? atoi(valor) : 0;

        valor = formato_valor(formato, "repositorio", "usuario", i);
        if (valor != NULL)
            texto_copiar(repo->usuario, sizeof repo->usuario, valor);

        valor = formato_valor(formato, "repositorio", "senha-ambiente", i);
        if (valor != NULL)
            texto_copiar(repo->senha_ambiente, sizeof repo->senha_ambiente, valor);
    }

    saida->total = total;
    formato_destruir(formato);
    return 0;

falha:
    formato_destruir(formato);
    catalogo_liberar(saida);
    return -1;
}

void catalogo_liberar(Catalogo *catalogo)
{
    if (catalogo == NULL)
        return;
    free(catalogo->repositorios);
    catalogo->repositorios = NULL;
    catalogo->total = 0;
}

const CatalogoRepositorio *catalogo_buscar(const Catalogo *catalogo, const char *nome)
{
    for (int i = 0; catalogo != NULL && i < catalogo->total; i++) {
        if (texto_igual(catalogo->repositorios[i].nome, nome))
            return &catalogo->repositorios[i];
    }
    return NULL;
}

int catalogo_ordenar(const Catalogo *catalogo, const CatalogoRepositorio **saida,
                     int maximo)
{
    int total = 0;

    for (int i = 0; catalogo != NULL && i < catalogo->total && total < maximo; i++) {
        const CatalogoRepositorio *repo = &catalogo->repositorios[i];

        /* Inserção ordenada: prioridade maior primeiro; empate por nome. */
        int posicao = total;
        while (posicao > 0) {
            const CatalogoRepositorio *anterior = saida[posicao - 1];
            int antes = repo->prioridade > anterior->prioridade ||
                        (repo->prioridade == anterior->prioridade &&
                         strcmp(repo->nome, anterior->nome) < 0);
            if (!antes)
                break;
            saida[posicao] = saida[posicao - 1];
            posicao--;
        }

        saida[posicao] = repo;
        total++;
    }

    return total;
}
