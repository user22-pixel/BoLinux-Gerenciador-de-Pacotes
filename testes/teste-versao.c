/* BoLinux - testes da comparação de versões. */
#include <string.h>

#include "bopac/versao.h"
#include "teste.h"

int main(void)
{
    /* Igualdade */
    VERIFICAR(versao_comparar("0.1.0", "0.1.0") == 0, "versões iguais");
    VERIFICAR(versao_comparar("1", "01") == 0, "zeros à esquerda ignorados");

    /* Ordem numérica, não alfabética */
    VERIFICAR(versao_comparar("0.1.0", "0.1.1") < 0, "0.1.0 < 0.1.1");
    VERIFICAR(versao_comparar("0.2", "0.10") < 0, "0.2 < 0.10");
    VERIFICAR(versao_comparar("2.0", "0.10") > 0, "2.0 > 0.10");

    /* Partes extras */
    VERIFICAR(versao_comparar("1.0", "1.0.0") < 0, "1.0 < 1.0.0");
    VERIFICAR(versao_comparar("1.0.1", "1.0") > 0, "1.0.1 > 1.0");

    /* Letras e separadores */
    VERIFICAR(versao_comparar("1.0-rc1", "1.0-rc2") < 0, "rc1 < rc2");
    VERIFICAR(versao_comparar("1.0_a", "1.0_a") == 0, "separador '_'");
    VERIFICAR(versao_comparar("1.0+build2", "1.0+build10") < 0, "build2 < build10");

    /* Validade */
    VERIFICAR(versao_valida("0.1.0"), "0.1.0 válida");
    VERIFICAR(versao_valida("0.12.2026-r1"), "0.12.2026-r1 válida");
    VERIFICAR(!versao_valida(""), "vazia inválida");
    VERIFICAR(!versao_valida("1.0 espaço"), "espaço inválido");
    VERIFICAR(!versao_valida("1/0"), "barra inválida");

    /* Restrições */
    VERIFICAR(versao_atende("1.2.3", ">= 1.2"), ">= 1.2");
    VERIFICAR(!versao_atende("1.1", ">= 1.2"), "1.1 não é >= 1.2");
    VERIFICAR(versao_atende("1.2.3", "< 1.3"), "< 1.3");
    VERIFICAR(versao_atende("1.2.3", ">= 1.2 < 2.0"), "faixa");
    VERIFICAR(!versao_atende("2.0", ">= 1.2 < 2.0"), "fora da faixa");
    VERIFICAR(versao_atende("1.2.3", "1.2.3"), "restrição exata");
    VERIFICAR(!versao_atende("1.2.4", "1.2.3"), "restrição exata diferente");
    VERIFICAR(versao_atende("1.2.4", "!= 1.2.3"), "diferente de");
    VERIFICAR(versao_atende("1.2.3", ""), "sem restrição aceita tudo");

    RESUMO("teste-versao");
}
