# Segurança

## Integridade por hash

- SHA-256 é usado para pacotes (campo `sha256` do índice), para os
  arquivos dentro do `.bop` e para a impressão digital das chaves.
- O hash de um pacote é conferido **antes** de ele aparecer no cache
  final: o download fica em `.parte` e só é renomeado após a conferência.
- O índice é assinado byte a byte; qualquer alteração (inclusive espaços)
  invalida a assinatura.

## Assinaturas digitais

- Algoritmo: **Ed25519** (chaves de 32 bytes, assinatura de 64 bytes).
- Cada repositório tem um par de chaves. A privada nunca vai para o
  catálogo nem para o servidor; a pública é distribuída com o catálogo.
- Fluxo de validação:
  1. baixar `indice.bop` e `indice.bop.assinatura`;
  2. carregar a chave pública do catálogo;
  3. conferir a impressão digital fixada (abaixo);
  4. `assinatura_verificar()` sobre os bytes exatos do índice;
  5. só então usar/gravar o índice.

## Autenticação de repositórios

- **Fixação da chave (confiança na primeira chave válida):** a impressão
  digital (SHA-256 do DER da chave pública) fica registrada no
  `meta.bop` do cache. Se a chave mudar depois, a atualização é recusada
  até alguém remover a fixação conscientemente.
- **Prioridade e espelhos:** espelhos são idênticos em conteúdo assinado;
  ser servido por outro espelho não muda a chave.
- **HTTP básico (opcional):** para repositórios privados, o catálogo pode
  indicar `usuario` e o nome de uma variável de ambiente com a senha
  (`senha-ambiente`). A senha nunca é gravada no catálogo.
- **HTTPS:** verifica certificado e nome do servidor (OpenSSL,
  autoridades do sistema; `SSL_CERT_FILE`/`SSL_CERT_DIR` são
  respeitados).

## Chaves

```
gerar-chave <diretorio> <nome>
```

Cria `<nome>.privada.pem` (0600) e `<nome>.publica.pem`. A privada deve
ficar fora do repositório publicado (em um segredo do CI, por exemplo).

## Limites desta versão

- A confiança inicial vem do catálogo (chave recebida junto): o
  usuário/instalador deve obter o catálogo por um canal confiável.
- Sem revogação de chaves: trocar a chave exige remover a fixação do cache.
