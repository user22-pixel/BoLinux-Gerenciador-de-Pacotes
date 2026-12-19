/* BoLinux - testes da análise e junção de URLs. */
#include <string.h>

#include "bopac/url.h"
#include "teste.h"

static void verificar_analise(const char *texto, const char *esquema,
                              const char *host, const char *porta,
                              const char *caminho)
{
    Url url;
    VERIFICAR(url_analisar(texto, &url) == 0, texto);
    VERIFICAR_TEXTO(url.esquema, esquema, "esquema");
    VERIFICAR_TEXTO(url.host, host, "host");
    VERIFICAR_TEXTO(url.porta, porta, "porta");
    VERIFICAR_TEXTO(url.caminho, caminho, "caminho");
}

static void verificar_resolucao(const char *base, const char *relativo,
                                const char *esperado)
{
    char saida[1024];
    VERIFICAR(url_resolver(base, relativo, saida, sizeof saida) == 0, base);
    VERIFICAR_TEXTO(saida, esperado, "URL resolvida");
}

int main(void)
{
    verificar_analise("https://exemplo.bolinux.org/repo/indice.bop",
                      "https", "exemplo.bolinux.org", "", "/repo/indice.bop");
    verificar_analise("http://127.0.0.1:8080/a/b.bop",
                      "http", "127.0.0.1", "8080", "/a/b.bop");
    verificar_analise("https://host", "https", "host", "", "/");
    verificar_analise("HTTPS://Host/Caminho", "https", "Host", "", "/Caminho");

    verificar_resolucao("https://host/repo/indice.bop", "pacotes/a.bop",
                        "https://host/repo/pacotes/a.bop");
    verificar_resolucao("https://host/repo/", "pacotes/a.bop",
                        "https://host/repo/pacotes/a.bop");
    verificar_resolucao("https://host/repo/indice.bop", "/outro/x.bop",
                        "https://host/outro/x.bop");
    verificar_resolucao("https://host/repo/indice.bop", "http://outro/x",
                        "http://outro/x");
    verificar_resolucao("https://host:8443/repo/indice.bop", "a.bop",
                        "https://host:8443/repo/a.bop");

    /* Ida e volta */
    Url url;
    char montada[1024];
    VERIFICAR(url_analisar("https://host:1234/algum/caminho", &url) == 0, "analisa");
    VERIFICAR(url_montar(&url, montada, sizeof montada) == 0, "monta");
    VERIFICAR_TEXTO(montada, "https://host:1234/algum/caminho", "ida e volta");

    /* Endereços inválidos */
    Url invalida;
    VERIFICAR(url_analisar("sem-esquema/caminho", &invalida) != 0, "sem esquema");
    VERIFICAR(url_analisar("https://", &invalida) != 0, "sem host");

    RESUMO("teste-url");
}
