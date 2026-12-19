# Transferência

`transferencia_baixar()` baixa um arquivo por HTTP/HTTPS com garantias
de integridade e tolerância a falhas.

## Retomada

1. O download em andamento fica em `<destino>.parte`.
2. Ao retomar, o tamanho já baixado vira `Range: bytes=<n>-`.
3. Resposta 206: o restante é anexado ao arquivo.
4. Resposta 200 (servidor ignorou a faixa): o `.parte` é descartado e o
   download recomeça do zero.
5. Resposta 416 (faixa já completa): o arquivo é conferido e finalizado.

## Retentativas

- Padrão: 3 tentativas com espera crescente (1 s, 2 s, 4 s).
- Falhas de conexão, quedas no meio do corpo e hash errado são tentados
  de novo; erro HTTP definitivo (404 etc.) para na hora.
- O hash errado descarta o `.parte` antes da nova tentativa.

## Verificação

- Se `sha256_esperado` foi informado, o arquivo só é publicado no destino
  final quando o hash confere.
- O destino final nunca aparece pela metade: a promoção é um `rename`.

## Espelhos

A camada de repositório tenta a URL principal e depois cada espelho. Um
download pode continuar de outro espelho: o `.parte` é reaproveitado,
desde que o conteúdo do arquivo seja o mesmo (garantido pelo hash).

## Limites de tempo

- Conexão TCP: limite configurável (padrão 30 s).
- Leitura/escrita: `SO_RCVTIMEO`/`SO_SNDTIMEO` com o mesmo limite.
- TLS: verificação de certificado e de nome do servidor.
