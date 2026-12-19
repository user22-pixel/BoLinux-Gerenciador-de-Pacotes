/* BoLinux - assinaturas digitais Ed25519 com OpenSSL. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <openssl/bio.h>
#include <openssl/err.h>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>

#include "bopac/assinatura.h"
#include "bopac/bopac.h"
#include "bopac/sha256.h"
#include "bopac/texto.h"

static EVP_PKEY *ler_chave_publica(const char *pem)
{
    if (pem == NULL)
        return NULL;

    BIO *bio = BIO_new_mem_buf(pem, -1);
    if (bio == NULL)
        return NULL;

    EVP_PKEY *chave = PEM_read_bio_PUBKEY(bio, NULL, NULL, NULL);
    BIO_free(bio);
    return chave;
}

static EVP_PKEY *ler_chave_privada(const char *pem)
{
    if (pem == NULL)
        return NULL;

    BIO *bio = BIO_new_mem_buf(pem, -1);
    if (bio == NULL)
        return NULL;

    EVP_PKEY *chave = PEM_read_bio_PrivateKey(bio, NULL, NULL, NULL);
    BIO_free(bio);
    return chave;
}

int assinatura_verificar(const void *dados, size_t tamanho,
                         const unsigned char *assinatura, size_t tamanho_assinatura,
                         const char *chave_publica_pem)
{
    if (dados == NULL || assinatura == NULL || chave_publica_pem == NULL)
        return BOPAC_ERRO_ARGUMENTO;
    if (tamanho_assinatura != ASSINATURA_TAMANHO)
        return BOPAC_ERRO_ASSINATURA;

    EVP_PKEY *chave = ler_chave_publica(chave_publica_pem);
    if (chave == NULL)
        return BOPAC_ERRO_ASSINATURA;

    EVP_MD_CTX *contexto = EVP_MD_CTX_new();
    int resultado = BOPAC_ERRO_ASSINATURA;

    if (contexto != NULL &&
        EVP_DigestVerifyInit(contexto, NULL, NULL, NULL, chave) == 1 &&
        EVP_DigestVerify(contexto, assinatura, tamanho_assinatura,
                         dados, tamanho) == 1)
        resultado = BOPAC_OK;

    EVP_MD_CTX_free(contexto);
    EVP_PKEY_free(chave);
    return resultado;
}

int assinatura_verificar_arquivos(const char *caminho_dados,
                                  const char *caminho_assinatura,
                                  const char *caminho_chave)
{
    size_t tamanho_dados = 0, tamanho_assinatura = 0, tamanho_chave = 0;
    int resultado = BOPAC_ERRO;

    char *dados = texto_ler_arquivo(caminho_dados, &tamanho_dados);
    unsigned char *assinatura = (unsigned char *)texto_ler_arquivo(caminho_assinatura,
                                                                  &tamanho_assinatura);
    char *chave = texto_ler_arquivo(caminho_chave, &tamanho_chave);

    if (dados != NULL && assinatura != NULL && chave != NULL)
        resultado = assinatura_verificar(dados, tamanho_dados, assinatura,
                                         tamanho_assinatura, chave);

    free(dados);
    free(assinatura);
    free(chave);
    return resultado;
}

int assinatura_fingerprint(const char *chave_publica_pem,
                           char *saida, size_t tamanho)
{
    if (chave_publica_pem == NULL || saida == NULL || tamanho < ASSINATURA_FINGERPRINT)
        return BOPAC_ERRO_ARGUMENTO;

    EVP_PKEY *chave = ler_chave_publica(chave_publica_pem);
    if (chave == NULL)
        return BOPAC_ERRO_ASSINATURA;

    unsigned char *der = NULL;
    int tamanho_der = i2d_PUBKEY(chave, &der);
    EVP_PKEY_free(chave);

    if (tamanho_der <= 0 || der == NULL)
        return BOPAC_ERRO_ASSINATURA;

    unsigned char hash[SHA256_TAMANHO];
    sha256(der, (size_t)tamanho_der, hash);
    OPENSSL_free(der);

    sha256_para_hex(hash, saida);
    return BOPAC_OK;
}

int assinatura_gerar_chave(char **privada_pem, char **publica_pem)
{
    if (privada_pem == NULL || publica_pem == NULL)
        return BOPAC_ERRO_ARGUMENTO;

    *privada_pem = NULL;
    *publica_pem = NULL;

    EVP_PKEY_CTX *contexto = EVP_PKEY_CTX_new_id(EVP_PKEY_ED25519, NULL);
    EVP_PKEY *chave = NULL;
    int resultado = BOPAC_ERRO;

    if (contexto == NULL || EVP_PKEY_keygen_init(contexto) != 1 ||
        EVP_PKEY_keygen(contexto, &chave) != 1)
        goto fim;

    BIO *bio_privada = BIO_new(BIO_s_mem());
    BIO *bio_publica = BIO_new(BIO_s_mem());
    if (bio_privada == NULL || bio_publica == NULL) {
        BIO_free(bio_privada);
        BIO_free(bio_publica);
        goto fim;
    }

    if (PEM_write_bio_PrivateKey(bio_privada, chave, NULL, NULL, 0, NULL, NULL) != 1 ||
        PEM_write_bio_PUBKEY(bio_publica, chave) != 1) {
        BIO_free(bio_privada);
        BIO_free(bio_publica);
        goto fim;
    }

    char *conteudo = NULL;
    long tamanho = BIO_get_mem_data(bio_privada, &conteudo);
    *privada_pem = malloc((size_t)tamanho + 1);
    if (*privada_pem != NULL)
        memcpy(*privada_pem, conteudo, (size_t)tamanho + 1);

    tamanho = BIO_get_mem_data(bio_publica, &conteudo);
    *publica_pem = malloc((size_t)tamanho + 1);
    if (*publica_pem != NULL)
        memcpy(*publica_pem, conteudo, (size_t)tamanho + 1);

    BIO_free(bio_privada);
    BIO_free(bio_publica);

    if (*privada_pem != NULL && *publica_pem != NULL)
        resultado = BOPAC_OK;
    else
        ERR_clear_error();

fim:
    if (resultado != BOPAC_OK) {
        free(*privada_pem);
        free(*publica_pem);
        *privada_pem = NULL;
        *publica_pem = NULL;
    }
    EVP_PKEY_free(chave);
    EVP_PKEY_CTX_free(contexto);
    return resultado;
}

int assinatura_assinar(const void *dados, size_t tamanho,
                       const char *chave_privada_pem,
                       unsigned char assinatura[ASSINATURA_TAMANHO])
{
    if (dados == NULL || chave_privada_pem == NULL || assinatura == NULL)
        return BOPAC_ERRO_ARGUMENTO;

    EVP_PKEY *chave = ler_chave_privada(chave_privada_pem);
    if (chave == NULL)
        return BOPAC_ERRO_ASSINATURA;

    EVP_MD_CTX *contexto = EVP_MD_CTX_new();
    size_t tamanho_saida = ASSINATURA_TAMANHO;
    int resultado = BOPAC_ERRO_ASSINATURA;

    if (contexto != NULL &&
        EVP_DigestSignInit(contexto, NULL, NULL, NULL, chave) == 1 &&
        EVP_DigestSign(contexto, assinatura, &tamanho_saida, dados, tamanho) == 1 &&
        tamanho_saida == ASSINATURA_TAMANHO)
        resultado = BOPAC_OK;

    EVP_MD_CTX_free(contexto);
    EVP_PKEY_free(chave);
    return resultado;
}
