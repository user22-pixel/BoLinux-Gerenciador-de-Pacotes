/* BoLinux - análise e junção de URLs. */
#include <stdio.h>
#include <string.h>

#include "bopac/texto.h"
#include "bopac/url.h"

int url_analisar(const char *texto, Url *saida)
{
    if (texto == NULL || saida == NULL)
        return -1;

    memset(saida, 0, sizeof *saida);

    const char *separador = strstr(texto, "://");
    if (separador == NULL)
        return -1;

    size_t tamanho_esquema = (size_t)(separador - texto);
    if (tamanho_esquema == 0 || tamanho_esquema >= sizeof saida->esquema)
        return -1;
    memcpy(saida->esquema, texto, tamanho_esquema);
    saida->esquema[tamanho_esquema] = '\0';

    for (char *p = saida->esquema; *p != '\0'; p++)
        *p = (char)((*p >= 'A' && *p <= 'Z') ? *p - 'A' + 'a' : *p);

    const char *inicio = separador + 3;
    const char *barra = strchr(inicio, '/');
    const char *fim_host = barra != NULL ? barra : inicio + strlen(inicio);

    const char *dois_pontos = NULL;
    for (const char *p = inicio; p < fim_host; p++) {
        if (*p == ':') {
            dois_pontos = p;
            break;
        }
    }

    size_t tamanho_host = (size_t)((dois_pontos != NULL ? dois_pontos : fim_host) - inicio);
    if (tamanho_host == 0 || tamanho_host >= sizeof saida->host)
        return -1;
    memcpy(saida->host, inicio, tamanho_host);
    saida->host[tamanho_host] = '\0';

    if (dois_pontos != NULL) {
        size_t tamanho_porta = (size_t)(fim_host - dois_pontos - 1);
        if (tamanho_porta == 0 || tamanho_porta >= sizeof saida->porta)
            return -1;
        memcpy(saida->porta, dois_pontos + 1, tamanho_porta);
        saida->porta[tamanho_porta] = '\0';
    }

    if (barra != NULL) {
        texto_copiar(saida->caminho, sizeof saida->caminho, barra);
    } else {
        texto_copiar(saida->caminho, sizeof saida->caminho, "/");
    }

    return 0;
}

const char *url_porta(const Url *url)
{
    if (url->porta[0] != '\0')
        return url->porta;
    return strcmp(url->esquema, "https") == 0 ? "443" : "80";
}

int url_montar(const Url *url, char *saida, size_t tamanho)
{
    if (url == NULL || saida == NULL)
        return -1;

    int escrito;
    if (url->porta[0] != '\0')
        escrito = snprintf(saida, tamanho, "%s://%s:%s%s",
                           url->esquema, url->host, url->porta, url->caminho);
    else
        escrito = snprintf(saida, tamanho, "%s://%s%s",
                           url->esquema, url->host, url->caminho);

    return (escrito > 0 && (size_t)escrito < tamanho) ? 0 : -1;
}

int url_resolver(const char *base, const char *relativo, char *saida, size_t tamanho)
{
    if (base == NULL || relativo == NULL || saida == NULL)
        return -1;

    /* URL completa: usa como está. */
    if (strstr(relativo, "://") != NULL)
        return texto_copiar(saida, tamanho, relativo) > 0 ? 0 : -1;

    Url url;
    if (url_analisar(base, &url) != 0)
        return -1;

    if (relativo[0] == '/') {
        texto_copiar(url.caminho, sizeof url.caminho, relativo);
    } else {
        /* Remove o último componente do caminho da base. */
        char *ultima = strrchr(url.caminho, '/');
        if (ultima != NULL)
            *(ultima + 1) = '\0';
        else
            texto_copiar(url.caminho, sizeof url.caminho, "/");

        size_t atual = strlen(url.caminho);
        if (atual + strlen(relativo) + 1 >= sizeof url.caminho)
            return -1;
        strcat(url.caminho, relativo);
    }

    return url_montar(&url, saida, tamanho);
}
