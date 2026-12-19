# BoLinux - Gerenciador de Pacotes

Infraestrutura de distribuição e gerenciamento de pacotes do
[BoLinux](https://github.com/user22-pixel/BoLinux): repositórios online,
catálogo, índices assinados, comunicação HTTP/HTTPS, cache local e
transferência de pacotes com retomada.

Este repositório é independente do repositório principal do BoLinux. Ele
cuida da infraestrutura de pacotes e publica os pacotes finais em
`releases/`.

## Estado atual (v0.1.0)

A base técnica está implementada em C (biblioteca `libbopac`) e testada
com servidores HTTP/HTTPS locais:

| Área | O que existe |
| --- | --- |
| Formato de metadados | arquivos de texto com seções e `chave = valor` (`src/formato.c`) |
| Versões | comparação e restrições (`>= 1.2 < 2.0`) em `src/versao.c` |
| Arquiteturas | identificação e compatibilidade (`x86_64`, `qualquer`) |
| Integridade | SHA-256 próprio (`src/sha256.c`) |
| Assinaturas | Ed25519 com OpenSSL + impressão digital das chaves |
| Endereçamento | URLs, resolução de bases e espelhos (`src/url.c`) |
| Internet | cliente HTTP/1.1 com HTTPS, redirecionamentos, ETag, Range |
| Catálogo | lista de repositórios, espelhos, prioridade e autenticação |
| Índices | catálogo de pacotes publicado e assinado por repositório |
| Cache | índices, chaves e pacotes em disco, gravação atômica |
| Transferência | retomada, retentativas, espelhos e verificação de hash |
| Pacotes | contêiner `.bop` com manifesto e conteúdo verificado |
| Ferramentas | `gerar-chave`, `assinar`, `empacotar`, `gerar-indice` |

Ainda **não** há interface com o usuário, comandos de shell, terminal
interativo nem integração com o sistema BoLinux - esta etapa é só a base
técnica.

## Estrutura

```
BoLinux-Gerenciador-de-Pacotes/
├── include/bopac/          cabeçalhos da biblioteca
├── src/                    biblioteca libbopac
├── ferramentas/            ferramentas internas do repositório
├── testes/                 testes unitários e de integração
├── docs/                   especificação da infraestrutura
├── exemplos/               catálogo e manifesto de exemplo
├── releases/               pacotes finais publicados
├── Makefile
└── VERSION
```

## Compilar e testar

```bash
make            # biblioteca + ferramentas internas
make testes     # testes unitários + integração HTTP/HTTPS
```

Requer `gcc`, `make`, `openssl` (libssl-dev), `python3` (servidor de
teste) e `bash`.

## Documentação

| Documento | Assunto |
| --- | --- |
| [docs/arquitetura.md](docs/arquitetura.md) | camadas da infraestrutura e fluxos |
| [docs/repositorios.md](docs/repositorios.md) | estrutura de um repositório online e catálogo |
| [docs/enderecamento.md](docs/enderecamento.md) | identidade, caminhos relativos e espelhos |
| [docs/formato-indice.md](docs/formato-indice.md) | formato do índice de pacotes |
| [docs/formato-pacote.md](docs/formato-pacote.md) | formato do pacote `.bop` |
| [docs/seguranca.md](docs/seguranca.md) | hashes, assinaturas e confiança |
| [docs/cache.md](docs/cache.md) | cache local e atualização condicional |
| [docs/transferencia.md](docs/transferencia.md) | download, retomada e falhas |
| [docs/publicacao.md](docs/publicacao.md) | releases e hospedagem |
