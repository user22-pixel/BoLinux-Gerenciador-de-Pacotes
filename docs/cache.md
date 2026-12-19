# Cache local

## Localização

Base escolhida nesta ordem:

1. `BOPAC_CACHE` (variável de ambiente)
2. `~/.cache/bopac`
3. `/var/cache/bopac`

## Estrutura

```
<base>/
├── indices/
│   └── <repositorio>/
│       ├── indice.bop              índice validado
│       ├── indice.bop.assinatura   assinatura Ed25519
│       └── meta.bop               ETag, Last-Modified, URL, fingerprint da chave
├── chaves/
│   └── <repositorio>.pem           chave pública (quando o catálogo indica URL)
├── pacotes/
│   └── <ab>/<sha256>.bop           pacotes completos, nomeados pelo hash
└── parciais/
    └── <arquivo>.parte            downloads em andamento (retomada)
```

## Atualização dos índices

- O `meta.bop` guarda `ETag`, `Last-Modified`, a URL que funcionou e a
  impressão digital da chave pública.
- A próxima consulta envia `If-None-Match`/`If-Modified-Since`; um
  HTTP 304 evita baixar o índice de novo.
- Gravações são atômicas (arquivo temporário + `rename`): um índice
  corrompido nunca substitui um bom.

## Pacotes

- Nomeados pelo SHA-256: um arquivo que já está no cache é reutilizado
  apenas se o hash conferir.
- O download vai para `parciais/` e só é promovido para `pacotes/`
  depois da verificação.
- Limpar o cache é seguro: tudo é baixado de novo quando preciso.
