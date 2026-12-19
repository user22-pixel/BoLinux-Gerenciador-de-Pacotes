/* BoLinux - testes do formato de pacote .bop. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#include "bopac/bopac.h"
#include "bopac/pacote.h"
#include "bopac/texto.h"
#include "teste.h"

static const char *MANIFESTO =
    "formato = 1\n"
    "\n"
    "[pacote]\n"
    "nome = teste\n"
    "versao = 0.1.0\n"
    "arquitetura = qualquer\n"
    "\n"
    "[arquivo]\n"
    "caminho = programas/ola.txt\n"
    "modo = 0755\n"
    "\n"
    "[arquivo]\n"
    "caminho = configuracoes/usuarios\n"
    "modo = 0644\n";

int main(void)
{
    char modelo[] = "/tmp/bopac-pacote-XXXXXX";
    char *base = mkdtemp(modelo);
    VERIFICAR(base != NULL, "diretório temporário");
    if (base == NULL)
        RESUMO("teste-pacote");

    char comando[512];
    mkdir(base, 0755);
    snprintf(comando, sizeof comando, "%s/fonte", base);
    mkdir(comando, 0755);
    snprintf(comando, sizeof comando, "%s/fonte/arquivos", base);
    mkdir(comando, 0755);
    snprintf(comando, sizeof comando, "%s/fonte/arquivos/programas", base);
    mkdir(comando, 0755);
    snprintf(comando, sizeof comando, "%s/fonte/arquivos/configuracoes", base);
    mkdir(comando, 0755);

    char caminho[1024];
    snprintf(caminho, sizeof caminho, "%s/fonte/arquivos/programas/ola.txt", base);
    texto_gravar_arquivo(caminho, "olá, mundo\n", 11);

    snprintf(caminho, sizeof caminho, "%s/fonte/arquivos/configuracoes/usuarios", base);
    texto_gravar_arquivo(caminho, "super:0:0:Administrador\n", 23);

    char pacote[512];
    snprintf(pacote, sizeof pacote, "%s/teste.bop", base);

    char raiz[512];
    snprintf(raiz, sizeof raiz, "%s/fonte/arquivos", base);

    char erro[512] = "";
    VERIFICAR(pacote_criar(pacote, MANIFESTO, raiz, erro, sizeof erro) == 0, erro);

    /* Manifesto gerado: campos calculados presentes. */
    char *manifesto = NULL;
    size_t tamanho = 0;
    VERIFICAR(pacote_ler_manifesto(pacote, &manifesto, &tamanho,
                                   erro, sizeof erro) == 0, erro);
    VERIFICAR(manifesto != NULL && strstr(manifesto, "sha256 = ") != NULL,
              "manifesto com sha256");
    VERIFICAR(manifesto != NULL && strstr(manifesto, "tamanho = 11") != NULL,
              "manifesto com tamanho");
    free(manifesto);

    /* Extração: conteúdo e modo preservados. */
    char destino[512];
    snprintf(destino, sizeof destino, "%s/extraido", base);
    VERIFICAR(pacote_extrair(pacote, destino, erro, sizeof erro) == 0, erro);

    size_t tamanho_lido = 0;
    snprintf(caminho, sizeof caminho, "%s/programas/ola.txt", destino);
    char *lido = texto_ler_arquivo(caminho, &tamanho_lido);
    VERIFICAR(lido != NULL && tamanho_lido == 11 &&
              memcmp(lido, "olá, mundo\n", 11) == 0, "conteúdo extraído");
    free(lido);

    struct stat info;
    VERIFICAR(stat(caminho, &info) == 0 && (info.st_mode & 0777) == 0755,
              "modo do arquivo preservado");

    /* Pacote corrompido: hash do conteúdo não confere. */
    size_t tamanho_pacote = 0;
    char *bytes = texto_ler_arquivo(pacote, &tamanho_pacote);
    VERIFICAR(bytes != NULL && tamanho_pacote > 0, "leitura do pacote");
    if (bytes != NULL && tamanho_pacote > 0) {
        bytes[tamanho_pacote - 1] ^= 0xFF;
        texto_gravar_arquivo(pacote, bytes, tamanho_pacote);
        free(bytes);

        char destino_ruim[512];
        snprintf(destino_ruim, sizeof destino_ruim, "%s/extraido-ruim", base);
        VERIFICAR(pacote_extrair(pacote, destino_ruim, erro, sizeof erro) == BOPAC_ERRO_HASH,
                  "pacote corrompido é recusado");
    }

    snprintf(comando, sizeof comando, "rm -rf '%s'", base);
    if (system(comando) != 0)
        printf("  aviso: não foi possível limpar %s\n", base);

    RESUMO("teste-pacote");
}
