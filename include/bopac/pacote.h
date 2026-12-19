#ifndef BOPAC_PACOTE_H
#define BOPAC_PACOTE_H

/* BoLinux - formato do pacote binário (.bop).
 *
 * Um pacote é um contêiner próprio:
 *
 *   "BOPAC1\n"                       identificação
 *   4 bytes                          tamanho do manifesto (big-endian)
 *   manifesto                        texto (formato de seções)
 *   corpo                            conteúdo dos arquivos, na ordem
 *
 * O manifesto tem a seção [pacote] (nome, versão, arquitetura,
 * dependências...) e uma seção [arquivo] por arquivo (caminho, modo,
 * tamanho e sha256). O corpo traz os bytes de cada [arquivo], na ordem.
 */

#include <stddef.h>

#define PACOTE_MAGIA "BOPAC1\n"
#define PACOTE_MAGIA_TAMANHO 7

/* Cria o pacote a partir de um manifesto em texto e de uma árvore de
 * arquivos. As seções [arquivo] são atualizadas (tamanho e sha256). */
int pacote_criar(const char *saida, const char *manifesto_texto,
                 const char *raiz_arquivos, char *erro, size_t tamanho_erro);

/* Lê só o manifesto (texto alocado, o chamador libera). */
int pacote_ler_manifesto(const char *caminho, char **manifesto, size_t *tamanho,
                         char *erro, size_t tamanho_erro);

/* Extrai o conteúdo sob "destino", conferindo tamanho e sha256. */
int pacote_extrair(const char *caminho, const char *destino,
                   char *erro, size_t tamanho_erro);

#endif
