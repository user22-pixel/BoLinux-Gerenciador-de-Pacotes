#ifndef BOPAC_VERSAO_H
#define BOPAC_VERSAO_H

/* BoLinux - controle de versões.
 *
 * Versões são comparadas por partes: "0.1.0" < "0.1.1" < "0.2" < "1.0".
 * Cada parte é um trecho numérico ou alfabético; números são comparados
 * pelo valor e letras em ordem alfabética (sem diferenciar maiúsculas).
 * Uma versão com partes extras é maior ("1.0" < "1.0.1").
 */

/* Compara duas versões: <0, 0 ou >0 (como strcmp). */
int versao_comparar(const char *a, const char *b);

/* Verifica se a versão é válida (só letras, números, '.', '-', '_', '+'). */
int versao_valida(const char *versao);

/* A versão atende à restrição? Restrições aceitas:
 *   "1.2.3"          exatamente essa versão
 *   ">= 1.2", "> 1.2", "<= 1.2", "< 1.2", "= 1.2", "!= 1.2"
 *   ">= 1.2 < 2.0"    várias restrições separadas por espaço */
int versao_atende(const char *versao, const char *restricao);

#endif
