# Cxy Linter & Formatter Design (`cxy lint`, `cxy fmt`)

This document specifies `cxy lint` (a YAML-driven structural + type-aware linter with auto-fix) and `cxy fmt` (a lossless CST Wadler-Lindig formatter). Both are detached CLI commands built directly on `@cxy-core`'s lossless `SyntaxTree` and `cxy-cxy`'s `CompilerDb`, with zero external dependencies.

---

## 1. Unified Configuration (`.cxy.yaml`)

`cxy lint` and `cxy fmt` auto-discover `.cxy.yaml` by walking upward from the target path (or current working directory) to the repository root. Users can also pass `--config <path>` (both tools) or `--rules <path>` (`cxy lint`, repeatable) to load standalone rule packs.

```yaml
# .cxy.yaml
lint:
  extends:
    - recommended              # built-in preset: recommended | strict | sugar | minimal | none
    - ./rules/team-rules.yaml  # relative path to additional YAML rule pack
  exclude:
    - ".cxy/**"
    - "tests/**/__snapshots/**"
  builtin:
    unused-import: warn
    empty-block: warn
    redundant-return: off
    max-func-lines: { severity: warn, max: 120 }
    max-params: { severity: warn, max: 7 }
    naming-convention:
      severity: warn
      files: "^[a-z][a-z0-9-]*(\\.spec)?\\.cxy$"
      types: "^[A-Z][A-Za-z0-9]*$"
      funcs: "^[a-z_][A-Za-z0-9_]*$"
  rules:
    - id: prefer-optional-borrow
      severity: warn
      message: "Use `$X&.$M` instead of `(*$X).$M` to borrow in place"
      pattern: "(*$X).$M"
      where:
        X: { has-member: "&." }
      fix: "$X&.$M"

fmt:
  indent_width: 4
  use_tabs: false
  max_width: 100
  semicolons: omit             # omit | always | preserve
  control_parens: preserve     # omit | always | preserve
  trailing_commas: never       # never | multiline | preserve
  brace_style: same_line       # same_line | next_line
  sort_imports: none           # none | grouped
  blank_lines_between_items: 1
  exclude:
    - ".cxy/**"
    - "tests/**/__snapshots/**"
```

Standalone rule files passed via `--rules <file.yaml>` or `extends:` may either have a top-level `rules:` list directly or a `lint:` section.

---

## 2. `cxy lint` Design

### 2.1 Architecture

```
  YAML config / --rules ─► Config Loader (src/lint/config.cxy)
                                │
                                ▼
  Source files ─► SyntaxTree (lossless CST) ──► CST Pattern Matcher (src/lint/pattern.cxy)
                        │                               │
                        │ (only if any active rule      │ captures: Map[Name -> ElemIdx / Span]
                        │  needs semantic info)         ▼
                        └─► CompilerDb (TypeCheck) ─► Predicate Evaluator (src/lint/engine.cxy)
                                                        │
                        Built-in Rules (src/lint/builtins.cxy) ──┤
                                                        ▼
                                            Inline Suppression Filter
                                                        │
                                                        ▼
                                       Diagnostics (text/json) + --fix Edits
```

**Two-speed execution (automatic):**
- Rules that only inspect CST structure (`pattern`, `kind`, `inside`, `not-inside`, `has`, `not-has`, `name`, `text`, `path`, `visibility`, `has-doc`, `has-attr`, `missing-attr`) run **CST-only** (~1-2 ms/file, zero typechecking, works on standalone or partial files).
- If any active rule uses a semantic predicate (`type`, `type-kind`, `has-member`, `is-class`, `is-struct`, `is-optional`, `is-pointer`, `is-const`) or `--type-aware` is passed, `cxy lint` checks the file once via `CompilerDb` and evaluates predicates against `BodyResult` + `TypeTable`.

### 2.2 Declarative YAML Rule Schema

```yaml
- id: rule-name                  # required, kebab-case identifier
  severity: warn                 # off | info | warn | error (default: warn)
  message: "Message with `$X`"   # required; supports $VAR interpolation
  include: ["src/**"]            # optional glob filter (relative to config root)
  exclude: ["**/*.spec.cxy"]     # optional glob exclusion
  kind: CallExpr                 # optional CST SyntaxKind filter
  pattern: "(*$X).$M"            # optional Cxy CST pattern with metavariables
  inside: FuncDecl               # optional ancestor SyntaxKind
  not-inside: TestDecl           # optional forbidden ancestor SyntaxKind
  has: RaiseStmt                 # optional required descendant SyntaxKind
  not-has: ReturnStmt            # optional forbidden descendant SyntaxKind
  where:                         # optional predicates on node or captured metavars
    visibility: pub              # pub | private (on declarations)
    has-doc: false               # true | false (/// doc comment attached)
    has-attr: inline             # attribute name present
    missing-attr: pure           # attribute name absent
    name: { matches: "^_" }      # regex on declaration/identifier name
    path: { matches: "ir/" }     # regex on ImportDecl path string
    text: { matches: "..." }     # regex on matched source text
    X:                           # predicates on captured metavar $X
      matches: "^[a-z]"          # regex on $X source text
      not-matches: "^_"          # negated regex on $X source text
      kind: Ident                # CST SyntaxKind of $X
      type: "String"             # resolved Cxy type name (exact or regex)
      type-kind: Optional        # Primitive|Pointer|Reference|Slice|Array|Tuple|Optional|Result|Union|Nominal|Func|Enum
      has-member: "&."           # type defines member or operator (e.g. "&.", "empty", "view")
      is-class: true             # bool
      is-struct: true            # bool
      is-optional: true          # bool
      is-pointer: true           # bool
      is-const: true             # bool
  fix: "$X&.$M"                  # optional auto-fix replacement template
```

### 2.3 Pattern Grammar & Matching

Patterns are valid Cxy snippets extended with metavariables:
- `$NAME` (uppercase `[A-Z][A-Z0-9_]*`): matches any single CST node or identifier token.
- `$_`: anonymous single-node wildcard (not captured).
- `$$$NAME`: matches zero or more sibling items/arguments/statements in a list (e.g. `println($$$ARGS)`, `if $C { $$$BODY }`).
- `$$$_`: anonymous variadic wildcard.
- **Repeated metavariables**: if `$X` appears multiple times (e.g. `$X == $X`), every occurrence must match structurally identical non-trivia tokens.
- **Parsing**: metavariables are rewritten to sentinel identifiers (`__cxy_mv_one_NAME`, `__cxy_mv_many_NAME`) before parsing with `@cxy-core`'s real parser (trying expression, statement, item, and type wrappers in order). Trivia (whitespace, comments) is ignored during matching, while matched spans preserve exact source offsets.

### 2.4 Built-in Rules

| Rule ID | Default (`recommended`) | Kind | Description |
|---|---|---|---|
| `unused-import` | `warn` | CST | Imported symbol in `import { A, B } from "..."` never referenced in the file (auto-fixable) |
| `empty-block` | `warn` | CST | Empty `{}` block on `if`/`else`/`while`/`for`/`catch` without a comment inside |
| `self-comparison` | `warn` | CST | Binary comparison (`==`, `!=`, `<`, `<=`, `>`, `>=`) with identical LHS and RHS |
| `redundant-else-return` | `info` | CST | `else` branch immediately after an `if` block that always terminates (`return`/`break`/`continue`/`raise`) |
| `max-func-lines` | `off` (opt-in) | CST | Function body exceeds configured line limit (`max`, default 120) |
| `max-params` | `off` (opt-in) | CST | Function declares more than `max` parameters (default 7) |
| `naming-convention` | `off` (opt-in) | CST | Enforce regex conventions on `files`, `types`, `funcs`, `consts` |
| `require-pub-doc` | `off` (opt-in) | CST | Public top-level declarations must have a `///` doc comment |
| `unnecessary-control-parens` | `off` (`strict`: `warn`) | CST | Unnecessary outer parens on braced `if`/`while`/`for`/`switch`/`match` headers (auto-fixable) |
| `redundant-case-keyword` | `off` (`strict`: `warn`) | CST | Redundant `case` keyword in `switch`/`match` branches (auto-fixable) |
| `no-catch-reformat-reraise` | `warn` | CST | Catch block that constructs and re-raises a new exception instead of letting the error propagate or using bare `raise` |
| `prefer-optional-borrow` | `off` (`strict`/`sugar`: `warn`) | Semantic | `(*x).m` on an `Optional`/`Ptr` type with `&.` → fix `x&.m` |
| `redundant-ptr-deref` | `off` (`strict`/`sugar`: `warn`) | Semantic | `(*x).m` on a raw pointer `^T` → fix `x.m` |
| `prefer-enum-shorthand` | `off` (`strict`/`sugar`: `warn`) | Semantic | `Enum.Variant` inside an enum `switch` or payload-enum `match` case → fix `.Variant` |
| `avoid-temp-string-stream` | `off` (`strict`/`sugar`: `warn`) | Semantic | `os << f"..."` (auto-fixable to `os << ...`) or `os << localHelper(...)` allocating a temporary `String` just to stream into `<<` |
| `prefer-field-punning` | `info` (`strict`/`sugar`: `warn`) | CST | Struct literal `S{ x: x, y: &&y }` → fix `S{ x, &&y }` |
| `redundant-double-bang` | `info` (`strict`/`sugar`: `warn`) | CST | Redundant `!!x` in boolean conditions (`if`, `while`, `?:`, `&&`, `\|\|`) → fix `x` |
| `prefer-in-operator` | `info` (`strict`/`sugar`: `warn`) | CST | Bounds checks (`x >= a && x <= b` → `x in a..=b`) and 3+ equality/inequality chains (`x == a \|\| x == b \|\| x == c` → `x in (a, b, c)`) |
| `prefer-discard-var` | `info` (`strict`/`sugar`: `warn`) | CST | Unused `@unused var _x = expr` → fix `var _ = expr` |
| `prefer-optional-index` | `info` (`strict`/`sugar`: `warn`) | CST | Ternary `opt ? (*opt).[i] : null` → fix `opt?.[i]` |
| `prefer-is-variant` | `info` (`strict`/`sugar`: `warn`) | CST | Boolean 2-arm `match`/`switch` on `.Variant` → fix `x is .Variant` |
| `prefer-expr-if` | `off` (`strict`/`sugar`: `warn`) | CST | `var x: T; if c { x = a } else { x = b }` → fix `var x: T = if c { yield a } else { yield b }` |
| `prefer-destructuring` | `off` (`strict`/`sugar`: `warn`) | CST | Sequential `var a = t.0; var b = t.1` → `var (a, b) = t`, or `var x = s.x; var y = s.y` → `var { x, y } = s` |
| `prefer-catch-match` | `off` (`strict`/`sugar`: `warn`) | CST | Manual `match ex!` / `if ex! is Err` inside `catch { ... }` → suggest typed `catch match { ... }` |
| `prefer-err-defer` | `off` (`strict`/`sugar`: `warn`) | CST | `catch { cleanup(); raise }` purely cleaning up on error → suggest `defer!` |
| `prefer-string-suffix` | `info` (`strict`/`sugar`: `warn`) | CST | `String("...")` → `"..." .S` and `strview("...")` → `"..." .s` (auto-fixable) |
| `prefer-inferred-type` | `off` (`strict`/`sugar`: `warn`) | CST | Redundant explicit type on fields and `var`/`const` with unambiguous defaults (`maxRequests: u64 = 100` → `maxRequests = 100.u64`, `name: String = "x".S` → `name = "x".S`, `s: strview = "hi"` → `s = "hi".s`) |
| `prefer-coalesce-assign` | `off` (`strict`/`sugar`: `warn`) | Semantic | `if !opt { opt = rhs }` or `if opt == null { opt = rhs }` on `Optional` → fix `opt ??= rhs` |
| `prefer-if-let` | `off` (`strict`/`sugar`: `warn`) | Semantic | `var x = expr; if x { ... *x ... }` (when `x` is unused after the `if`) → suggest `if var x = expr` to scope `x` to the `if` |

**Presets**:
- `recommended`: core bug/hygiene rules + zero-noise CST sugar hints (`info`), stays CST-only (no typecheck overhead).
- `sugar`: enables all syntactic sugar & style modernization rules (CST + semantic) at `warn` — ideal for migrating a codebase with `cxy lint --preset sugar --fix`.
- `strict`: enables all built-in rules (hygiene, metrics, pub docs, style, and all sugar rules).
- `minimal` / `none`: minimal or empty rule baseline.

### 2.5 Inline Suppressions & Auto-Fix

- Next-line suppression: `// cxy-lint: ignore <rule-id>[, <rule-id>...]` (or `// cxy-lint: ignore` for all rules on the next line).
- Trailing-line suppression: `code() // cxy-lint: ignore <rule-id>`.
- File-wide suppression: `// cxy-lint: ignore-file <rule-id>` near the top of the file.
- `--fix`: collects non-overlapping `(start, end, replacement)` edits per file, applies them back-to-front, and re-runs up to 3 passes (stopping when fixed or no edits apply).

### 2.6 CLI (`cxy lint`)

Detached command (`root.addDetachedCommand`):

```
cxy lint [flags] [paths...]

Flags:
  --config <path>      Path to .cxy.yaml config file
  --rules <path>       Additional YAML rule file (repeatable)
  --preset <name>      Built-in preset (recommended | strict | sugar | minimal | none)
  --fix                Apply safe auto-fixes in place
  --type-aware         Force semantic typechecking even if no rule requires it
  --format <fmt>       Output format: text (default) | json
  --deny-warnings      Exit with code 1 on warnings as well as errors
  --stdlib <dir>       Cxy stdlib directory (for type-aware rules)
  --packages <dir>     Installed packages directory (default .cxy/packages)
  -D, --define <name>  Compiler definition for `#if defined` branches (repeatable)
  --no-color           Disable ANSI colors
```

Exit codes: `0` clean, `1` errors found (or warnings with `--deny-warnings`), `2` configuration/usage error.

---

## 3. `cxy fmt` Design

### 3.1 Wadler-Lindig Doc IR over Lossless CST

`cxy fmt` walks `@cxy-core`'s `SyntaxTree` and builds a compact arena-backed **Doc IR** (`src/fmt/doc.cxy`):
- `Text(strview)` — literal token text (zero-copy slice of source when unchanged)
- `Line` — space `" "` when flat, newline + current indent when broken
- `SoftLine` — empty `""` when flat, newline + current indent when broken
- `HardLine` — unconditional newline + current indent
- `LiteralLine` — unconditional newline with no indent (for multiline strings / verbatim regions)
- `Indent(doc)` — increase indent by one level (`indent_width` spaces or `\t`)
- `Group(doc)` — try flat; break to multiline if exceeding `max_width` or containing a `HardLine`
- `IfBreak(broken, flat)` — e.g. trailing commas only when multiline
- `Concat(docs...)` — sequence

### 3.2 Comment, Blank-Line & Verbatim Preservation

- **Trivia attachment**: before formatting each CST node, scan adjacent `Whitespace`, `LineComment`, and `BlockComment` trivia:
  - Leading comments emit above the node with proper indentation; `///` doc comments stay glued to their declaration with no blank line between.
  - Trailing same-line `//` comments stay on the same line separated by 2 spaces (or 1 space if inside a tight construct).
  - Blank lines between statements/items are preserved (clamped to at most 1 blank line).
- **Verbatim escapes**:
  - `// cxy-fmt: off` … `// cxy-fmt: on` emits exact original source text untouched.
  - `asm { ... }`, triple-quoted strings `"""..."""`, and `f"..."` string interiors are preserved verbatim.
  - Files with parse errors (`SyntaxTree.diagnostics().hasErrors()`) are skipped with a clear error rather than partially reformatted.

### 3.3 Formatting Options (`fmt:` in `.cxy.yaml`)

| Option | Default | Values |
|---|---|---|
| `indent_width` | `4` | integer (`2`, `4`, `8`) |
| `use_tabs` | `false` | `true` \| `false` |
| `max_width` | `100` | integer |
| `semicolons` | `omit` | `omit` \| `always` \| `preserve` |
| `control_parens` | `preserve` | `omit` \| `always` \| `preserve` |
| `trailing_commas` | `never` | `never` \| `multiline` \| `preserve` |
| `brace_style` | `same_line` | `same_line` \| `next_line` |
| `sort_imports` | `none` | `none` \| `grouped` |
| `blank_lines_between_items` | `1` | integer (`0`..`2`) |
| `exclude` | `[".cxy/**"]` | glob list |

### 3.4 CLI (`cxy fmt`)

Detached command (`root.addDetachedCommand`):

```
cxy fmt [flags] [paths...]

Flags:
  --config <path>      Path to .cxy.yaml config file
  --check              Check formatting without modifying files (exit 1 if unformatted)
  --diff               Print unified diff for files that would change
  --stdin              Read source from stdin and write formatted code to stdout
  --max-width <n>      Override max line width
  --indent <n>         Override indent width
```
