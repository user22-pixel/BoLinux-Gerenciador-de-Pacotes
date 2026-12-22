# Formato do índice

O índice (`indice.bop`) é um arquivo de texto com seções, no formato
comum de metadados do BoLinux (ver `src/formato.c`). Ele é assinado como
está: qualquer byte alterado invalida a assinatura.

## Exemplo

```
formato = 1
repositorio = principal
gerado = 2026-12-19T12:00:00Z

[pacote]
nome = bolsh
versao = 0.1.0
build = 0.19.2026
arquitetura = x86_64
descricao = Shell interativo do BoLinux
data = 2026-12-19T12:00:00Z
dependencia = libbo >= 0.1.0
dependencia = libbolsh
conflito =
fornece = shell
tamanho = 14832
sha256 = ba7816bf... (64 caracteres hexadecimais)
caminho = pacotes/bolsh/bolsh-0.1.0-x86_64.bop
```

## Campos da raiz

| Campo | Obrigatório | Significado |
| --- | --- | --- |
| `formato` | sim | versão do formato (`1`) |
| `repositorio` | sim | nome do repositório que gerou o índice |
| `gerado` | não | data de geração (ISO 8601, UTC) |

## Campos de cada `[pacote]`

| Campo | Obrigatório | Significado |
| --- | --- | --- |
| `nome` | sim | nome do pacote |
| `versao` | sim | versão (comparável por `versao_comparar`) |
| `build` | não | identidade da compilação (ex.: `0.19.2026`) |
| `arquitetura` | sim | `x86_64`, `qualquer` etc. |
| `descricao` | não | descrição curta |
| `data` | não | data de publicação do pacote (ISO 8601, UTC); o `gerar-indice` preenche com o momento da publicação se o manifesto não trouxer |
| `dependencia` | não | pode repetir: `nome` ou `nome >= 1.0` |
| `conflito` | não | pode repetir |
| `fornece` | não | pode repetir: nome virtual oferecido |
| `tamanho` | sim | tamanho do arquivo `.bop` em bytes |
| `sha256` | sim | hash do arquivo `.bop` |
| `caminho` | sim | caminho relativo à raiz do repositório |

## Restrições de dependência

Aceitas em `dependencia` e `conflito`: `>=`, `>`, `<=`, `<`, `=`, `!=`
ou nenhum operador (versão exata). Várias restrições podem aparecer
separadas por espaço: `>= 1.2 < 2.0`.

## Controle de versões

- `formato = 1` identifica a geração do formato; leitores recusam
  versões desconhecidas.
- A versão do pacote é comparada por partes numéricas/alfabéticas:
  `0.2 < 0.10`, `1.0 < 1.0.1`, `1.0-rc1 < 1.0-rc2`.
- O índice é ordenado por nome e, dentro do nome, da versão mais nova
  para a mais antiga.
- A versão da própria infraestrutura fica em `VERSION`; a tag do
  Release publicado fica em `releases/VERSAO`.

## Geração

`ferramentas/gerar-indice.c` varre `pacotes/`, lê o manifesto de cada
`.bop`, calcula tamanho e SHA-256 e grava o índice; com a chave privada,
assina em seguida.
