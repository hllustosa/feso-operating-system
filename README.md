# feSO — Sistema Operacional

[![CI](https://github.com/hllustosa/feso-operating-system/actions/workflows/ci.yml/badge.svg)](https://github.com/hllustosa/feso-operating-system/actions/workflows/ci.yml)

**Um sistema operacional x86 escrito em C++, construído para explorar na prática os mecanismos e abstrações fundamentais de sistemas operacionais.**

O **feSO** é um sistema operacional baseado em uma arquitetura de microkernel, originalmente desenvolvido como projeto de graduação.

O projeto reúne implementações de conceitos que normalmente permanecem escondidos sob sistemas operacionais, runtimes e frameworks modernos: boot, gerenciamento de memória, processos, comunicação entre processos, sistemas de arquivos, carregamento de executáveis e interação com hardware.

Mais do que uma implementação isolada de cada conceito, o projeto explora como esses componentes se relacionam para formar um sistema coerente.

> O feSO é um projeto experimental e educacional, não um sistema operacional destinado a uso em produção.

## Publicações

O projeto foi originalmente desenvolvido no contexto acadêmico e resultou em trabalhos documentando sua arquitetura, implementação e os conceitos explorados durante seu desenvolvimento.

* **Monografia de graduação:** [Sistema Operacional feSO — Monografia](https://hllustosa.github.io/feso-operating-system/feso-mono.pdf?utm_source=chatgpt.com)
* **Artigo científico publicado na REIC:** [feSO: Um Sistema Operacional para Ensino de Sistemas Operacionais](http://seer.ufrgs.br/index.php/reic/article/view/79913?utm_source=chatgpt.com)

Esses trabalhos documentam a versão acadêmica original do projeto. O repositório atual preserva e evolui essa implementação como um ambiente prático para explorar conceitos de sistemas.

## O que o projeto implementa

O feSO explora e implementa, entre outros:

* Separação entre kernel e espaço de usuário
* Gerenciamento e escalonamento de processos
* Memória virtual
* IPC baseado em troca de mensagens
* Carregamento e execução de binários ELF
* Virtual File System (VFS)
* Suporte a sistemas de arquivos
* Drivers modulares
* Abstração de hardware
* Boot e inicialização da plataforma x86
* Interrupções e comunicação com hardware
* Aplicações executando no espaço de usuário

A proposta não é competir com sistemas operacionais existentes, mas fornecer uma implementação concreta desses mecanismos, permitindo estudar suas responsabilidades, interfaces e interações.

## Arquitetura

```text
platform/     GRUB, geração da ISO e scripts de linkedição
arch/x86/     Boot, CPU, memória, interrupções e I/O específicos do x86
hal/          Interfaces de abstração de hardware
kernel/       Escalonador, VFS, mensagens, processos e loader ELF
lib/          Biblioteca do espaço de usuário e abstrações de syscalls
drivers/      Drivers modulares (Console, Timer, IDE, FAT, ...)
apps/         Aplicações de usuário (Shell, Editor, Tetris, ...)
```

A arquitetura estabelece uma separação explícita entre os componentes genéricos do sistema e os detalhes específicos da plataforma:

```text
kernel/ e lib/
       ↓
      hal/
       ↓
   arch/x86/
```

**Regra arquitetural:** `kernel/` e `lib/` dependem apenas de `hal/` e nunca diretamente de `arch/x86/`.

Essa organização mantém a dependência da arquitetura concentrada nas camadas apropriadas e torna mais explícitas as fronteiras entre abstrações do sistema e detalhes de hardware.

## Quick Start

### Com Dev Container — recomendado

O projeto inclui uma configuração de desenvolvimento reproduzível utilizando Dev Container.

1. Abra o repositório no VS Code ou Cursor.
2. Execute **Reopen in Container** utilizando a configuração em `.devcontainer/`.
3. No terminal do container:

```bash
make iso
```

O comando compila os componentes do sistema e gera:

```text
build/feso.iso
```

Você também pode utilizar:

```bash
make run
```

Para executar no QEMU utilizando a saída serial no terminal.

## Executando o feSO no QEMU

Depois de compilar o projeto e gerar `build/feso.iso`, execute:

```bash
qemu-system-i386 \
  -cdrom build/feso.iso \
  -m 128M \
  -display gtk \
  -no-reboot \
  -no-shutdown
```

Isso inicia uma máquina virtual x86 com 128 MB de memória e utiliza a ISO gerada pelo projeto como mídia de boot.

### Parâmetros utilizados

| Parâmetro               | Descrição                                              |
| ----------------------- | ------------------------------------------------------ |
| `-cdrom build/feso.iso` | Inicializa o QEMU utilizando a ISO gerada pelo projeto |
| `-m 128M`               | Disponibiliza 128 MB de memória para a máquina virtual |
| `-display gtk`          | Abre a saída gráfica em uma janela GTK                 |
| `-no-reboot`            | Impede que o QEMU reinicie automaticamente             |
| `-no-shutdown`          | Mantém o QEMU aberto após o desligamento do sistema    |

Caso o ambiente suporte a configuração incluída no projeto:

```bash
make run-gui
```

Para executar utilizando a saída serial:

```bash
make run
```

## Comandos Make

| Comando             | Descrição                                             |
| ------------------- | ----------------------------------------------------- |
| `make` / `make all` | Compila todos os componentes                          |
| `make iso`          | Gera `build/feso.iso`                                 |
| `make run`          | Executa no QEMU com saída serial no terminal          |
| `make run-gui`      | Executa no QEMU com janela gráfica                    |
| `make test`         | Executa testes no host e testes de integração no QEMU |
| `make docs`         | Gera a documentação com Doxygen em `build/docs/`      |
| `make format`       | Formata o código com clang-format                     |
| `make format-check` | Verifica se o código segue o padrão de formatação     |
| `make lint`         | Executa análise estática com clang-tidy               |
| `make lint-fix`     | Aplica correções automáticas quando possível          |
| `make clean`        | Remove os artefatos em `build/`                       |

## Desenvolvimento e qualidade de código

O projeto utiliza ferramentas para manter consistência e verificar problemas estáticos no código:

* **clang-format** para formatação
* **clang-tidy** para análise estática
* **Doxygen** para geração de documentação
* Testes executados no host e em ambiente QEMU
* Dev Container para padronização do ambiente de desenvolvimento

```bash
# Formatação
make format
make format-check

# Análise estática
make lint
make lint-fix

# Testes
make test

# Documentação
make docs
```

## Dependências locais

O Dev Container é a forma recomendada de executar o projeto. Caso prefira configurar o ambiente manualmente, são necessárias dependências como:

```text
build-essential
nasm
grub-pc-bin
xorriso
qemu-system-x86
```

Também é necessário um cross-compiler `i386-elf-gcc` disponível em:

```text
/opt/cross/bin
```

## Bootstrap do cross-compiler

Caso você possua um tarball `i386-elf-*.tar.xz`, o script de bootstrap pode ser utilizado:

```bash
./scripts/setup-cross.sh
make iso
```

## Limitações conhecidas

O projeto possui limitações compatíveis com seu escopo experimental:

* Arquitetura x86 de 32 bits
* Multiboot 1 com GRUB
* Suporte SMP experimental via APIC
* Ausência de mecanismos modernos de hardening de segurança
* Não possui como objetivo compatibilidade ou robustez para workloads de produção

## Licença

Este projeto é distribuído sob a licença **MIT**. Consulte [LICENSE](LICENSE) para mais informações.
