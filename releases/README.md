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

## Convenção: um pacote por componente

O sistema BoLinux é publicado em pacotes separados, um por componente:

| Pacote | Conteúdo |
| --- | --- |
| `bolinux-nucleo` | Kernel Linux 7.3.9-BoLinux (`/inicio/vmlinuz`). |
| `bolinux-boot` | Bootloader BoIniciar (UEFI) e configuração do menu. |
| `bolinux-base` | Init, carregador dinâmico, libc, identidade e configurações base. |
| `bolinux-bolsh` | Shell interativo `bolsh`. |
| `bolinux-sergra` | Servidor gráfico `sergra`. |
| `bolinux-boinstall` | Instalador `boinstall` e expansão do UltraFS. |
| `bolinux-rede` | Rede, HTTPS e suporte a pacotes `.bop`. |

O nome de cada arquivo segue:

```
bolinux-<componente>-<versao>-<build>.bop
ex.: bolinux-nucleo-0.2-0.11.2026.bop
```

- A versão é a do BoLinux (`0.2`, sem o prefixo `v`) e o `build` identifica
  a compilação (ex.: `0.11.2026`).
- A arquitetura fica no manifesto do pacote (`x86_64`).
- Os pacotes são gerados pelo `./gerar-pacotes.sh` do repositório
  principal, que também assina o índice com a chave do repositório.
- A geração **não é automática**: os pacotes entram aqui apenas quando
  gerados e são publicados pelo workflow junto do índice.
- O `indice.bop` lista todos os pacotes presentes aqui, sem limite
  (inclusive os builds antigos: `0.7`, `0.8` e `0.9.2026`).
