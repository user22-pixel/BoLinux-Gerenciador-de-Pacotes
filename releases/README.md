# releases

Artefatos finais do BoLinux - Gerenciador de Pacotes.

Coloque aqui os arquivos prontos para distribuição:

- pacotes `.bop`;
- `indice.bop` e `indice.bop.assinatura` do repositório publicado;
- a chave pública (`principal.publica.pem`).

Ao mudar algo nesta pasta na branch `main`, o workflow
`.github/workflows/publicar.yml` publica tudo automaticamente no GitHub
Releases deste repositório, com a etiqueta `v$(cat VERSAO)`.

A versão publicada fica em `VERSAO`.

## Convenção: um pacote por build

Cada build do BoLinux tem o seu próprio pacote, com o nome:

```
bolinux-<versao>-<build>.bop
ex.: bolinux-0.1-0.9.2026.bop
```

- A versão é a do BoLinux (`0.1`, sem sufixo) e o `build` identifica a
  compilação (ex.: `0.9.2026`).
- A arquitetura não entra no nome: o pacote é do sistema BoLinux inteiro.
- A geração **não é automática**: o pacote é criado apenas quando
  solicitado.
- Quando gerado, o pacote entra aqui em `releases/` e é publicado pelo
  workflow junto dos demais artefatos.
