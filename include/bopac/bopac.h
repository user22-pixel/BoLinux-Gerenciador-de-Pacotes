#ifndef BOPAC_H
#define BOPAC_H

/* BoLinux - biblioteca do gerenciador de pacotes (libbopac).
 *
 * Tipos e códigos de erro comuns a todos os módulos.
 */

#include <stddef.h>

#define BOPAC_VERSAO "0.1.0"

/* Códigos de retorno: 0 é sucesso; os negativos são erros. */
enum {
    BOPAC_OK = 0,
    BOPAC_ERRO = -1,
    BOPAC_ERRO_MEMORIA = -2,
    BOPAC_ERRO_ARGUMENTO = -3,
    BOPAC_ERRO_FORMATO = -4,
    BOPAC_ERRO_CONEXAO = -5,
    BOPAC_ERRO_HTTP = -6,
    BOPAC_ERRO_ASSINATURA = -7,
    BOPAC_ERRO_HASH = -8,
    BOPAC_ERRO_ARQUIVO = -9,
    BOPAC_ERRO_NAO_ENCONTRADO = -10,
};

/* Descrição curta de um código de erro. */
const char *bopac_descrever_erro(int codigo);

#endif
