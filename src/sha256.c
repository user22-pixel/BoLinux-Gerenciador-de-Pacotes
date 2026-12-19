/* BoLinux - SHA-256 (FIPS 180-4), implementação própria. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "bopac/sha256.h"

#define ROTR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static const uint32_t K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
    0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
    0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
};

typedef struct {
    uint32_t estado[8];
    uint64_t total;
    unsigned char bloco[64];
    size_t usado;
} Sha256;

static void processar_bloco(Sha256 *c, const unsigned char *p)
{
    uint32_t w[64];

    for (int i = 0; i < 16; i++) {
        w[i] = ((uint32_t)p[i * 4] << 24) | ((uint32_t)p[i * 4 + 1] << 16) |
               ((uint32_t)p[i * 4 + 2] << 8) | (uint32_t)p[i * 4 + 3];
    }
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROTR(w[i - 15], 7) ^ ROTR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ROTR(w[i - 2], 17) ^ ROTR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    uint32_t a = c->estado[0], b = c->estado[1], c1 = c->estado[2], d = c->estado[3];
    uint32_t e = c->estado[4], f = c->estado[5], g = c->estado[6], h = c->estado[7];

    for (int i = 0; i < 64; i++) {
        uint32_t s1 = ROTR(e, 6) ^ ROTR(e, 11) ^ ROTR(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t t1 = h + s1 + ch + K[i] + w[i];
        uint32_t s0 = ROTR(a, 2) ^ ROTR(a, 13) ^ ROTR(a, 22);
        uint32_t mj = (a & b) ^ (a & c1) ^ (b & c1);
        uint32_t t2 = s0 + mj;

        h = g; g = f; f = e; e = d + t1;
        d = c1; c1 = b; b = a; a = t1 + t2;
    }

    c->estado[0] += a; c->estado[1] += b; c->estado[2] += c1; c->estado[3] += d;
    c->estado[4] += e; c->estado[5] += f; c->estado[6] += g; c->estado[7] += h;
}

static void iniciar(Sha256 *c)
{
    static const uint32_t inicial[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19,
    };

    memcpy(c->estado, inicial, sizeof inicial);
    c->total = 0;
    c->usado = 0;
}

static void alimentar(Sha256 *c, const void *dados, size_t tamanho)
{
    const unsigned char *p = dados;
    c->total += tamanho;

    while (tamanho > 0) {
        size_t espaco = sizeof c->bloco - c->usado;
        size_t parte = tamanho < espaco ? tamanho : espaco;

        memcpy(c->bloco + c->usado, p, parte);
        c->usado += parte;
        p += parte;
        tamanho -= parte;

        if (c->usado == sizeof c->bloco) {
            processar_bloco(c, c->bloco);
            c->usado = 0;
        }
    }
}

static void finalizar(Sha256 *c, unsigned char saida[SHA256_TAMANHO])
{
    uint64_t bits = c->total * 8;

    unsigned char um = 0x80;
    alimentar(c, &um, 1);

    unsigned char zero = 0;
    while (c->usado != 56)
        alimentar(c, &zero, 1);

    unsigned char tamanho[8];
    for (int i = 0; i < 8; i++)
        tamanho[i] = (unsigned char)(bits >> (56 - 8 * i));
    alimentar(c, tamanho, sizeof tamanho);

    for (int i = 0; i < 8; i++) {
        saida[i * 4]     = (unsigned char)(c->estado[i] >> 24);
        saida[i * 4 + 1] = (unsigned char)(c->estado[i] >> 16);
        saida[i * 4 + 2] = (unsigned char)(c->estado[i] >> 8);
        saida[i * 4 + 3] = (unsigned char)c->estado[i];
    }
}

void sha256(const void *dados, size_t tamanho, unsigned char saida[SHA256_TAMANHO])
{
    Sha256 c;
    iniciar(&c);
    alimentar(&c, dados, tamanho);
    finalizar(&c, saida);
}

int sha256_arquivo(const char *caminho, unsigned char saida[SHA256_TAMANHO])
{
    FILE *arquivo = fopen(caminho, "rb");
    if (arquivo == NULL)
        return -1;

    Sha256 c;
    iniciar(&c);

    unsigned char buffer[65536];
    size_t lidos;

    while ((lidos = fread(buffer, 1, sizeof buffer, arquivo)) > 0)
        alimentar(&c, buffer, lidos);

    int erro = ferror(arquivo);
    fclose(arquivo);

    if (erro)
        return -1;

    finalizar(&c, saida);
    return 0;
}

void sha256_para_hex(const unsigned char hash[SHA256_TAMANHO], char saida[SHA256_HEX])
{
    static const char digitos[] = "0123456789abcdef";

    for (int i = 0; i < SHA256_TAMANHO; i++) {
        saida[i * 2] = digitos[hash[i] >> 4];
        saida[i * 2 + 1] = digitos[hash[i] & 0x0F];
    }
    saida[SHA256_TAMANHO * 2] = '\0';
}

int sha256_arquivo_hex(const char *caminho, char saida[SHA256_HEX])
{
    unsigned char hash[SHA256_TAMANHO];

    if (sha256_arquivo(caminho, hash) != 0)
        return -1;

    sha256_para_hex(hash, saida);
    return 0;
}
