# feSO — Sistema Operacional feSO

Microkernel x86 escrito em C++ como **projeto de graduação** e ferramenta de aprendizado de sistemas operacionais: processos, memória virtual, VFS, IPC por mensagens e drivers em user space.

> **Contexto:** projeto acadêmico ([monografia](https://hllustosa.github.io/feso-operating-system/feso-mono.pdf), [artigo REIC](http://seer.ufrgs.br/index.php/reic/article/view/79913)). Não é um SO de produção.
>
> **O que demonstra:** entendimento de abstrações de baixo nível, boot, linking e depuração sem runtime convencional — competências úteis para um desenvolvedor de aplicações ao diagnosticar performance, concorrência e integração com sistemas.

## Quick start

### Com Dev Container (recomendado)

1. Abra o repositório no VS Code / Cursor
2. **Reopen in Container** (`.devcontainer/`)
3. No terminal do container:

```bash
make iso    # compila kernel, drivers, apps e gera build/feso.iso
make run    # executa no QEMU (serial no terminal)
make run-gui # executa no QEMU com janela gráfica (WSLg / Linux)
make test   # testes host + integração QEMU
```

### Dependências locais

Ubuntu/Debian: `build-essential`, `nasm`, `grub-pc-bin`, `xorriso`, `qemu-system-x86`, cross-compiler `i386-elf-gcc` em `/opt/cross/bin`.

## Arquitetura

```
platform/     GRUB, ISO, scripts de link
arch/x86/     boot, CPU, MM, interrupções, I/O (específico x86)
hal/          interfaces portáveis (boot, memória, CPU, I/O)
kernel/       escalonador, VFS, mensagens, loader ELF
lib/          biblioteca userspace (syscalls, utilidades)
drivers/      drivers como módulos (Console, Timer, IDE, FAT, …)
apps/         Shell, Editor, Tetris, …
```

**Regra:** `kernel/` e `lib/` dependem apenas de `hal/`, nunca de `arch/x86/` diretamente.

## Comandos make

| Comando | Descrição |
|---------|-----------|
| `make` / `make all` | Compila tudo |
| `make iso` | Gera `build/feso.iso` |
| `make run` | QEMU com serial no stdout |
| `make run-gui` | QEMU com janela gráfica (GTK) |
| `make test` | Testes host + QEMU |
| `make docs` | Doxygen em `build/docs/` |
| `make format` | Formata C++ com clang-format |
| `make format-check` | Verifica formatacao (CI) |
| `make lint` | Analise estatica com clang-tidy |
| `make lint-fix` | Aplica correcoes automaticas do clang-tidy |
| `make clean` | Remove `build/` |

## Qualidade de codigo

Formatacao e lint usam **clang-format** e **clang-tidy** (configs em `.clang-format` e `.clang-tidy`).

```bash
make format        # aplica formatacao
make format-check  # falha se algo estiver fora do padrao
make lint          # analise estatica
make lint-fix      # corrige o que o clang-tidy conseguir sozinho
```

## Bootstrap do cross-compiler local

Use o **Dev Container** (recomendado) ou instale `i386-elf-gcc` em `/opt/cross/bin`. Se tiver o tarball `i386-elf-*.tar.xz`, execute:

```bash
./scripts/setup-cross.sh
make iso
```

## Limitações conhecidas

- x86 32-bit, Multiboot 1 / GRUB legacy
- Sem hardening de segurança
- Suporte SMP experimental (APIC)

## Licença

GPLv3 — ver [LICENSE](LICENSE).

## Documentação

Gerada na CI e publicada como artifact; histórico em [GitHub Pages](https://hllustosa.github.io/feso-operating-system/).
