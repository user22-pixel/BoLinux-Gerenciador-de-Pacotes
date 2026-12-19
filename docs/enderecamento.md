# Endereçamento

## Identidade de um pacote

Um pacote é identificado por três campos:

```
<nome>/<versao>/<arquitetura>
ex.: bolsh/0.1.0/x86_64
```

Essa identidade não diz onde o arquivo está: ela é resolvida consultando
os índices dos repositórios do catálogo.

## Endereço lógico

Na documentação e nas mensagens usa-se o esquema `bopac:`:

```
bopac:bolsh/0.1.0/x86_64
```

## Endereço físico

O índice de cada repositório registra o caminho **relativo** do arquivo:

```
caminho = pacotes/bolsh/bolsh-0.1.0-x86_64.bop
```

A URL final é a URL base do repositório (ou espelho) mais esse caminho:

```
https://servidor/repo/  +  pacotes/bolsh/bolsh-0.1.0-x86_64.bop
= https://servidor/repo/pacotes/bolsh/bolsh-0.1.0-x86_64.bop
```

Assim o mesmo índice e os mesmos metadados valem em qualquer hospedagem:
servidor próprio, espelho, CDN ou releases do GitHub.

## Resolução de URLs

- URL base sem barra final é tratada como diretório (`https://host/repo`
  + `indice.bop` = `https://host/repo/indice.bop`).
- Redirecionamentos (301/302/303/307/308) são seguidos até 5 vezes.
- Caminhos absolutos e URLs completas substituem a base.
