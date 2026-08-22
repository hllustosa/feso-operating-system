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

---

## Regra 5 — Convenções de código limpo

Aplica-se a **código novo** e a arquivos que forem editados de propósito. Não migrar o legado em massa só para cumprir esta regra.

### 5.1 Nomes de identificadores

- **Funções, métodos, variáveis, parâmetros e membros:** `snake_case`, nomes claros (evitar abreviações opacas como `tmp`/`aux`/`x`, salvo índices curtos de loop óbvios).
- **Classes, structs, `enum class` e aliases de tipo semânticos:** `PascalCase` (CamelCase com inicial maiúscula). Ex.: `Processo`, `InfoArquivo`, `EstadoProcesso`.
- **Proibido:** identificadores no estilo `Arq_Info`, `Tec_Status`, `Bloco_Ide` (mistura de abreviação + underscore + Maiúscula). Preferir `InfoArquivo`, `StatusTeclado`, `BlocoIde`.
- Constantes nomeadas / macros de configuração: `MAIUSCULAS_COM_UNDERLINE` ou `constexpr` com nome significativo em `snake_case`/`PascalCase` conforme o papel.
- Idioma: Regra 1.

### 5.2 Tipagem canônica

- Preferir tipos de `hal/tipos.hpp` e `arch/<arch>/tipos_arch.hpp` (`uint32_t`, `feso::Pid`, `feso::EnderecoVirtual`, `feso::Tamanho`, etc.).
- Evitar `unsigned int` / `int` genéricos em API nova quando existir alias adequado.
- Enums e resultados de domínio podem viver em headers do módulo (`processo.hpp`, `vfs.hpp`); primitivos e aliases de ponteiro/ID ficam em `hal/tipos.hpp`.

### 5.3 Sem números ou strings mágicas

- Não espalhar literais com significado de domínio no meio da lógica (portas, opcodes, IRQs, tamanhos de setor, magic de protocolo, paths fixos).
- Definir antes em `.hpp`/`.h` (ou no topo do `.cpp` só se for estritamente local ao arquivo), com nome significativo e/ou comentário da origem (spec ATA, Multiboot, ELF, etc.).

### 5.4 Ordem no arquivo `.cpp`

De cima para baixo, em geral:

1. Includes  
2. Constantes / tipos estritamente locais (quando a Regra 5.6 permitir)  
3. Funções de **maior abstração** / API principal  
4. Funções de nível médio  
5. Auxiliares / detalhes / funções menos importantes **no final**

No `.hpp`: tipos e API pública primeiro.

### 5.5 Comentários (incentivados)

- Além da Regra 2: em headers com structs/protocolos complexos, documentar campos/layout e **citar fonte confiável** (especificação, referência estável).
- Comentários explicam o *porquê*, restrições e invariantes — não repetem o óbvio do código.

### 5.6 Definições mínimas no `.cpp`

- O `.cpp` é sobretudo **implementação**.
- **No cabeçalho** do módulo: `struct`/`class`/`enum`/`typedef`/`using` compartilháveis, protótipos da API, constantes/macros de domínio.
- **No `.cpp`:** implementação, estado interno (`static` / namespace anônimo quando couber), helpers privados cujo protótipo não precisa ser público.
- **Proibido** como padrão: `.cpp` cheio de `#define`, `struct` e listas de protótipos no topo (ex. legado em `drivers/hdd/hdd.cpp`). Extrair para `include/…hpp` ao limpar o módulo.
- **Exceção:** tipo/constante estritamente local a uma função ou detalhe em namespace anônimo sem uso externo.

### 5.7 Assembly apenas atrás do HAL

- `kernel/`, `drivers/`, `apps/` e a lib de usuário **não** embutem `asm`/`__asm__` nem consomem `.asm` diretamente.
- Instruções de máquina e acesso a registradores ficam em `arch/<arch>/…`, expostos por APIs em `hal/`. O cliente chama a função do HAL.
- Arquivos `.asm` de boot/syscall/trampolim pertencem a `arch/…`.
- Ao tocar código com `asm` fora dessa camada, extrair para o HAL/arch.

### 5.8 Extensão de headers e includes

- Headers **novos** em C++: preferir `.hpp`. Legado `.h` só ao estender módulo que já é `.h`.
- Headers do projeto: `#include "..."`. Biblioteca padrão / externos (se houver): `#include <...>`.

### Exemplos

Preferir:

```cpp
struct InfoArquivo {
    feso::Tamanho tamanho;
};
constexpr uint8_t ATA_CMD_IDENTIFY = 0xEC; // ATA/ATAPI: IDENTIFY DEVICE
```

Evitar:

```cpp
struct Arq_Info { unsigned int tam; };
outportb(0x1F7, 0xEC); // literais mágicos no meio da lógica
```
