# cxy-cxy: Self-Hosted Cxy Compiler (IDE-first platform)

Status: P1–P8 core implemented with byte-for-byte Stage 2 == Stage 3 fixpoint (59/59 tests passing). Remaining stage-0 parity gaps and platform items are tracked in [stage0-parity.md](./stage0-parity.md).

A Cxy compiler written in Cxy, designed from day one as a **platform**: one engine shared by
`cxy build`, the language server and any other tool (formatter, linter, docs, bindings
generator), in the spirit of Roslyn (C#) and rust-analyzer.

Related: `cxy/docs/stage/ide-engine.md` (C-front-end IDE engine, paused) and
`cxy/docs/stage/long-lived-compiler.md` (lessons from driving the batch compiler).

---

## 1. Decisions

| # | Decision |
|---|---|
| D1 | **Self-hosting target.** cxy-cxy replaces the C compiler once it reaches the bootstrap fixpoint (§8). |
| D2 | **IDE-first.** Lossless syntax, error-tolerant parsing, incremental queries, cancellation. Batch compiles are "run every query once". |
| D3 | **Emit C.** The backend generates C compiled by the system `cc`. No LLVM/clang linked. LLVM (via its C API) may come later as an option. |
| D4 | **Lightweight C front end** (preprocessor + declaration parser) replaces libclang for C imports. libclang's C API is a temporary stand-in (P6). |
| D5 | **Cxy-native extensibility.** No C plugin ABI. Tools and analyzers are written in Cxy against the public API (§6). Existing C plugins (`jsonrpc`, `regex`) are ported. |
| D6 | **Bootstrap subset.** cxy-cxy is written in a frozen subset of the language (§7) so language evolution does not break the compiler. |
| D7 | **Stage 0 stays.** The C compiler (`cxy`) builds cxy-cxy until the fixpoint, and remains the reference for differential tests. |

---

## 2. Lessons carried over

From `feat/long-lived-compiler` and the C compiler's design:

1. **No AST mutation.** The C compiler rewrites nodes in place (`resolvesTo`, types on nodes,
   generic clones, comptime rewrites). Here, syntax trees are immutable; semantic results live in
   separate tables keyed by IDs.
2. **IDs, not pointers, across results.** Definitions, files and types are referred to by IDs
   from interners, so results can be recomputed and dropped independently.
3. **Generics by substitution.** Type checking never clones a generic's body. Instantiation
   happens at lowering (monomorphization), per backend request.
4. **One interner per process** for names and one for types; nothing compares strings by
   pointer across interners.
5. **No hidden global state.** Everything a query reads is an input or another query.
6. **Imports are data.** Parsing never triggers compilation of another file.
7. **Opening a file never creates work** beyond what queries on that file need.

---

## 3. Architecture

```
  +---------------------------------------------------------------------------------+
  |  Tools:  cxy (build/run/test)  |  cxy-lsp  |  fmt  |  lint  |  doc  |  bindgen  |
  +---------------------------------------------------------------------------------+
  |  Public API (§6)                                                                |
  |    Syntax API      lossless trees, typed AST views, visitors, rewriters         |
  |    Semantic API    symbols, types, `whatIsAt(file, offset)`, references         |
  |    Workspace API   Cxyfile projects, documents, edits, config                   |
  |    Analyzer API    diagnostics + code fixes, written in Cxy                     |
  +---------------------------------------------------------------------------------+
  |  Engine                                                                         |
  |    Query core      inputs, memoized queries, revisions, early cutoff, cancel    |
  |    Queries         parse -> items -> scopes -> signatures -> bodies -> comptime |
  |    Interners       names, definitions, types (IDs)                              |
  +---------------------------------------------------------------------------------+
  |  Front ends:   Cxy (lossless, error tolerant)   |   C headers (pp + decls)      |
  +---------------------------------------------------------------------------------+
  |  Back end:     lowering (mono) -> memory analysis -> C emitter -> system cc     |
  +---------------------------------------------------------------------------------+
  |  Base:   arenas, interners, text/line index, diagnostics, file system/VFS       |
  +---------------------------------------------------------------------------------+
```

### 3.1 Query pipeline

```
  inputs                     derived (memoized)                               consumers
  ------                     ------------------                               ---------
  fileText(F) ----------> parse(F) --------> items(F) ------> scope(M) -----> hover, completion
  config     ----+                               |                 |          definition
  Cxyfile    ----+---> projectGraph              v                 v          references
                                            exports(M) <--- signatures(M)
                                                                   |
                                                                   v
                                                             bodies(fn) ----> diagnostics(F)
                                                                   |
                                                                   v
                                                         comptimeEval(expr)
                                                                   |
  build only:                                                      v
                                          lower(mono item) -> memory(fn) -> emitC(unit) -> cc
```

- `items(F)` ignores positions and bodies; a body edit leaves its hash unchanged, so other
  modules do no work (early cutoff).
- `bodies(fn)` is per function, so hover in one function never type-checks the rest of the file.
- Durability: stdlib and package files are high-durability inputs (rarely change, skipped when
  validating after an edit).

### 3.2 Threads
v1: one engine thread processes changes and requests in order; a change bumps the revision and
cancels the running request (`ContentModified`). Later: requests in parallel on snapshots.

---

## 4. Syntax: lossless, error-tolerant

Modelled on rust-analyzer's rowan / Roslyn red-green trees.

```
  source:   "func add(a: i32) => a + 1\n"

  tokens (with trivia kept):
    [func][ws][add][(][a][:][ws][i32][)][ws][=>][ws][a][ws][+][ws][1][newline]

  parser events (no tree yet):
    Start(FuncDecl) Token Token Token Start(ParamList) ... Finish Error("...")? ... Finish

  green tree (immutable, shareable, no positions, no parents):
    FuncDecl(len 26)
      +-- Token(func) Token(ws) Name(add) ParamList(...) Token(ws) Token(=>) Expr(...)

  red view (computed on demand): (green node, parent, absolute offset)
    -> parent(), children(), textRange(), tokenAt(offset)

  typed AST views over red nodes (generated from a grammar file):
    FuncDecl.name()  FuncDecl.params()  FuncDecl.body()  ...  (all optional: tree may be broken)
```

Implementation note (P1): the tree is stored as a **flat, immutable preorder array** of nodes
and tokens per file (`src/syntax/tree.cxy`: kind, parent, subtree end, byte range), the layout
Carbon and Zig use. It gives the same API as a red tree (parent, children, siblings, token at
offset) with no per-node allocation or refcounting. Green-node sharing only matters for
incremental reparsing; reparsing a whole file is cheap (~1 MB of stdlib in ~80 ms), so it is
deferred until profiling says otherwise, behind the same API.

Properties:
- **Lossless:** `text(tree) == source` for every input, including invalid input. Formatters and
  refactorings work on the same tree.
- **Error tolerant:** the parser never aborts. Missing pieces become empty or `Error` nodes;
  `obj.` at end of line is a `MemberExpr` with a missing name, so completion works mid-typing.
- **Grammar file** (`src/syntax/cxy.ungram`, ungrammar style) generates node kinds and typed views,
  so the API stays in sync with the parser.
- **Incremental reparsing** (later): reparse only the innermost `{ ... }` block containing an edit.

---

## 5. Semantics

### 5.1 IDs and interning
```
  FileId     -> file in the VFS
  ModuleId   -> (FileId) of a `module` file, or a program root
  DefId      -> (ModuleId, item path)        stable across body edits
  TypeId     -> interned type structure      Pointer(TypeId), Struct(DefId, args), ...
  Name       -> interned identifier
```
Nominal types are identified by `DefId`, so two modules importing `Item` see the same `TypeId`
by construction; no "two pointers for one type" problem.

### 5.2 Name resolution
Per module scope built from `items(F)` + `exports` of imports. Imports are resolved by a pure
`resolveImport(file, spec)` (stdlib dir, packages dir, relative paths, `@pkg`).

### 5.3 Type checking
- `signatures(M)`: struct/class/enum/interface layouts, function signatures, constants.
- `bodies(fn)`: per-function inference and checking, producing a side table
  `ExprId -> TypeId`, `ExprId -> resolution`. The syntax tree is never modified.
- Generics: checked once against their bounds; uses are checked by substitution. No body clones.

### 5.4 Comptime and macros
The hardest part, and the largest semantic difference from the C compiler, which evaluates
comptime by rewriting the AST.
- Comptime is evaluated by an **interpreter over checked bodies** (`comptimeEval(expr)`),
  memoized like any query.
- Comptime that generates declarations (`#for` over members, `#if` on types) produces
  **expansions**: new syntax trees attached to the expansion site by ID (rust-analyzer's macro
  expansion model), not in-place rewrites.
- `macro` declarations expand to syntax trees the same way.

### 5.5 C imports
```
  import "stdio.h" as stdio
        |
        v
  cHeader(header, config)                        high durability, cached per (header, defines)
    preprocessor:  #include, #if, defined, __has_include/__has_feature/__has_attribute,
                   object- and function-like macros
    decl parser:   functions, structs/unions (bitfields, packed), enums, typedefs,
                   simple constant macros; skips function bodies and attributes
        |
        v
  C items -> same DefId/TypeId tables as Cxy items
```
Layouts are not computed: the C emitter lets the system `cc` lay out C types (same as today's C
backend). Validation: compare declarations against libclang for every header the stdlib imports.

### 5.6 Back end
`lower` monomorphizes reachable items into an IR (port of the C compiler's IR design and memory
analysis: `cxy/docs/stage/ir-migration-design.md`, `memory-*.md`), then the C emitter writes one
translation unit per module, compiled by the system `cc`.

---

## 6. Public API and extensibility

```
  analyzer package (Cxy)                         engine
  ----------------------                         ------
  pub func register(r: &AnalyzerRegistry) {
      r.onNode(SyntaxKind.CallExpr, checkCall)  --> runs during diagnostics(F) for open files
  }                                                and during `cxy build --lint`
  func checkCall(ctx: &AnalyzerContext, node: CallExpr) {
      if (...) ctx.report(node.range(), "...", fix)
  }
```
- Analyzers and tools are Cxy packages depending on the cxy-cxy API package.
- Loading: tools link analyzers statically (simple, v1); dynamic loading of analyzer packages
  built as shared libraries comes later.
- Today's parse-time plugin uses (`regex` literal compilation, `jsonrpc` method generation) are
  re-expressed as **syntax expanders** (§5.4) registered through the same API.

---

## 7. Bootstrap subset

cxy-cxy is written only in features that are stable and well tested in the C compiler:

- **Used:** modules/imports, structs, classes, enums, tagged unions, match, closures, generics on
  types and functions, `Vector`/`HashMap`/`String`, optionals, exceptions (`raise`/`catch`),
  `defer`, slices, `Ptr`/`^T` pointers for arenas.
- **Avoided until self-hosted:** compile-time reflection over members (`#for` on struct members),
  user macros, plugins, coroutines/async, C imports beyond libc/POSIX basics.
- A short style guide (`docs/bootstrap-subset.md`) lists the exact rules once P1 has tested them.

Every compiler bug hit while writing cxy-cxy is logged in `docs/stage0-bugs.md` and fixed in the C
compiler; this is an explicit goal of the project.

---

## 8. Bootstrapping

```
  stage0   cxy (C, existing)        --build-->  stage1  cxy-cxy binary
  stage1   compiles cxy-cxy sources --build-->  stage2
  stage2   compiles cxy-cxy sources --build-->  stage3

  fixpoint:  C emitted by stage2  ==  C emitted by stage3      (byte for byte)

  then:      ship stage3's emitted C as the bootstrap seed:
             cc seed/*.c -o cxy  ->  builds everything else; stage0 retired
```

Until the fixpoint, cxy-cxy features (syntax, IDE) ship as tools built by stage0.

---

## 9. Phases

```
  P1 Syntax ---> P2 Query core + names ---> P3 Types ---> P4 Comptime/macros
     |                                                         |
     +--> cxy-lsp syntax features                              v
                                  P6 C front end <-------- P5 IDE (semantic)
                                        |
                                        v
                                  P7 Lowering + memory + C emit ---> P8 Fixpoint
```

| Phase | Scope | Done when |
|---|---|---|
| **P1 Syntax** | Base (arena, interner, text/line index, diagnostics), lexer, event parser, green/red trees, grammar-generated typed views | §9.1 criteria |
| P2 Query core + names | Inputs, memoization, revisions, early cutoff, cancellation; `items`, `resolveImport`, `scope` | go-to-definition across stdlib modules |
| P3 Types | Interners, `signatures`, `bodies`, generics by substitution | same type diagnostics as stage0 on `tests/lang` |
| P4 Comptime/macros | Interpreter, expansions | stdlib type-checks with zero errors |
| P5 IDE | `cxy-lsp` on the engine: hover, definition, completion, references, diagnostics | replaces the C-based server |
| P6 C front end | Preprocessor + decl parser; libclang C API as stand-in until ready | same declarations as libclang for stdlib headers |
| P7 Back end | Lowering, memory analysis, C emitter | `tests/lang` programs run with same output as stage0 |
| P8 Fixpoint | Build itself; seed C | stage2 == stage3 |

### 9.1 P1 in detail
Modules (`src/`):
```
  src/base/      arena.cxy  interner.cxy  text.cxy (TextRange, LineIndex)  diagnostics.cxy
  src/syntax/    kinds.cxy  lexer.cxy  parser/*.cxy  events.cxy  green.cxy  red.cxy
                 ast.cxy (generated)  cxy.ungram
  tools/         dump-syntax: prints the tree for a file (debugging and snapshots)
```
Done when:
1. **Lossless:** `text(parse(f)) == f` for all ~33k lines of the stdlib, `tests/lang`, and
   randomly truncated prefixes of those files (simulated typing).
2. **Agreement:** zero syntax errors on every file stage0 accepts; same token stream as the C
   lexer (token kinds and ranges), compared via a stage0 token dump.
3. **Tolerance:** never crashes or loops on truncated/garbled input; every error has a range.
4. **Speed:** within 3x of the C lexer+parser on the whole stdlib.
5. **Report:** stage0 bugs found are logged in `docs/stage0-bugs.md`.

---

## 10. Testing strategy

- **Snapshot tests** per phase (`tests/syntax/*.cxy` -> expected tree dump).
- **Differential tests** against stage0 at every phase: tokens (P1), resolutions (P2), types (P3),
  program output (P7).
- **Typing simulation:** every prefix of selected files is parsed and queried (catches the class of
  crashes the old LSP had).
- **Fixpoint check** in CI once P8 is reached.

---

## 11. Open questions

1. Binary names during bootstrap: build cxy-cxy as `cxyc` (and `cxy-lsp`) until the switch, then
   rename to `cxy`?
2. Does stage0 expose a token/AST dump usable for differential tests (`cxy dev --dump-ast JSON`
   covers trees; tokens may need a small `--dump-tokens` addition)?
3. Should `feat/ide-engine`'s `cxy-lsp` scaffold (args, transport, shared options) move here as the
   starting point of P5, or stay with the C compiler until P5?
