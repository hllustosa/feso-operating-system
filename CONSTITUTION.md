# Constituição do feSO

Fonte de verdade dos padrões de estilo e limpeza do código. Novas regras entram aqui antes de serem aplicadas em massa no repositório.

## Como usar

1. Registrar a regra neste arquivo.
2. Aplicar depois, em mudanças pequenas e testáveis (ver `.cursor/rules/kernel-iterativo.mdc`).
3. Código novo e alterações locais devem seguir as regras já registradas.
4. Não há obrigação de migrar o legado de uma vez, salvo item explícito neste documento.

---

## Regra 1 — Idioma do código

**Padrão:** identificadores, comentários e mensagens voltadas ao projeto devem ser em **português brasileiro**, na medida do possível.

**Exceção:** manter inglês quando o nome for jargão estabelecido, ou quando o conceito, estrutura ou mecanismo for da CPU ou da área técnica em inglês (ex.: `interrupt`, `page`, `ELF`, `VFS`, `PID`, `kmalloc`, `IRQ`, nomes de registradores, siglas de protocolos).

**Escopo prático:** código novo e alterações locais seguem esta regra. Renomear o legado em massa não é exigido por esta regra.

**Estado atual:** o repositório já usa português em grande parte (`Lista`, `adicionar`, `descritor`, etc.) misturado com inglês técnico. Esta constituição formaliza o padrão; migração ampla do legado fica para itens futuros, se desejado.

### Exemplos

Preferir:

- `obter_pid`
- `abrir_arquivo`
- `memoria_inferior_kb`

Manter:

- `IRQ`, `CR3`, `ELF`, `VFS`
- `Avl` (nome do algoritmo)

---

## Regra 2 — Comentários, encoding e cabeçalhos

**Encoding:** arquivos-fonte usam **UTF-8**. Comentários não podem ter caracteres inválidos, `?` no lugar de acentos (`fun??o`, `v?lidos`) nem mojibake (`estÃ£o`, `m�todo`).

**Idioma e qualidade:** comentários em português brasileiro, com gramática correta e texto preciso. Jargão técnico em inglês segue a Regra 1. Quando o fluxo vier de especificação externa (ex.: ATA/ATAPI), resumir com clareza e citar a referência se ajudar.

**Formato dentro de função/método:** apenas comentários de linha com `//`.

**Formato de blocos longos:** antes da declaração da função (não dentro do corpo), no estilo:

```text
/*
 * Cada linha começa com espaço-asterisco.
 * Texto em português, claro e objetivo.
 */
```

**Doxygen:** onde a API já usa `/*!` ou `/**`, manter o marcador; só corrigir encoding e texto.

**Licença nos fontes:** não colocar cabeçalho GPL (nem outro bloco de licença) no topo dos arquivos. O arquivo começa direto no `#include`, guard ou código.

---

## Regra 3 — Nomes de arquivos e diretórios

**Padrão:** nomes de arquivos-fonte e de diretórios do projeto usam **snake_case** e começam com **letra minúscula** (`[a-z][a-z0-9_]*`).

**Escopo:** pastas e arquivos em `apps/`, `drivers/`, `kernel/`, `lib/`, `arch/`, `hal/`, `platform/`, `tests/` (e afins). Não se aplica a `build/` nem a artefatos gerados.

**Código novo:** deve nascer já neste padrão. Identificadores C++ (classes, funções) seguem a Regra 1 e **não** precisam espelhar o nome do arquivo.

**Exemplos:** `processo.cpp`, `drivers/console/teclado.cpp`, `lib/syscall_asm.asm`. Evitar: `Processo.cpp`, `Console/`, `_Syscall.asm`.

---

## Regra 4 — Artefatos finais sem extensão

**Padrão:** binários e executáveis finais do feSO **não** usam extensão de arquivo (sem `.o`, `.bin`, `.elf`, etc.).

**Inclui:** kernel (`/boot/kernel` na ISO; em `build/boot/kernel` no host), módulos de driver e app (`drivers/console`, `app/shell`, …), trampolim (`drivers/tramp`).

**Exceção — intermediários:** objetos gerados só para o toolchain em `build/` (saída de `g++ -c` / `nasm`) podem continuar com `.o`. Imagem de mídia (`feso.iso`) e arquivos de dados (`doc.txt`) mantêm extensão própria.
