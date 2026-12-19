#ifndef BOPAC_ASSINATURA_H
#define BOPAC_ASSINATURA_H

/* BoLinux - assinaturas digitais Ed25519 (via OpenSSL).
 *
 * Todo índice de repositório é distribuído junto de uma assinatura
 * (64 bytes) e só é aceito se a chave pública do repositório validá-la.
 */

#include <stddef.h>

#define ASSINATURA_TAMANHO 64
#define ASSINATURA_FINGERPRINT 65 /* SHA-256 em hexadecimal + '\0' */

/* Verifica a assinatura de "dados" com a chave pública em PEM. */
int assinatura_verificar(const void *dados, size_t tamanho,
                         const unsigned char *assinatura, size_t tamanho_assinatura,
                         const char *chave_publica_pem);

/* Atalho com arquivos: dados, assinatura (64 bytes crus) e chave PEM. */
int assinatura_verificar_arquivos(const char *caminho_dados,
                                  const char *caminho_assinatura,
                                  const char *caminho_chave);

/* Impressão digital da chave pública (SHA-256 do DER em hexadecimal). */
int assinatura_fingerprint(const char *chave_publica_pem,
                           char *saida, size_t tamanho);

/* Ferramentas (lado do repositório): geram a chave e assinam.
 * As strings PEM devolvidas devem ser liberadas com free(). */
int assinatura_gerar_chave(char **privada_pem, char **publica_pem);
int assinatura_assinar(const void *dados, size_t tamanho,
                       const char *chave_privada_pem,
                       unsigned char assinatura[ASSINATURA_TAMANHO]);

#endif
