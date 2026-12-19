/* BoLinux - testes do SHA-256 com vetores conhecidos (FIPS 180-4). */
#include <stdlib.h>
#include <string.h>

#include "bopac/sha256.h"
#include "teste.h"

static void verificar_hash(const char *dados, const char *esperado, const char *mensagem)
{
    unsigned char hash[SHA256_TAMANHO];
    char hex[SHA256_HEX];

    sha256(dados, strlen(dados), hash);
    sha256_para_hex(hash, hex);
    VERIFICAR_TEXTO(hex, esperado, mensagem);
}

int main(void)
{
    verificar_hash("",
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
        "vazio");

    verificar_hash("abc",
        "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
        "abc");

    verificar_hash("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
        "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1",
        "bloco de 56 bytes");

    /* Um milhão de 'a' */
    {
        unsigned char *dados = malloc(1000000);
        VERIFICAR(dados != NULL, "memória para o teste longo");
        if (dados != NULL) {
            memset(dados, 'a', 1000000);
            unsigned char hash[SHA256_TAMANHO];
            char hex[SHA256_HEX];
            sha256(dados, 1000000, hash);
            sha256_para_hex(hash, hex);
            VERIFICAR_TEXTO(hex,
                "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0",
                "um milhão de 'a'");
            free(dados);
        }
    }

    RESUMO("teste-sha256");
}
