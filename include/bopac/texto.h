#ifndef BOPAC_TEXTO_H
#define BOPAC_TEXTO_H

/* BoLinux - utilitários de texto (sem dependências externas). */

#include <stddef.h>

/* Remove espaços, tabulações, CR e LF do início e do fim (no lugar). */
char *texto_aparar(char *texto);

/* Duplica uma string (NULL produz NULL). */
char *texto_duplicar(const char *texto);

/* Copia com truncamento seguro; retorna o tamanho copiado. */
size_t texto_copiar(char *destino, size_t tamanho, const char *origem);

/* Comparação simples. */
int texto_igual(const char *a, const char *b);

/* Começa com o prefixo? */
int texto_comeca_com(const char *texto, const char *prefixo);

/* Divide uma lista por um separador, aparando os itens.
 * Preenche itens (até máximo) e devolve o total, ou -1 se a lista não
 * couber. A string original é modificada. */
int texto_dividir(char *texto, char separador, char **itens, int maximo);

/* Lê um arquivo inteiro para a memória (com '\0' no fim).
 * Devolve NULL em erro; em sucesso preenche tamanho (sem o '\0'). */
char *texto_ler_arquivo(const char *caminho, size_t *tamanho);

/* Grava um arquivo de forma atômica (temporário + rename). */
int texto_gravar_arquivo(const char *caminho, const void *dados, size_t tamanho);

/* Codifica em base64 (saída precisa de 4*((tamanho+2)/3)+1 bytes). */
size_t texto_base64(const void *dados, size_t tamanho, char *saida, size_t tamanho_saida);

#endif
