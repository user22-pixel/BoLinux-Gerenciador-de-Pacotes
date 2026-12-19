#ifndef BOPAC_TRANSFERENCIA_H
#define BOPAC_TRANSFERENCIA_H

/* BoLinux - transferência de arquivos pela internet.
 *
 * Baixa um arquivo por HTTP/HTTPS com:
 *   - retomada (Range) de onde parou, a partir do arquivo .parte;
 *   - retentativas com espera crescente em falhas de conexão;
 *   - reinício automático quando o servidor ignora a faixa;
 *   - verificação do SHA-256 antes de considerar o download concluído;
 *   - gravação atômica (só aparece no destino final quando está íntegro).
 */

#include <stddef.h>

typedef struct {
    const char *url;
    const char *destino;         /* caminho final do arquivo */
    const char *sha256_esperado; /* NULL = não verifica */
    const char *autorizacao;     /* cabeçalho Authorization (opcional) */
    int tentativas;              /* padrão 3 */
    int tempo_limite;            /* segundos por tentativa (padrão 30) */
    int retomar;                /* padrão 1 */
} Transferencia;

typedef struct {
    unsigned long long baixados;
    int usou_retomada;
    int tentativas_usadas;
} ResultadoTransferencia;

int transferencia_baixar(const Transferencia *pedido, ResultadoTransferencia *resultado,
                         char *erro, size_t tamanho_erro);

#endif
