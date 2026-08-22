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
