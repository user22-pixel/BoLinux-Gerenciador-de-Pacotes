/* BoLinux - descrição dos códigos de erro da libbopac. */
#include "bopac/bopac.h"

const char *bopac_descrever_erro(int codigo)
{
    switch (codigo) {
    case BOPAC_OK:                  return "sucesso";
    case BOPAC_ERRO:                return "erro genérico";
    case BOPAC_ERRO_MEMORIA:        return "memória insuficiente";
    case BOPAC_ERRO_ARGUMENTO:      return "argumento inválido";
    case BOPAC_ERRO_FORMATO:        return "formato inválido";
    case BOPAC_ERRO_CONEXAO:        return "falha de conexão";
    case BOPAC_ERRO_HTTP:           return "erro na resposta HTTP";
    case BOPAC_ERRO_ASSINATURA:     return "assinatura inválida";
    case BOPAC_ERRO_HASH:           return "hash não confere";
    case BOPAC_ERRO_ARQUIVO:        return "erro de arquivo";
    case BOPAC_ERRO_NAO_ENCONTRADO: return "recurso não encontrado";
    default:                       return "código desconhecido";
    }
}
