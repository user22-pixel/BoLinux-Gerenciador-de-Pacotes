# Repositórios online

Um repositório é uma pasta publicada em qualquer servidor HTTP/HTTPS (ou
espelhada em vários). Nada no formato depende do servidor: os arquivos
são comuns e endereçados por caminho relativo.

## Estrutura de um repositório

```
<base do repositório>/
├── indice.bop                 catálogo de pacotes (texto)
├── indice.bop.assinatura      assinatura Ed25519 (64 bytes)
├── chaves/
│   └── principal.publica.pem  chave pública do repositório
└── pacotes/
    └── <nome>/
        └── <nome>-<versao>-<arquitetura>.bop
```

Hospedagens que não aceitam subpastas (GitHub Releases, por exemplo)
podem usar nomes planos: o caminho de cada pacote vem do próprio índice
(`caminho = ...`), então qualquer organização serve.

## Catálogo local

O catálogo é o arquivo que diz ao BoLinux quais repositórios existem.
Exemplo em [../exemplos/catalogo.bop](../exemplos/catalogo.bop):

```
formato = 1

[repositorio]
nome = principal
url = https://github.com/user22-pixel/BoLinux-Gerenciador-de-Pacotes/releases/download/BoLinux
espelho = https://exemplo.bolinux.org/repositorio/principal
chave = chaves/principal.publica.pem
prioridade = 10
```

| Campo | Significado |
| --- | --- |
| `nome` | identificação do repositório |
| `url` | URL base (sempre tratada como diretório) |
| `espelho` | URL alternativa (pode repetir) |
| `chave` | chave pública: caminho local (relativo ao catálogo), absoluto ou URL |
| `prioridade` | maior é consultado primeiro na busca |
| `usuario` / `senha-ambiente` | autenticação HTTP básica opcional (a senha vem da variável de ambiente indicada) |

## Distribuição e espelhos

- A primeira URL tentada é a `url`; em falha de conexão, 404 ou erro 5xx,
  o próximo `espelho` é tentado.
- Pacotes são baixados preferindo a `url` do repositório onde o índice foi
  encontrado, com os mesmos espelhos como alternativa.
- O índice assinado é idêntico em todos os espelhos; o conteúdo baixado é
  sempre verificado antes de ser aceito.

## Servidores compatíveis

Qualquer servidor HTTP/1.1 que:
- entregue arquivos estáticos;
- suporte `Range` (para retomada) - opcional: sem isso o download
  recomeça do zero;
- aceite `If-None-Match` / `If-Modified-Since` - opcional: sem isso o
  índice é baixado de novo a cada consulta.

HTTPS é recomendado em produção; HTTP simples funciona, mas a integridade
continua garantida pelas assinaturas e hashes.
