# Arquitetura

A infraestrutura é organizada em camadas independentes. Cada camada
conhece só a de baixo, o que permite trocar hospedagem, transporte ou
formato sem mexer no resto.

```
ferramentas internas      gerar-chave, assinar, empacotar, gerar-indice
        │
repositorio               atualizar índice, buscar, baixar pacote
        │
catálogo + cache          lista de repositórios e cópia local
        │
índice + pacote           metadados dos pacotes e contêiner .bop
        │
segurança                 Ed25519 + SHA-256 + impressão digital
        │
internet                  HTTP/HTTPS, URLs, espelhos, retomada
```

## Princípios

- **Metadados independentes da hospedagem.** O índice guarda caminhos
  relativos e hashes; o catálogo guarda as URLs base. O mesmo índice
  funciona em servidor próprio, espelho ou serviço de releases.
- **O índice é assinado, não os arquivos soltos.** A assinatura cobre o
  arquivo `indice.bop` byte a byte; os pacotes são verificados pelo
  SHA-256 registrado no índice.
- **Tudo verifica antes de publicar.** Um download só aparece no
  caminho final depois de passar pelo hash; um índice só substitui o
  anterior depois de ter a assinatura validada.
- **Sem interface nesta etapa.** A base é uma biblioteca e ferramentas
  internas; o BoLinux e o usuário não são envolvidos.

## Fluxos principais

### Atualizar um índice

1. `repositorio_atualizar()` procura o repositório no catálogo.
2. Tenta a URL principal e os espelhos com `If-None-Match` /
   `If-Modified-Since` guardados no cache.
3. HTTP 304: o cache já está atualizado, fim.
4. HTTP 200: baixa `indice.bop` e `indice.bop.assinatura`.
5. Carrega a chave pública do repositório, confere a impressão digital
   fixada (a chave não pode mudar) e valida a assinatura Ed25519.
6. Só então grava `indice.bop`, a assinatura e os metadados no cache.

### Buscar e baixar um pacote

1. `repositorio_buscar()` percorre os repositórios por prioridade,
   carregando os índices em cache.
2. Para cada pacote com o nome pedido, escolhe o de maior versão que
   atenda à restrição e à arquitetura do sistema.
3. `repositorio_obter_pacote()` usa o cache pelo SHA-256; se não existir,
   baixa da URL do repositório (ou espelho) e confere o hash.

## Código

| Módulo | Arquivo | Papel |
| --- | --- | --- |
| `formato` | `src/formato.c` | seções e `chave = valor` de todos os metadados |
| `versao` | `src/versao.c` | comparação de versões e restrições |
| `arquitetura` | `src/arquitetura.c` | arquitetura do sistema e compatibilidade |
| `sha256` | `src/sha256.c` | hash de dados e arquivos |
| `assinatura` | `src/assinatura.c` | Ed25519, chaves e impressão digital |
| `url` | `src/url.c` | análise, montagem e resolução de URLs |
| `http` | `src/http.c` | cliente HTTP/1.1 e TLS |
| `catalogo` | `src/catalogo.c` | repositórios conhecidos |
| `indice` | `src/indice.c` | índice de pacotes |
| `cache` | `src/cache.c` | caminhos e diretórios locais |
| `transferencia` | `src/transferencia.c` | download com retomada e retentativa |
| `repositorio` | `src/repositorio.c` | acesso de alto nível |
| `pacote` | `src/pacote.c` | contêiner `.bop` |
