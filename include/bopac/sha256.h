#ifndef BOPAC_SHA256_H
#define BOPAC_SHA256_H

/* BoLinux - SHA-256 (verificação de integridade). */

#include <stddef.h>

#define SHA256_TAMANHO 32
#define SHA256_HEX    65

/* Hash dos dados em memória. */
void sha256(const void *dados, size_t tamanho, unsigned char saida[SHA256_TAMANHO]);

/* Hash de um arquivo (lido em blocos). Retorna 0 em sucesso. */
int sha256_arquivo(const char *caminho, unsigned char saida[SHA256_TAMANHO]);

/* Converte para hexadecimal (saída com 64 caracteres + '\0'). */
void sha256_para_hex(const unsigned char hash[SHA256_TAMANHO], char saida[SHA256_HEX]);

/* Atalho: hash de arquivo já em hexadecimal. */
int sha256_arquivo_hex(const char *caminho, char saida[SHA256_HEX]);

#endif
