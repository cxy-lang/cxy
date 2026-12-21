# `cxy ai`: the compiler as a tool for AI agents

Status: design. Builds on the engine (§3 of [design.md](design.md)) and the IDE layer
(`src/ide/analysis.cxy`).

`cxy ai` is a command group that answers the questions coding agents ask about Cxy code in one
short call, exactly, from the same engine that compiles it. Its first user is migent, whose coders
work on Cxy projects; it must work just as well from any shell or agent harness.

---

## 1. Why

Measured on migent's coders working on Cxy projects:

- **Reading library source to find one signature.** An agent that needs `ls` or `strview.endswith`
  reads `path.cxy` (about 4,000 tokens) or greps the stdlib, and every later model call pays for it
  again. The stdlib is 55 files, about 38,500 lines, about 2,900 declarations.
- **Builtins can't be read at all.** `String`, `strview` and friends live in `builtins.cxy`, which is
  compiled into the binary and not installed, so agents guess (`endsWith`, `startsWith`).
- **Hand-written indexes fall behind.** `STDLIB.md` covers about 107 declarations by hand.
- **Compile-error rounds.** Errors are written for people at a terminal: long, colored, sometimes a
  C compiler error from generated code that says nothing about the Cxy source. Each round costs a
  full build log in context.
- **The same traps, again and again** (§6): agents rediscover each one at the price of a round.

The engine already knows all of this: declarations with members (`documentSymbols`), doc comments
(`extractLeadingDocComment`), types (`hoverAt`), definitions and references, diagnostics with codes.
`cxy ai` puts it behind commands shaped for agents.

---

## 2. Principles

1. **One call answers.** Each command returns what an agent needs to act, not a pointer to read more.
2. **Short and bounded.** Plain text, one line per item, a hard cap (`--max-lines`, default 60) with
   "N more, narrow with …" at the end. Never colour, never a progress bar.
3. **`--json` everywhere.** The same content for programs; field names stable within a version.
4. **Exact.** Answers come from the engine, not from patterns; a command that cannot resolve says so
   in one line instead of guessing.
5. **No build needed.** Everything below `codegen` works on code that does not compile yet, thanks
   to the error-tolerant parser.
6. **Versioned outputs.** Formats carry `v`; a change that breaks a reader bumps it.

---

## 3. Commands

| Command | Answers | Built from |
|---|---|---|
| `cxy ai scan <dir\|files…> [--builtins] [--source name] [--package name]` | Every public declaration and member as records (§4), for an index. | `items`, `signatures`, `documentSymbols`, doc comments, import paths |
| `cxy ai outline <file\|module>` | A module's public surface: the import line, then each declaration's signature and first doc line, members indented. A 1,000-line file in 60 lines. | same as scan, rendered |
| `cxy ai members <Type> [--from file]` | Every member of a type, inherited ones marked, generics as written; an unknown name gets "did you mean" from the same list. | signatures, class bases |
| `cxy ai at <file:line:col>` | What is under the cursor: kind, type, signature, doc, where it is defined. | `hoverAt`, `gotoDefinition` |
| `cxy ai check <files…>` | Diagnostics for agents (§5). | `fileDiagnostics`, codes |
| `cxy ai examples <symbol> [--in dirs] [--limit 3]` | Real call sites, 3 lines each, from the stdlib, its tests and given folders. A working call beats a signature. | `findReferences` |
| `cxy ai refs <symbol> [--in dirs]` | Every use, one line each, for the impact of a change. | `findReferences` |
| `cxy ai explain <code>` | What a diagnostic code means, the usual cause, a wrong and a right example. | a table beside the diagnostics |
| `cxy ai guide [topic]` | The language rules agents get wrong (§6), short, versioned with the compiler. With no topic: the list. | `docs/ai-guide.yaml`, embedded |
| `cxy ai packages [--json] [--meta]` | Lists the project's installed dependencies (including dev) with symlink-resolved roots; with `--meta`, emits the project itself first and includes each package's `Cxyfile.yaml` `metadata:` section. | `Cxyfile.yaml`, `Cxyfile.lock`, `realpath` |
| `cxy ai serve` / `cxy ai mcp` | All of the above over stdio with a warm engine, as JSON-RPC or as an MCP server, so repeated calls skip parsing the stdlib again. | the query engine's memoization |

Common flags: `--stdlib <dir>` (default: the installed stdlib, so answers match what projects
compile against), `--packages <dir>` (default: `CXY_PACKAGES_DIR` or `.cxy/packages`), `--json`, `--max-lines`.

### What an agent sees (illustrative)

```
$ cxy ai members strview
strview  (builtin, no import)
  const func endswith(suffix: This): bool
  const func startswith(suffix: This): bool
  const func substr(start: u64, count: i64 = -1): strview
  …
$ cxy ai members strview --name endsWith
no member endsWith on strview; did you mean endswith(suffix: This): bool
```

---

## 4. Symbol records (format v1)

The contract between scanners and indexes. It is language-neutral on purpose: migent's index reads
these records from `cxy ai scan`, from a Rust or TypeScript producer (SCIP translated), from ctags or
from a markdown splitter, and never needs to know which.

JSON Lines on stdout. A `file` record, then that file's `symbol` records:

```json
{"t":"file","v":1,"language":"cxy","source":"stdlib","path":"stdlib/path.cxy","hash":"sha256:…"}
{"t":"symbol","key":"cxy:stdlib/path.cxy#ls","kind":"Function","name":"ls","container":null,
 "signature":"pub func ls(path: PathLike, …): !void","returns":"!void","doc":"…","import":"import { ls } from \"stdlib/path.cxy\"",
 "visibility":"public","lines":[317,340]}
{"t":"symbol","key":"cxy:builtin#strview.endswith","kind":"Method","name":"endswith","container":"strview",
 "signature":"const func endswith(suffix: strview): bool","returns":"bool","doc":null,"import":null,"visibility":"public","lines":[672,676]}
```

| Field | Meaning |
|---|---|
| `t` | `file` or `symbol` |
| `v` | format version, on `file` records |
| `language`, `source` | the producer's language; the source name given with `--source` |
| `path` | the path an import uses, or `builtin` |
| `hash` | the file's content hash; an index skips unchanged files |
| `key` | unique and stable across scans: `<language>:<path>#<name>` or `<language>:<path>#<Container>.<name>` for non-overloaded declarations. When multiple declarations in a file share the same base key (overloaded functions, methods, constructors, or operators), each is disambiguated by its normalized parameter types `(<T1>,<T2>,...)` with `This` resolved (e.g. `cxy:stdlib/sysinfo.cxy#snapshot()` vs `cxy:stdlib/sysinfo.cxy#snapshot(&CpuSampler)`), appending ` const` when const/non-const methods have identical parameter types (e.g. `cxy:builtin#Bytes.data()` vs `cxy:builtin#Bytes.data() const`), then generic params / `:module` / `#N` if still colliding. Notes and enrichment hang off it. |
| `kind` | an LSP SymbolKind name (`Module`, `Class`, `Struct`, `Interface`, `Enum`, `EnumMember`, `Function`, `Method`, `Field`, `Variable`, `Constant`, `TypeParameter`, …), plus `TypeAlias`, `Operator`, `Macro` and `Section` (markdown) |
| `name`, `container` | the declaration's name; the type it belongs to, or null |
| `signature` | the declaration as written, up to its body, on one line (with `This` resolved and inferred return types appended) |
| `returns` | resolved return type for functions/methods/operators (with `This` resolved), or null |
| `doc` | the comment block right above it (`//` or `///`), or null |
| `import` | the line an agent writes to use it, or null when none is needed |
| `visibility` | `public`, `module` (non-`pub` declarations in `--source project`, emitted with `import: null`), or `internal` for `__`-prefixed compiler internals; non-`pub` declarations are omitted for `--source stdlib` and `--source package`, and private (`-`, `@private`, `_member`) declarations are never emitted |
| `lines` | first and last line, 1-based |

Optional fields may be null: a ctags producer has no `doc` or `import`, and lookups still work.

### Project & package file discovery

- **Directory filtering (all scans):** recursive directory scans never follow symlinked subdirectories and always skip every hidden/dot directory (any path part starting with `.`, covering `.cxy/`, `.git/`, `.migent/`, `.cache/`, etc.), `node_modules/`, `build/`, build/output directories configured in `Cxyfile.yaml` (`scripts.env.BUILD_DIR`, `build.output`/`builds.*.output` parent directories, `plugins-dir`), and test-only files (`*.spec.cxy`, `*.test.cxy`, `*_spec.cxy`, `*_test.cxy`, `spec.cxy`).
- **Project scans (`--source project`):** additionally skip `--packages` (default `.cxy/packages`) and the directory named by `CXY_PACKAGES_DIR` when set in the environment (whether absolute or relative to the project root, even if non-hidden), and never strip the packages prefix from emitted paths, so installed dependencies are never walked or mixed into project records.

### Package scanning (`--source package`)

When scanning a package (`--source package`, or files under `--packages`), `cxy ai scan` writes records as the package's users see it:

- The package name is read from the enclosing `Cxyfile.yaml` (or overridden with `--package <name>`).
- **API-only discovery:** when scanning a package root directory containing `index.cxy` with `export` statements or `pub` declarations, `cxy ai scan` follows `index.cxy`'s local `export ... from` graph transitively and emits only the package's exported symbols (and all of their public members). When no `index.cxy` exports exist (e.g. scanning a subdirectory or a package without `index.cxy`), directory walking skips non-API folders (`examples/`, `example/`, `tests/`, `test/`, `test-*`, `test_*`, `fixtures/`, `fixture/`, `bench/`, `benches/`, `benchmarks/`).
- File paths and symbol keys are namespaced with `@<package>/` so two packages with the same relative path (e.g. `src/path-field.cxy`) never collide:
  - `path`: `"@ui-kit/src/path-field.cxy"`
  - `key`: `"cxy:@ui-kit/src/path-field.cxy#PathField"`
- Import lines import from the package root: `"import { PathField } from \"@ui-kit\""`.
- `--source project` and `--source stdlib` keep file-relative paths, keys, and import lines unchanged.

### `cxy ai packages` records

`cxy ai packages --json` emits one JSON object per line for each installed dependency (including `dev-dependencies` and lockfile entries), with `root` resolved through symlinks:

```json
{"name":"cxy-core","version":"0.1.0","root":"/abs/path/to/cxy-core","dev":false}
```

Dependencies that are not installed are skipped with a warning on stderr (exit 0).

With `--meta`, `cxy ai packages --json --meta` emits the project itself first followed by each dependency, attaching each package's free-form `metadata:` section from its `Cxyfile.yaml` (omitted when absent):

```yaml
metadata:
  ai:
    languages:
      js: [ js ]
      cxy: [ src, index.cxy ]
```

```json
{"name":"my-app","version":"0.1.0","root":"/abs/path/to/my-app","dev":false,"metadata":{"ai":{"languages":{"js":["js"],"cxy":["src","index.cxy"]}}}}
{"name":"cxy-core","version":"0.1.0","root":"/abs/path/to/cxy-core","dev":false}
```

`cxy` does not interpret `metadata:`; it is preserved as-is by `formatCxyfile` (e.g. during `cxy package add`). When `--meta` is passed, any dependency that is not installed is a hard error (`run cxy package install`) and exits 1.

---

## 5. `cxy ai check`: diagnostics for agents

```
src/meeting.cxy:124:14 E0412 no member `endsWith` on `strview`; did you mean `endswith`
    if name.endsWith(".md") {
            ^^^^^^^^
src/docs.cxy:88:9 E0207 `range` is a keyword and cannot be a name; rename it (e.g. `span`)
2 errors. `cxy ai explain E0412` for more.
```

- One block per error: location, code, a message that names the fix when the compiler knows it,
  the source line and a caret. No colour, no notes repeated across errors.
- **Cascades are cut.** After the first error in a function body, later errors in that body are
  dropped unless they are independent; the count says how many were dropped.
- **Never a C error.** A failure in the generated C is a compiler bug; if one happens, `check` maps
  it back to the Cxy line it came from and says "internal: generated C failed here", once.
- Exit code 0 when clean, 1 with errors; `--json` gives the same as records.

---

## 6. Traps to turn into diagnostics

Each of these cost an agent (or us) at least one compile round in migent's sessions. Each should
become a clear diagnostic with a code, an `explain` entry and a `guide` line.

| Trap | Today | Should say |
|---|---|---|
| A C keyword as a name (`var long = …`) | the generated C fails: `'long type-name' is invalid` | mangle C keywords in codegen, so it just works |
| A Cxy keyword as a name (`range`, `unsafe`, `from`, `delete`, `new`) | a parse error far from the cause | "`range` is a keyword and cannot be a name" |
| A wrong-case member (`endsWith`, `startsWith`) | "no member" | "did you mean `endswith`" (nearest names from `members`) |
| A view of a temporary (`f(x.s())` where `x` is a returned `String`; looping over a returned vector) | compiles; reads freed memory | a warning: "view outlives the temporary it points into; bind it to a `var` first" |
| Assigning over the string a view points into (`a = String(view)` where `view` views `a`) | compiles; the value becomes garbage | a warning on the assignment |
| `catch { continue }` | "catch block must yield a default value" | add: "use `catch discard`, or `yield` a value" |
| `x == null` on an optional | depends on the type | a hint: "test an optional with `if x` / `!x`" |
| `*p` on a `&String` parameter | a type error | "a `&T` parameter is used without `*`" |
| Assigning through a `&i64` parameter (`*first = …`) | a type error | the rule, and "return a struct instead" |
| `f"""…"""` | a lexer error | "multi-line f-strings are not supported; build the string with `<<`" |

`docs/ai-guide.yaml` holds these as structured language cards (keywords, intents, rules, examples,
pitfalls), embedded in the binary for `cxy ai guide`.

---

## 6b. `CXY_AI=1` CLI Output Mode

Setting `CXY_AI=1` in the environment switches `cxy` (both Stage 0 and `cxy-cxy`) to compact, agent-friendly output and implies `NO_COLOR`:

- **No noise:** no ANSI color codes, spinners, progress bars, stage step lines, memory/duration stats, or banners.
- **Build (`cxy build`, `cxy package build`):**
  - Emits diagnostics with errors first, formatted as `file:line:col: error: message` followed by the source line and caret, capped at 10 errors (`and N more`).
  - Ends with one line: `build: ok` or `build: failed (N errors)`.
  - If the generated C fails to compile, emits `internal: generated C did not compile` and the first C error line only (without the `clang`/`cc` command line).
- **Tests (`cxy test`, `cxy package test`):**
  - Silent for running and passing tests. For each failure prints `FAIL <name> (<file>:<line>)`, the assertion/message, and any captured output (capped).
  - Ends with one line: `tests: P passed, F failed`.
- **Package install (`cxy package install`):** silent on success; one-line failure reason on error.
- Exit codes are unchanged. Additionally, even without `CXY_AI`, color is emitted only when stdout is a TTY and `NO_COLOR` is unset (including piped `cxy package build` / `cxy package test` child processes).

---

## 7. How migent uses it

- **Index:** migent runs `cxy ai scan` over the stdlib (`--builtins`), the kits and the project,
  stores the records with any other language's, and gives coders `lookup`, `members`, `show` and
  `note` over that index. Notes (what an agent learned about a symbol) are keyed by `key`.
- **Live tools:** coders also get `outline`, `at`, `examples` and `check` directly, through
  `cxy ai serve` kept warm per task.
- **Guide:** the coder's system prompt carries `cxy ai guide` instead of a hand-kept TRAINING.md.
- Recurring notes in migent are the input for new rows in §6.

---

## 8. Phases

| Phase | Builds | Done when |
|---|---|---|
| **A1 scan** | `cxy ai` command group, `scan` with §4 records, `--builtins`, `--stdlib` | every stdlib module's names match stage0's `--dump-ast=JSON`; `strview.endswith` is emitted; a full stdlib scan takes seconds |
| **A2 outline, members** | both commands, near-miss suggestions | `members strview --name endsWith` suggests `endswith`; inherited members marked |
| **A3 check** | §5: compact output, cut cascades, codes on every diagnostic | the §6 examples each produce one block; output matches a golden file |
| **A4 traps** | the §6 diagnostics and warnings, C keyword mangling, `explain`, `guide` | each §6 row has a test that compiles the wrong example and checks the message |
| **A5 at, examples, refs** | the three lookups | answers on the stdlib and a kit in golden tests |
| **A6 serve / mcp** | stdio server, warm engine | a second `members` call on the same session skips reparsing the stdlib |

A1 unblocks migent's index; A3 and A4 cut compile rounds; A6 matters once agents make many calls.

---

## 9. Open questions

1. **Which binary ships `cxy ai`** while projects still build with stage0? Recommendation: cxy-cxy's
   binary (`cxyc ai …`, see design.md §11 Q1) with `--stdlib` pointing at the installed stdlib.
2. **Where the record format lives.** Recommendation: here (§4) as v1, since cxy is the first
   producer; other producers copy it.
3. **Cxy doc comments.** Most stdlib comments are `//`, only 28 are `///`. Should `///` become the
   doc comment convention (and the stdlib move to it), or does any comment block directly above a
   declaration count? Recommendation: any block directly above, until the stdlib adopts `///`.
4. **Codes.** Diagnostics have a `code` field; how many are filled today decides how much of A3 is
   new work.
