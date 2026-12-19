/* BoLinux - teste de integração do acesso aos repositórios.
 *
 * Uso: teste-repositorio <url-base> <diretorio-de-trabalho> <chave-publica.pem>
 *
 * Monta um catálogo de teste (repositório principal, um espelho alcançável
 * apenas pelo espelho e um repositório com assinatura adulterada), atualiza
 * os índices, procura e baixa um pacote.
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "bopac/arquitetura.h"
#include "bopac/bopac.h"
#include "bopac/repositorio.h"
#include "bopac/sha256.h"
#include "teste.h"

static void escrever_catalogo(const char *caminho, const char *base, const char *chave)
{
    FILE *arquivo = fopen(caminho, "w");
    if (arquivo == NULL) {
        perror("catalogo");
        exit(2);
    }

    fprintf(arquivo,
            "formato = 1\n"
            "\n"
            "[repositorio]\n"
            "nome = principal\n"
            "url = %s\n"
            "chave = %s\n"
            "prioridade = 10\n"
            "\n"
            "[repositorio]\n"
            "nome = espelho\n"
            "url = http://127.0.0.1:1/repositorio-inexistente\n"
            "espelho = %s\n"
            "chave = %s\n"
            "prioridade = 5\n"
            "\n"
            "[repositorio]\n"
            "nome = ruim\n"
            "url = %s/ruim/\n"
            "chave = %s\n"
            "prioridade = 1\n",
            base, chave, base, chave, base, chave);

    fclose(arquivo);
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        fprintf(stderr, "Uso: %s <url-base> <diretorio-de-trabalho> <chave-publica.pem>\n",
                argv[0]);
        return 2;
    }

    const char *base = argv[1];
    const char *trabalho = argv[2];
    const char *chave = argv[3];

    char catalogo[1024], cache[1024];
    snprintf(catalogo, sizeof catalogo, "%s/catalogo.bop", trabalho);
    snprintf(cache, sizeof cache, "%s/cache", trabalho);

    mkdir(trabalho, 0755);
    escrever_catalogo(catalogo, base, chave);

    Gerenciador gerenciador;
    char erro[512] = "";

    int iniciou = gerenciador_iniciar(&gerenciador, catalogo, cache, erro, sizeof erro);
    VERIFICAR(iniciou == BOPAC_OK, erro);
    if (iniciou != BOPAC_OK)
        RESUMO("teste-repositorio");

    int atualizado = -1;

    /* 1. Primeira atualização: baixa e valida a assinatura. */
    VERIFICAR(repositorio_atualizar(&gerenciador, "principal", &atualizado,
                                    erro, sizeof erro) == BOPAC_OK, erro);
    VERIFICAR(atualizado == 1, "primeira atualização do índice");

    /* 2. Segunda: o servidor responde 304 e o cache é mantido. */
    VERIFICAR(repositorio_atualizar(&gerenciador, "principal", &atualizado,
                                    erro, sizeof erro) == BOPAC_OK, erro);
    VERIFICAR(atualizado == 0, "segunda atualização usa o cache (HTTP 304)");

    /* 3. Espelho: a URL principal está morta, mas o espelho responde. */
    VERIFICAR(repositorio_atualizar(&gerenciador, "espelho", &atualizado,
                                    erro, sizeof erro) == BOPAC_OK, erro);
    VERIFICAR(atualizado == 1, "atualização pelo espelho");

    /* 4. Assinatura adulterada: recusada. */
    VERIFICAR(repositorio_atualizar(&gerenciador, "ruim", &atualizado,
                                    erro, sizeof erro) == BOPAC_ERRO_ASSINATURA,
              "índice com assinatura adulterada é recusado");

    /* 5. Busca por nome, restrição e arquitetura. */
    ResultadoBusca achado;
    memset(&achado, 0, sizeof achado);

    VERIFICAR(repositorio_buscar(&gerenciador, "teste", ">= 1.0",
                                 BOPAC_ARQUITETURA, &achado,
                                 erro, sizeof erro) == BOPAC_OK, erro);
    VERIFICAR_TEXTO(achado.pacote.nome, "teste", "pacote encontrado");
    VERIFICAR_TEXTO(achado.pacote.versao, "1.2.3", "versão do pacote");
    VERIFICAR_TEXTO(achado.repositorio, "principal", "prioridade do repositório");

    VERIFICAR(repositorio_buscar(&gerenciador, "teste", ">= 9.0",
                                 BOPAC_ARQUITETURA, &achado,
                                 erro, sizeof erro) == BOPAC_ERRO_NAO_ENCONTRADO,
              "restrição que nenhuma versão atende");

    VERIFICAR(repositorio_buscar(&gerenciador, "teste", NULL, "aarch64",
                                 &achado, erro, sizeof erro) == BOPAC_ERRO_NAO_ENCONTRADO,
              "arquitetura incompatível");

    VERIFICAR(repositorio_buscar(&gerenciador, "teste", NULL,
                                 BOPAC_ARQUITETURA, &achado,
                                 erro, sizeof erro) == BOPAC_OK, erro);

    /* 6. Download do pacote: a primeira resposta é truncada pelo servidor,
     *    a segunda retoma de onde parou e o hash é verificado. */
    char caminho[1024];
    VERIFICAR(repositorio_obter_pacote(&gerenciador, achado.repositorio,
                                      &achado.pacote, caminho, sizeof caminho,
                                      erro, sizeof erro) == BOPAC_OK, erro);

    char hex[SHA256_HEX];
    VERIFICAR(sha256_arquivo_hex(caminho, hex) == 0 &&
              strcmp(hex, achado.pacote.sha256) == 0, "hash do pacote baixado");

    /* 7. De novo: agora vem do cache, sem rede. */
    char caminho2[1024];
    VERIFICAR(repositorio_obter_pacote(&gerenciador, achado.repositorio,
                                       &achado.pacote, caminho2, sizeof caminho2,
                                       erro, sizeof erro) == BOPAC_OK, erro);
    VERIFICAR_TEXTO(caminho2, caminho, "segundo download vem do cache");

    gerenciador_encerrar(&gerenciador);

    RESUMO("teste-repositorio");
}
