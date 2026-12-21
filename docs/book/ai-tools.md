# AI and Code Intelligence CLI (`cxy ai`)

`cxy ai` is a compiler-backed code intelligence toolset built directly into the
`cxy` binary. It answers questions about Cxy code—module APIs, type members,
symbol types, references, real call-site examples, diagnostics, and language
rules—in a single fast, structured command.

It is designed for both **human developers** exploring a codebase from the
terminal and **AI coding agents** that need accurate, token-efficient answers
from the real compiler rather than guesswork or reading thousands of lines of
library source.

## Why `cxy ai` exists

- **One call answers:** Instead of opening a 1,000-line stdlib file to look up
  one method signature, `cxy ai outline` or `cxy ai members` returns the exact
  public surface in a few lines.
- **Builtins are inspectable:** Built-in types such as `String` and `strview`
  are compiled into `cxy` and have no file on disk to grep, yet `cxy ai members
  strview` and `cxy ai outline builtin` inspect them directly.
- **Short and bounded by default:** Plain-text output has no ANSI color codes or
  progress bars and is capped with `--max-lines` (default `60`).
- **Machine-readable everywhere:** Pass `--json` to any command for structured
  output.
- **Works on incomplete code:** Commands use the compiler's error-tolerant
  parser and analyzer, so inspection works even while a file has compile errors.

---

## Global flags (`cxy ai`)

All `cxy ai` subcommands accept these persistent flags:

| Flag | Default | Description |
|---|---|---|
| `--stdlib <dir>` | Auto-discovered | Root directory of the Cxy standard library. |
| `--packages <dir>` | `CXY_PACKAGES_DIR` or `.cxy/packages` | Directory containing installed packages. |
| `--json` | `false` | Emit machine-readable JSON output. |
| `--max-lines <n>` | `60` | Maximum number of output lines for bounded commands. |

---

## Subcommand reference

### `cxy ai guide` — Language reference & common pitfalls

Displays Cxy's built-in, task-oriented language reference cards, keywords, and
common traps—always matching your installed compiler version.

```sh
# List available topics and categories
cxy ai guide

# Look up a specific topic, category, keyword, or diagnostic code
cxy ai guide strings
cxy ai guide pointers-refs
cxy ai guide E0412

# Show all topics
cxy ai guide all

# Emit the raw embedded YAML guide document
cxy ai guide --raw
```

Flags: `--raw` (emit raw YAML), plus global `--json` and `--max-lines`.

---

### `cxy ai explain` — Diagnostic code reference

Explains a compiler diagnostic code with its cause, a wrong example, and a
corrected example. Run with no argument to list all documented codes.

```sh
# List all diagnostic codes
cxy ai explain

# Explain a specific error or warning code
cxy ai explain E0412
cxy ai explain E0207
cxy ai explain E0501 --json
```

Example output:

```text
E0412  No member or field on type
  Cause: The type has no member with that name. Stdlib string methods are lowercase (`endswith`, `startswith`), and `strview` has no `.split()` (use `split` from `stdlib/utils.cxy`). Run `cxy ai members <Type>`.
  Wrong: if name.endsWith(".md") { ... }
  Right: if name.endswith(".md") { ... }
```

---

### `cxy ai check` — Compact, cascade-cut diagnostics

Type-checks one or more files or directories and emits compact diagnostics with
error codes and source carets. Cascading follow-on errors inside the same
function body are trimmed so you can focus on root causes first.

```sh
cxy ai check src/main.cxy
cxy ai check src/ --max-lines 40
cxy ai check src/ --json
```

Example output:

```text
src/app.cxy:124:14 E0412 no member `endsWith` on `strview`; did you mean `endswith`
    if name.endsWith(".md") {
            ^^^^^^^^
src/docs.cxy:88:9 E0207 `range` is a keyword and cannot be a name
1 more error(s). Run `cxy ai explain E0412` for details.
```

**Exit codes:** `0` when clean, `1` when errors are found.

---

### `cxy ai outline` — Module public surface

Prints a concise overview of a file, standard library module, or `builtin`: the
import statement to use, each public declaration's signature and first doc line,
and indented members.

```sh
# Inspect a stdlib module
cxy ai outline stdlib/path.cxy

# Inspect a project file
cxy ai outline src/server.cxy

# Inspect built-in types and functions
cxy ai outline builtin

# Narrow output by substring match on symbol or container name
cxy ai outline stdlib/http.cxy --filter Client
```

Flags:
- `--filter <substr>` — Only include symbols whose name or container contains
  `<substr>`.

---

### `cxy ai members` — Type members & typo suggestions

Lists all public fields, methods, and operators of a struct, class, interface,
enum, or exception—marking inherited members. With `--name`, checks a specific
member and offers "did you mean" suggestions when the name is misspelled.

```sh
# Inspect a built-in type
cxy ai members strview

# Inspect a type from a stdlib module or project file
cxy ai members Vector --from stdlib/vector.cxy
cxy ai members HttpClient --from stdlib/http.cxy
cxy ai members Router --from src/router.cxy

# Look up a specific member (with near-miss suggestions)
cxy ai members strview --name endsWith
```

Example output:

```text
$ cxy ai members strview --name endsWith
no member endsWith on strview; did you mean endswith(suffix: This): bool
```

Flags:
- `--from <file|module>` — File or module from which to resolve the type.
- `--name <member>` — Look up a specific member name (suggests close matches if
  absent).

---

### `cxy ai at` — Inspect symbol at cursor

Answers "what is at this exact position?" given a 1-based `<file>:<line>:<col>`
location. Prints the symbol's kind, resolved type, signature, doc comment, and
definition location.

```sh
cxy ai at src/server.cxy:42:18
cxy ai at src/server.cxy:42:18 --json
```

---

### `cxy ai refs` — Compiler-verified references

Finds all references to a symbol across files, verified by the compiler's name
and type resolver (not a raw text grep). Accepts a symbol name (`func`,
`Type.member`) or a `<file>:<line>:<col>` location.

```sh
# Find every use of a method across src/
cxy ai refs Router.dispatch --from src/router.cxy --in src/

# Search multiple directories
cxy ai refs parseConfig --from src/config.cxy --in src/ --in tests/

# Find references starting from a cursor position
cxy ai refs src/config.cxy:18:10 --in src/
```

Flags:
- `--from <file|module>` — File or module to resolve the symbol name from.
- `--in <dir|file>` — Directory or file to search (repeatable; defaults to the
  current directory).

---

### `cxy ai examples` — Real call-site examples

Shows real, compiler-verified call sites of a function, method, or type with
surrounding context. By default, searches both the Cxy standard library and the
current directory—ideal for seeing how an API is actually used in practice.

```sh
# See how a stdlib function is called
cxy ai examples ls --from stdlib/path.cxy

# Show up to 5 examples from specific directories
cxy ai examples Router.dispatch --from src/router.cxy --in src/ --in tests/ --limit 5

# Look up examples from a source position
cxy ai examples src/client.cxy:64:12 --limit 3
```

Flags:
- `--from <file|module>` — File or module to resolve the symbol from.
- `--in <dir|file>` — Directory or file to search (repeatable; defaults to
  stdlib + current directory).
- `--limit <n>` — Maximum number of examples to show (default `3`).

---

### `cxy ai scan` — Structured symbol index (JSON Lines)

Emits every public declaration and member across files or directories as
versioned JSON Lines (`v: 1`), suitable for building search indexes,
documentation generators, or AI knowledge graphs.

Each scanned file produces one `file` record (with a SHA-256 content hash so
indexes can skip unchanged files) followed by one `symbol` record per
declaration or member:

```json
{"t":"file","v":1,"language":"cxy","source":"stdlib","path":"stdlib/path.cxy","hash":"sha256:..."}
{"t":"symbol","key":"cxy:stdlib/path.cxy#ls","kind":"Function","name":"ls","container":null,"signature":"pub func ls(path: PathLike, ...): !void","returns":"!void","doc":"...","import":"import { ls } from \"stdlib/path.cxy\"","visibility":"public","lines":[317,340]}
```

```sh
# Index embedded builtins and the standard library into a JSONL file
cxy ai scan --builtins --source stdlib /path/to/stdlib -o stdlib-index.jsonl

# Index an installed package (uses @<package>/... paths and package-root imports)
cxy ai scan --source package .cxy/packages/my-kit -o my-kit-index.jsonl

# Index your project source
cxy ai scan --source project src/ -o project-index.jsonl
```

Flags:
- `--builtins` — Include embedded built-in symbols (`path: "builtin"`).
- `--source <name>` — Label emitted on `file` records (e.g. `stdlib`, `package`,
  `project`).
- `--package <name>` — Override the package name when scanning with
  `--source package` (normally auto-detected from `Cxyfile.yaml`).
- `-o`, `--output <file>` — Write JSONL output to a file instead of stdout.

**Automatic filtering and package API discovery:**

- Recursive scans skip hidden directories (`.git/`, `.cxy/`, etc.), `build/`,
  `node_modules/`, configured build output directories from `Cxyfile.yaml`, and
  test files (`*.spec.cxy`, `*.test.cxy`, `*_spec.cxy`, `*_test.cxy`).
- With `--source project`, installed packages (`--packages` / `CXY_PACKAGES_DIR`)
  are automatically excluded so dependency symbols are never mixed into project
  records.
- With `--source package`, if the package root has an `index.cxy` exporting its
  public API, `cxy ai scan` follows those exports transitively and namespaces
  paths and keys under `@<package>/` with ready-to-use package-root imports
  (`import { Foo } from "@<package>"`).

---

### `cxy ai packages` — Installed project dependencies

Lists installed dependencies (including `dev-dependencies`) for the current
project along with their resolved root directories.

```sh
# Human-readable list
cxy ai packages

# Machine-readable JSON Lines
cxy ai packages --json

# Include the current project first and attach each Cxyfile.yaml `metadata:` block
cxy ai packages --json --meta
```

Example JSON output with `--meta`:

```json
{"name":"my-app","version":"0.1.0","root":"/abs/path/to/my-app","dev":false,"metadata":{"ai":{"languages":{"cxy":["src"]}}}}
{"name":"http-kit","version":"1.2.0","root":"/abs/path/to/http-kit","dev":false}
```

Without `--meta`, uninstalled dependencies emit a warning on stderr and are
skipped (exit `0`). With `--meta`, any missing dependency is an error prompting
you to run `cxy package install` (exit `1`).

---

## Compact build & test output (`CXY_AI=1`)

Outside `cxy ai`, you can set `CXY_AI=1` in the environment when running `cxy
build`, `cxy test`, or `cxy package` commands to switch the CLI into a quiet,
token-efficient mode (which also implies `NO_COLOR`):

```sh
CXY_AI=1 cxy build src/main.cxy
CXY_AI=1 cxy test src/
CXY_AI=1 cxy package test
```

When `CXY_AI=1` is set:

- **No noise:** ANSI colors, progress bars, spinners, and timing banners are
  suppressed.
- **Builds:** Diagnostics are printed compactly (`file:line:col: error: ...`
  plus source line and caret, capped at 10 errors), ending with `build: ok` or
  `build: failed (N errors)`.
- **Tests:** Passing tests are silent; failures print `FAIL <name>
  (<file>:<line>)` with the assertion message, ending with `tests: P passed, F
  failed`.
- **Package installs:** Silent on success; a single-line reason on failure.

---

## Common workflows

### Exploring an unfamiliar codebase or library

```sh
# 1. See what dependencies the project uses
cxy ai packages

# 2. Inspect a module's public API in one screen
cxy ai outline src/store.cxy

# 3. Check methods on a specific type
cxy ai members Store --from src/store.cxy

# 4. View real call sites before writing new code
cxy ai examples Store.query --from src/store.cxy --in src/
```

### Diagnosing and fixing compiler errors

```sh
# 1. Get compact, root-cause diagnostics with error codes
cxy ai check src/app.cxy

# 2. Look up the exact error code
cxy ai explain E0412

# 3. Check the right member name or language rule
cxy ai members strview --name endsWith
cxy ai guide strings

# 4. Inspect the exact expression type at the failing line
cxy ai at src/app.cxy:124:14
```

### Indexing a project and its dependencies

```sh
# Index builtins + stdlib
cxy ai scan --builtins --source stdlib "$CXY_STDLIB_DIR" -o index/stdlib.jsonl

# Discover installed packages and scan each one
cxy ai packages --json | while read -r line; do
  # Extract root path and scan with --source package
  ...
done

# Index project code
cxy ai scan --source project src/ -o index/project.jsonl
```
