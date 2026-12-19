# Publicação e hospedagem

## Pasta `releases/`

Os artefatos finais ficam em `releases/` neste repositório:

```
releases/
├── VERSAO                      versão publicada (ex.: 0.1.0)
├── README.md
├── indice.bop                  índice assinado
├── indice.bop.assinatura
├── principal.publica.pem      chave pública do repositório
└── <nome>-<versao>-<arquitetura>.bop
```

## Publicação automática

`.github/workflows/publicar.yml` roda quando algo em `releases/` muda na
branch `main` (ou manualmente):

1. lê `releases/VERSAO`;
2. cria (ou reaproveita) o GitHub Release `v<VERSAO>` neste repositório;
3. envia todos os arquivos de `releases/` como artefatos do release.

É um mecanismo próprio, independente do repositório principal do
BoLinux: o BoLinux não é notificado nem versiona esses arquivos.

## Hospedagem independente

O catálogo aponta para onde os arquivos estiverem:

- **GitHub Releases** (padrão): `.../releases/download/v<VERSAO>/`
- **servidor próprio:** qualquer pasta servida por HTTP/HTTPS
- **espelho/CDN:** URLs alternativas no campo `espelho`

Como o índice usa caminhos relativos, mudar de hospedagem exige só trocar
a `url` no catálogo - os metadados e as assinaturas continuam válidos.

## Gerar uma publicação

```bash
# 1. empacote e coloque os .bop em uma árvore de repositório
./build/empacotar pacote-fonte repositorio/pacotes/teste/teste-1.2.3-x86_64.bop

# 2. gere e assine o índice
./build/gerar-indice repositorio principal chaves/principal.privada.pem

# 3. copie os artefatos para releases/ e suba a versão
cp repositorio/indice.bop repositorio/indice.bop.assinatura releases/
cp chaves/principal.publica.pem releases/
echo 0.2.0 > releases/VERSAO
```

A chave privada nunca é publicada: a assinatura é feita antes ou em um
ambiente com segredo de CI.
