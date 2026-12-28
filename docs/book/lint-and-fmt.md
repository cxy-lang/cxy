# Formatting and Linting

Cxy includes a built-in code formatter (`cxy fmt`) and a declarative, type-aware
linter (`cxy lint`). Both tools work out of the box with sensible defaults and
share a single `.cxy.yaml` configuration file at your project root.

---

## Formatting code with `cxy fmt`

`cxy fmt` reformats Cxy source files into a consistent, readable layout while
preserving comments, `///` doc comments, and intentional blank lines.

### Basic usage

By default, `cxy fmt` formats files **in place**:

```sh
# Format all Cxy files in the current directory
cxy fmt

# Format specific files or directories in place
cxy fmt src/ tests/

# Check formatting in CI without modifying files (exits 1 if any file needs formatting)
cxy fmt --check src/

# Preview changes as a diff without writing files (exits 1 if any file would change)
cxy fmt --diff src/

# Format from stdin to stdout (useful for editors and pipelines)
cxy fmt --stdin < src/main.cxy
```

You can also combine `--stdin` with `--check` to verify piped input without
printing the formatted result (`0` if already formatted, `1` otherwise).

### CLI flags (`cxy fmt`)

| Flag | Description |
|---|---|
| `-c`, `--config <path>` | Path to a `.cxy.yaml` config file (auto-discovered upward if omitted). |
| `--check` | Check whether files are formatted without modifying them; prints unformatted paths and exits `1` if changes are needed. |
| `--diff` | Print a diff for each file that would change without modifying files; exits `1` if changes are needed. |
| `--stdin` | Read Cxy source from standard input and write formatted code to standard output. |
| `--max-width <n>` | Override the maximum target line width (`20`–`400`). |
| `--indent <n>` | Override the indentation width in spaces (`1`–`16`). |
| `--no-color` | Disable ANSI colors in diff output. |

**Exit codes:** `0` when all files are clean or formatted successfully, `1` when
unformatted files are found (under `--check` / `--diff`) or when a file has
parse or I/O errors, and `2` when the configuration file fails to load.

> **Safe handling of syntax errors:** Files with parse errors are never
> partially rewritten. `cxy fmt` prints an error for the offending file and
> leaves it untouched.

### Formatting options (`fmt:` in `.cxy.yaml`)

Configure project-wide formatting preferences under the `fmt:` key in
`.cxy.yaml`:

```yaml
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
    - "generated/**"
```

| Option | Default | Allowed values | Effect |
|---|---|---|---|
| `indent_width` | `4` | `1`–`16` | Number of spaces per indentation level (ignored when `use_tabs: true`). |
| `use_tabs` | `false` | `true`, `false` | Indent with hard tabs instead of spaces. |
| `max_width` | `100` | `20`–`400` | Target line length before wrapping expressions and parameter lists. |
| `semicolons` | `omit` | `omit`, `always`, `preserve` | Control optional statement-ending semicolons. |
| `control_parens` | `preserve` | `omit`, `always`, `preserve` | Control optional outer parentheses in `if`, `while`, `for`, `switch`, and `match` headers. |
| `trailing_commas` | `never` | `never`, `multiline`, `preserve` | Control trailing commas in lists, struct literals, and arguments. |
| `brace_style` | `same_line` | `same_line`, `next_line` | Place opening `{` on the same line or on a new line. |
| `sort_imports` | `none` | `none`, `grouped` | Leave imports in order or sort and group them. |
| `blank_lines_between_items` | `1` | `0`–`3` | Blank lines inserted between top-level declarations. |
| `exclude` | `[".cxy/**", "tests/**/__snapshots/**"]` | list of globs | Paths skipped by `cxy fmt` (relative to the `.cxy.yaml` directory). |

### Skipping regions verbatim

Wrap code that relies on manual alignment (such as lookup tables or ASCII
diagrams) with `// cxy-fmt: off` and `// cxy-fmt: on` comments:

```cxy
// cxy-fmt: off
const MATRIX = [
    1,  0,  0,  0,
    0,  1,  0,  0,
    0,  0,  1,  0,
    0,  0,  0,  1
]
// cxy-fmt: on
```

`asm { ... }` blocks, triple-quoted multiline strings `"""..."""`, and `f"..."`
string interiors are automatically preserved verbatim.

---

## Linting code with `cxy lint`

`cxy lint` checks your Cxy codebase for bugs, dead imports, style issues, and
opportunities to use cleaner modern Cxy syntax—and can apply safe fixes
automatically.

### Basic usage

```sh
# Lint the current directory using .cxy.yaml (or the `recommended` preset by default)
cxy lint

# Lint specific files or directories
cxy lint src/ tests/

# Check for modern syntactic sugar opportunities and auto-fix them
cxy lint --preset sugar --fix src/

# Run strict checks and fail CI on warnings as well as errors
cxy lint --preset strict --deny-warnings src/

# Emit machine-readable JSON diagnostics
cxy lint --format json src/

# Load an extra project or team rule pack
cxy lint --rules ./rules/security.yaml src/
```

### CLI flags (`cxy lint`)

| Flag | Description |
|---|---|
| `-c`, `--config <path>` | Path to a `.cxy.yaml` config file (auto-discovered upward if omitted). |
| `-r`, `--rules <path>` | Load an additional YAML rule file (can be repeated). |
| `--preset <name>` | Override the active built-in preset (`recommended`, `strict`, `sugar`, `minimal`, `none`). |
| `--fix` | Apply safe auto-fixes in place (re-runs up to 3 passes until clean). |
| `--type-aware` | Force semantic type-checking even when no active rule requires type information. |
| `-f`, `--format <fmt>` | Output format: `text` (default) or `json`. |
| `--deny-warnings` | Exit with code `1` if any warnings are reported (not just errors). |
| `--stdlib <dir>` | Root directory of the Cxy standard library (used by type-aware rules). |
| `--packages <dir>` | Directory containing installed packages (default: `.cxy/packages`). |
| `-D`, `--define <name>` | Add a compiler definition for `#if defined(...)` branches (can be repeated). |
| `--no-color` | Disable ANSI colors in text output. |

**Exit codes:** `0` when clean (or only info/warnings without
`--deny-warnings`), `1` when errors are reported (or warnings with
`--deny-warnings`), and `2` on configuration or usage errors.

### Fast vs. type-aware execution

`cxy lint` automatically chooses the fastest execution mode for your active rule
set:

- **Syntax-only mode:** When all enabled rules inspect syntax structure alone,
  `cxy lint` skips type-checking entirely. This runs in milliseconds per file
  and works even on standalone or partially written files.
- **Type-aware mode:** Whenever any enabled rule needs resolved types (for
  example, `prefer-optional-borrow`, `prefer-enum-shorthand`, or a custom rule
  with `type:` / `has-member:` predicates)—or when you pass `--type-aware`—`cxy
  lint` type-checks each file once and evaluates semantic predicates accurately.

When running type-aware rules on a project with conditional compilation flags,
pass the same `-D` defines you use to build (e.g. `cxy lint -D __CXY_THREADS_ENABLED__ src/`).

### JSON output

Passing `--format json` emits a single JSON object suitable for CI annotations
or editor integrations:

```json
{
  "files": 12,
  "errors": 0,
  "warnings": 1,
  "infos": 0,
  "fixesApplied": 0,
  "diagnostics": [
    {
      "file": "src/app.cxy",
      "line": 14,
      "col": 10,
      "endLine": 14,
      "endCol": 19,
      "severity": "warn",
      "rule": "unused-import",
      "message": "unused import `HashMap`",
      "fix": ""
    }
  ]
}
```

---

## Built-in presets and rules

### Presets

| Preset | Purpose | Type-checking required? |
|---|---|---|
| `recommended` | Default when no `.cxy.yaml` overrides it. Core bug/hygiene rules (`warn`) plus low-noise syntactic sugar hints (`info`). | No |
| `sugar` | Enables all syntactic sugar and style modernization rules at `warn`. Ideal for modernizing a codebase with `cxy lint --preset sugar --fix`. | Yes |
| `strict` | Enables all built-in hygiene, documentation, metric, style, and sugar rules (`unused-import` and `self-comparison` become `error`). | Yes |
| `minimal` | Only `unused-import` and `self-comparison` at `warn`. | No |
| `none` | Disables all built-in rules (useful when running only custom `--rules` packs). | Only if custom rules require it |

### Built-in rules reference

`cxy lint` ships with **35 built-in rules** (**26** enabled by `--preset sugar`).

#### Hygiene and correctness

| Rule ID | `recommended` | `strict` | Auto-fix | Description |
|---|---|---|---|---|
| `unused-import` | `warn` | `error` | Yes | Flags imported symbols in `import { A, B } from "..."` that are never referenced. Supports partial-list auto-fix (removing only unused entries from `import { A, B }`) and skips files using parse plugins (`import plugin` / `PluginActionExpr`) or `include` to avoid false positives. |
| `empty-block` | `warn` | `warn` | — | Flags empty `{}` blocks on `if`, `else`, `while`, `for`, or `catch` with no comment inside. |
| `self-comparison` | `warn` | `error` | — | Flags comparisons (`==`, `!=`, `<`, `<=`, `>`, `>=`) with identical left and right operands. |
| `redundant-else-return` | `info` | `warn` | — | Flags an `else` branch immediately after an `if` block that always terminates (`return`, `break`, `continue`, `raise`). |
| `no-catch-reformat-reraise` | `warn` | `warn` | — | Flags `catch` blocks that build and re-raise a new exception instead of propagating or using bare `raise`. |

#### Style, documentation, and metrics

| Rule ID | `recommended` | `sugar` | `strict` | Auto-fix | Description |
|---|---|---|---|---|---|
| `unnecessary-control-parens` | `off` | `warn` | `warn` | Yes | Flags unnecessary outer parens on braced `if`/`while`/`for`/`switch`/`match` headers. |
| `redundant-case-keyword` | `off` | `warn` | `warn` | Yes | Flags redundant `case` keywords in `switch`/`match` arms. |
| `require-pub-doc` | `off` | `off` | `warn` | — | Requires a `///` doc comment on public top-level declarations. |
| `max-func-lines` | `off` | `off` | `warn` (`120`) | — | Flags functions whose body exceeds `max` lines (default `120`). |
| `max-params` | `off` | `off` | `warn` (`7`) | — | Flags functions declaring more than `max` parameters (default `7`). |
| `naming-convention` | `off` | `off` | `off` | — | Enforces regex patterns for `files`, `types`, `funcs`, and `consts`. |

#### Syntactic sugar modernization (syntax-only)

| Rule ID | `recommended` | `sugar` / `strict` | Auto-fix | Description |
|---|---|---|---|---|
| `prefer-field-punning` | `info` | `warn` | Yes | Suggests `S{ x, &&y }` instead of `S{ x: x, y: &&y }`. |
| `redundant-double-bang` | `info` | `warn` | Yes | Simplifies redundant `!!x` in boolean conditions (`if`, `while`, `?:`, `&&`, `\|\|`) to `x`. |
| `prefer-in-operator` | `info` | `warn` | Yes | Rewrites bounds checks (`x >= a && x <= b` → `x in a..=b`) and 3+ equality chains (`x == a \|\| x == b \|\| x == c` → `x in (a, b, c)`). |
| `prefer-discard-var` | `info` | `warn` | Yes | Suggests `var _ = expr` instead of `@unused var _x = expr`. |
| `prefer-optional-index` | `info` | `warn` | Yes | Rewrites `opt ? (*opt).[i] : null` to `opt?.[i]`. |
| `prefer-is-variant` | `info` | `warn` | Yes | Rewrites boolean 2-arm `match`/`switch` on `.Variant` to `x is .Variant`. |
| `prefer-string-suffix` | `info` | `warn` | Yes | Rewrites `String("...")` to `"..." .S` and `strview("...")` to `"..." .s`. |
| `prefer-diverging-catch` | `info` | `warn` | Yes | Rewrites `expr catch { return ... }` (and `break`/`continue`/`raise`) to `expr catch return ...`. |
| `redundant-yield` | `off` | `warn` | Yes | Strips redundant trailing `yield` in expression `if`, `switch`, and `match` block arms. |
| `prefer-expr-if` | `off` | `warn` | Yes | Rewrites `var x: T; if/switch/match ... { x = ... }` into expression `if`, `switch`, or `match` form (using implicit tail expressions, no `yield`). |
| `prefer-destructuring` | `off` | `warn` | Yes | Suggests `var (a, b) = t` or `var { x, y } = s` instead of sequential field/tuple bindings. |
| `prefer-catch-match` | `off` | `warn` | — | Suggests typed `catch match { ... }` instead of manually matching `ex!` inside `catch`. |
| `prefer-err-defer` | `off` | `warn` | — | Suggests `defer!` for `catch { cleanup(); raise }` blocks that only clean up on error. |
| `prefer-inferred-type` | `off` | `warn` | Yes | Removes redundant explicit types when the initializer already carries the type (e.g. `name: String = "x".S` → `name = "x".S`). |

#### Type-aware semantic rules

| Rule ID | `recommended` | `sugar` / `strict` | Auto-fix | Description |
|---|---|---|---|---|
| `prefer-optional-borrow` | `off` | `warn` | Yes | Rewrites `(*x).m` on optional/pointer types supporting `&.` to `x&.m`. |
| `redundant-ptr-deref` | `off` | `warn` | Yes | Rewrites `(*x).m` on a raw pointer `^T` to `x.m`. |
| `prefer-enum-shorthand` | `off` | `warn` | Yes | Rewrites `Enum.Variant` inside an enum `switch` or payload-enum `match` arm to `.Variant`. |
| `avoid-temp-string-stream` | `off` | `warn` | Partial | Flags `os << f"..."` (auto-fixable) and temporary `String` allocations created solely to stream into `<<`. |
| `prefer-coalesce-assign` | `off` | `warn` | Yes | Rewrites `if !opt { opt = rhs }` or `if opt == null { opt = rhs }` on optionals to `opt ??= rhs`. |
| `prefer-if-let` | `off` | `warn` | Yes | Rewrites adjacent `var x = expr; if x { ... }` (when optional `x` is only used inside the `if`, handling `*x` and `x&.` borrows) to `if var x = expr { ... }` without flagging standalone `if opt` (`x` remains `T?`). |
| `prefer-coalesce` | `off` | `warn` | Yes | Rewrites `opt ? *opt : def` and `opt != null ? *opt : def` (or inverted `== null`) on optionals to `opt ?? def`. |
| `prefer-optional-chain` | `off` | `warn` | Yes | Rewrites `opt ? (*opt).m : null` and `opt ? opt&.m : null` on optionals to `opt?.m`. |
| `prefer-optional-truthy` | `off` | `warn` | Yes | Simplifies `if opt != null` to `if opt` and `if opt == null` to `if !opt` on optionals. |
| `prefer-diverging-coalesce` | `off` | `warn` | Yes | Rewrites `var o = e; if !o { return ... }; var x = *o` (and `break`/`continue`/`raise`) to `var x = e ?? return ...`. |

---

## Inline suppressions

When a rule reports a deliberate exception, silence it with a `// cxy-lint:`
comment:

```cxy
// Suppress one or more rules on the next line
// cxy-lint: ignore unused-import
import { DebugHook } from "./debug.cxy"

// cxy-lint: ignore empty-block, prefer-if-let
if ready {}

// Suppress all rules on the next line
// cxy-lint: ignore
var raw = (*ptr).value

// Suppress a rule on the same line (trailing comment)
if x == x { runSelfTest() } // cxy-lint: ignore self-comparison
```

To silence a rule (or all rules) for an entire file, place `ignore-file` near
the top of the file:

```cxy
// cxy-lint: ignore-file max-func-lines, prefer-string-suffix
```

Or `// cxy-lint: ignore-file` with no rule IDs to suppress every lint rule in
that file.

---

## Unified `.cxy.yaml` configuration

Both `cxy lint` and `cxy fmt` automatically discover `.cxy.yaml` by walking
upward from the target path (or current directory) toward the repository root.

```yaml
# .cxy.yaml
lint:
  extends:
    - recommended
    - ./rules/team-rules.yaml
  exclude:
    - ".cxy/**"
    - "tests/**/__snapshots/**"
    - "generated/**"
  builtin:
    unused-import: error
    empty-block: warn
    redundant-else-return: off
    max-func-lines: { severity: warn, max: 120 }
    max-params: { severity: warn, max: 7 }
    naming-convention:
      severity: warn
      files: "^[a-z][a-z0-9-]*(\\.spec)?\\.cxy$"
      types: "^[A-Z][A-Za-z0-9]*$"
      funcs: "^[a-z_][A-Za-z0-9_]*$"
      consts: "^[A-Z][A-Z0-9_]*$"
  rules:
    - id: no-raw-println-in-lib
      severity: warn
      message: "Use the logger instead of `println(...)` in library code"
      include: ["src/lib/**"]
      pattern: "println($$$ARGS)"

fmt:
  indent_width: 4
  use_tabs: false
  max_width: 100
  semicolons: omit
  control_parens: preserve
  trailing_commas: never
  brace_style: same_line
  sort_imports: none
  blank_lines_between_items: 1
  exclude:
    - ".cxy/**"
    - "tests/**/__snapshots/**"
```

Standalone rule files loaded via `extends:` or `--rules <file.yaml>` can place
`rules:`, `builtin:`, and `extends:` either at the top level or under a `lint:`
section. When two rule packs define a rule with the same `id`, the later one
wins.

---

## Writing custom YAML rules

You can define project-specific lint rules directly in `.cxy.yaml` (under
`lint.rules`) or in separate YAML rule files passed with `--rules`. No compiler
plugin or build step is required.

### Rule schema

```yaml
- id: rule-name                  # Required kebab-case identifier
  severity: warn                 # off | info | warn | error (default: warn)
  message: "Explain issue on `$X`"  # Required; interpolates $VAR captures
  include: ["src/**"]            # Optional glob filter (relative to config root)
  exclude: ["**/*.spec.cxy"]     # Optional glob exclusion
  kind: CallExpr                 # Optional syntax node kind filter
  pattern: "(*$X).$M"            # Optional Cxy code pattern with metavariables
  inside: FuncDecl               # Optional required ancestor node kind
  not-inside: TestDecl           # Optional forbidden ancestor node kind
  has: RaiseStmt                 # Optional required descendant node kind
  not-has: ReturnStmt            # Optional forbidden descendant node kind
  where:                         # Optional structural and type-aware predicates
    ...
  fix: "$X&.$M"                  # Optional auto-fix replacement template
```

### Pattern metavariables

Patterns are ordinary Cxy expressions, statements, declarations, or types
extended with metavariables:

| Metavariable | Matches |
|---|---|
| `$NAME` | Any single node or identifier token (uppercase `[A-Z][A-Z0-9_]*`), captured as `NAME`. |
| `$_` | Any single node (anonymous wildcard, not captured). |
| `$$$NAME` | Zero or more sibling arguments, statements, or items, captured as `NAME`. |
| `$$$_` | Zero or more sibling items (anonymous variadic wildcard). |

- **Whitespace and comments** are ignored while matching, so formatting
  differences never break a pattern.
- **Repeated metavariables** must match structurally identical code. For
  example, `pattern: "$X == $X"` matches `a == a` and `obj.len() == obj.len()`,
  but not `a == b`.

### Structural `where:` predicates

Structural predicates run without type-checking:

- **Node-level predicates:**
  - `visibility`: `pub` or `private` (on declarations)
  - `has-doc`: `true` or `false` (whether a `///` doc comment is attached)
  - `has-attr`: attribute name that must be present (e.g. `inline`)
  - `missing-attr`: attribute name that must be absent (e.g. `pure`)
  - `name`: regex string or `{ matches: "...", not-matches: "..." }` on a declaration or identifier name
  - `path`: regex string or `{ matches: "..." }` on an import path
  - `text`: regex string or `{ matches: "...", not-matches: "..." }` on the full matched source text
- **Captured metavariable predicates** (keyed by uppercase variable name, e.g. `X:`):
  - `matches`: regex that `$X`'s source text must match
  - `not-matches`: regex that `$X`'s source text must not match
  - `kind`: syntax node kind of `$X` (e.g. `Ident`, `CallExpr`)

### Type-aware `where:` predicates

Adding any semantic predicate to a metavariable automatically enables
type-checking for that rule:

| Predicate | Value | Description |
|---|---|---|
| `type` | string / regex | Resolved Cxy type name (exact match or regex, e.g. `"String"`, `"^Vector\\["`). |
| `type-kind` | kind name | Category of the resolved type: `Primitive`, `Pointer`, `Reference`, `Optional`, `Result`, `Slice`, `Array`, `Tuple`, `Union`, `Weak`, `Nominal`, `Func`, `Iterator`, `AnonStruct`. |
| `has-member` | string | True if the type defines the given field, method, or operator (e.g. `"&."`, `"empty"`, `"view"`). |
| `is-class` | `true` / `false` | Whether the resolved type is a `class`. |
| `is-struct` | `true` / `false` | Whether the resolved type is a `struct`. |
| `is-optional` | `true` / `false` | Whether the resolved type is an optional (`T?`). |
| `is-pointer` | `true` / `false` | Whether the resolved type is a raw pointer (`^T`). |
| `is-const` | `true` / `false` | Whether the resolved type is `const`-qualified. |

### Auto-fix templates (`fix:`)

When a rule provides a `fix:` template, `cxy lint --fix` replaces the matched
span with the template, substituting every `$VAR` and `$$$VAR` with the exact
source text captured for that metavariable.

### Custom rule examples

**1. Enforce architectural import boundaries (syntax-only):**

```yaml
rules:
  - id: no-ui-imports-in-core
    severity: error
    message: "Core modules must not import from `ui/`"
    include: ["src/core/**"]
    kind: ImportDecl
    where:
      path: { matches: "ui/" }
```

**2. Prefer `.empty()` over `.size() == 0` with auto-fix (type-aware):**

```yaml
rules:
  - id: prefer-empty-method
    severity: warn
    message: "Use `$X.empty()` instead of `$X.size() == 0`"
    pattern: "$X.size() == 0"
    where:
      X:
        has-member: "empty"
    fix: "$X.empty()"
```

**3. Ban `println` outside tests and CLI entry points (syntax-only):**

```yaml
rules:
  - id: no-println-in-library
    severity: warn
    message: "Avoid `println` in library code; pass an OutputStream or logger"
    include: ["src/**"]
    exclude: ["src/cli/**", "**/*.spec.cxy"]
    not-inside: TestDecl
    pattern: "println($$$ARGS)"
```

Run your custom rule pack directly to test it before adding it to `.cxy.yaml`:

```sh
cxy lint --preset none --rules ./my-rules.yaml src/
```
