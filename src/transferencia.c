/* BoLinux - transferência de arquivos com retomada e verificação. */
#define _GNU_SOURCE
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "bopac/bopac.h"
#include "bopac/http.h"
#include "bopac/sha256.h"
#include "bopac/texto.h"
#include "bopac/transferencia.h"

static unsigned long long tamanho_arquivo(const char *caminho)
{
    struct stat info;
    if (stat(caminho, &info) != 0 || !S_ISREG(info.st_mode))
        return 0;
    return (unsigned long long)info.st_size;
}

static void esperar(int segundos)
{
    sleep((unsigned)segundos);
}

int transferencia_baixar(const Transferencia *pedido, ResultadoTransferencia *resultado,
                         char *erro, size_t tamanho_erro)
{
    if (pedido == NULL || pedido->url == NULL || pedido->destino == NULL)
        return BOPAC_ERRO_ARGUMENTO;

    ResultadoTransferencia local = { 0, 0, 0 };
    int tentativas = pedido->tentativas > 0 ? pedido->tentativas : 3;
    int retomar = pedido->retomar != 0;

    char parcial[1024];
    int escrito = snprintf(parcial, sizeof parcial, "%s.parte", pedido->destino);
    if (escrito < 0 || (size_t)escrito >= sizeof parcial)
        return BOPAC_ERRO_ARGUMENTO;

    for (int tentativa = 1; tentativa <= tentativas; tentativa++) {
        local.tentativas_usadas = tentativa;

        unsigned long long existente = retomar ? tamanho_arquivo(parcial) : 0;
        if (existente > 0)
            local.usou_retomada = 1;

        char faixa[64] = "";
        if (existente > 0)
            snprintf(faixa, sizeof faixa, "bytes=%llu-", existente);

        FILE *arquivo = fopen(parcial, existente > 0 ? "ab" : "wb");
        if (arquivo == NULL) {
            snprintf(erro, tamanho_erro, "não foi possível abrir %s: %s",
                     parcial, strerror(errno));
            return BOPAC_ERRO_ARQUIVO;
        }

        HttpPedido http;
        memset(&http, 0, sizeof http);
        http.tempo_limite = pedido->tempo_limite;
        http.faixa = faixa[0] != '\0' ? faixa : NULL;
        http.autorizacao = pedido->autorizacao;
        http.destino = http_destino_arquivo;
        http.contexto = arquivo;

        HttpResposta resposta;
        int troca = http_obter(pedido->url, &http, &resposta);

        int sincronizou = fflush(arquivo) == 0;
        fclose(arquivo);

        if (troca != 0 || !sincronizou) {
            snprintf(erro, tamanho_erro, "falha de conexão com %s", pedido->url);
            if (tentativa < tentativas)
                esperar(1 << (tentativa - 1));
            continue;
        }

        if (resposta.status == 416 && existente > 0) {
            /* O servidor considera a faixa já completa: confere o hash. */
        } else if (resposta.status != 200 && resposta.status != 206) {
            snprintf(erro, tamanho_erro, "servidor respondeu %d para %s",
                     resposta.status, pedido->url);
            remove(parcial);
            return BOPAC_ERRO_HTTP;
        } else if (faixa[0] != '\0' && resposta.status == 200) {
            /* O servidor ignorou a faixa e mandou tudo: recomeça do zero. */
            remove(parcial);
            snprintf(erro, tamanho_erro, "servidor não aceitou a retomada; reiniciando");
            continue;
        }

        /* Confere o hash do arquivo completo antes de publicar no destino. */
        if (pedido->sha256_esperado != NULL) {
            char hex[SHA256_HEX];
            if (sha256_arquivo_hex(parcial, hex) != 0) {
                snprintf(erro, tamanho_erro, "não foi possível ler %s", parcial);
                return BOPAC_ERRO_ARQUIVO;
            }
            if (strcmp(hex, pedido->sha256_esperado) != 0) {
                snprintf(erro, tamanho_erro,
                         "hash não confere (obtido %s, esperado %s)",
                         hex, pedido->sha256_esperado);
                remove(parcial);
                if (tentativa < tentativas)
                    esperar(1 << (tentativa - 1));
                continue;
            }
        }

        if (rename(parcial, pedido->destino) != 0) {
            snprintf(erro, tamanho_erro, "não foi possível gravar %s: %s",
                     pedido->destino, strerror(errno));
            return BOPAC_ERRO_ARQUIVO;
        }

        local.baixados = tamanho_arquivo(pedido->destino);
        if (resultado != NULL)
            *resultado = local;

        return BOPAC_OK;
    }

    if (resultado != NULL)
        *resultado = local;

    return BOPAC_ERRO_CONEXAO;
}
