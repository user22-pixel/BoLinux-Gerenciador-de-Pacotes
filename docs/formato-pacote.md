# Formato do pacote (.bop)

O pacote é um contêiner próprio do BoLinux, sem dependências de tar ou
compressão nesta versão:

```
"BOPAC1\n"                       7 bytes de identificação
4 bytes                          tamanho do manifesto (big-endian)
manifesto                        texto com seções (formato BoLinux)
corpo                            conteúdo dos arquivos, na ordem
```

## Manifesto

```
formato = 1

[pacote]
nome = bolsh
versao = 0.1.0
build = 0.10.2026
arquitetura = x86_64
descricao = Shell interativo do BoLinux
dependencia = libbo >= 0.1.0
fornece = shell

[arquivo]
caminho = programas/bolsh
modo = 0755
tamanho = 14832
sha256 = ...

[arquivo]
caminho = bib/libbolsh.bib
modo = 0644
tamanho = 8192
sha256 = ...
```

- `[pacote]`: mesmos campos do índice (menos `tamanho`, `sha256` e
  `caminho`, que descrevem o arquivo `.bop` no índice). O campo opcional
  `data` é a data de publicação do pacote.
- `[arquivo]`: um por arquivo do pacote, na mesma ordem do corpo.
  `caminho` é relativo e não pode ser absoluto nem conter `..`.

## Criação

```
empacotar <diretorio> <saida.bop>
```

O diretório contém:

```
meu-pacote/
├── PACOTE        manifesto base ([pacote] e [arquivo] só com caminho/modo)
└── arquivos/     árvore citada no manifesto
```

Tamanho e SHA-256 de cada arquivo são calculados na criação.

## Leitura e extração

- `pacote_ler_manifesto()` devolve só o manifesto (usado pelo gerador de índice).
- `pacote_extrair()` confere tamanho e SHA-256 de cada arquivo antes de
  gravar, respeita o modo e recusa caminhos inválidos.

O índice guarda o SHA-256 do arquivo `.bop` inteiro; a extração confere
também cada arquivo interno.
