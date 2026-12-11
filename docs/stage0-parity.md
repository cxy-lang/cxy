# Stage 0 Parity & Feature Checklist

Tracks every feature and architectural gap between the stage-0 C compiler (`/Users/dc/projects/mono-cxy/cxy`) and `cxy-cxy`, ordered by implementation priority.

**Baseline:** P1–P8 core pipeline complete, `stage2 == stage3` byte-for-byte fixpoint (`201,850` lines of C, `0` bytes diff), `59 / 59` package tests passing.

---

## Feature-by-Feature Parity Checklist

### Phase 1 — Console Logging & Diagnostics
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 1.1 | Colored severity headers (`error:`, `warning:`, `note:`) + `--no-color` / TTY detection | [x] | [x] | `src/driver/log.cxy` (`ConsoleLogger`, `isColorSupported`) |
| 1.2 | Multi-line source snippet rendering (`in file:row:col (to ...)`, line numbers, `^^^` carets, attached notes) | [x] | [x] | `ConsoleLogger.formatDiagnostic` + `LineIndex.lineRange` |
| 1.3 | Warning & error controls (`--max-errors`, `--no-warnings`, `--warnings`, `--warnings-all`, `--warning-as-error`) | [x] | [x] | Enforced in `ConsoleLogger.emitDiagnostics` |
| 1.4 | Stage progress logging (`\r` in-place `Parsing ...`, `* TypeCheck ...`, `--no-progress`) | [x] | [x] | `ConsoleLogger.beginStage` / `status` |
| 1.5 | Compilation summary (`✓ Compilation success` / `✘ Compilation failure`) & `--dump-stats` (memory + duration + `FULL` table) | [x] | [x] | `ConsoleLogger.printSummary`, `--clean-ast` on `dev` |

### Phase 2 — Format Strings (`f"..."`)
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 2.1 | Compile-time fold adjacent constant `f"..."` parts into single `strview` shifts (`String` type preserved) | [x] | [x] | `tryFoldConstFStringPart` + `flushConstFStringChunk` in `src/ir/lower-fstr.cxy` |
| 2.2 | Desugar `f"a {x} b"` into `String()` + `<<` (`OutputStream.<<[U]`) instead of `snprintf` | [x] | [x] | Replaced hand-rolled `snprintf` formatting in `src/ir/lower-fstr.cxy` |
| 2.3 | Borrowed receiver lifetime for `f"...".s()` / `f"...".view()` (builder stays alive through call) | [x] | [x] | `isBorrowedFStringReceiver` in `src/ir/lower-fstr.cxy` |
| 2.4 | Uniform formatting for `Fmt`, `Style`, `Repeat`, optionals, structs, tuples, slices, unions, `op__str` | [x] | [x] | All route through `OutputStream.<<[U]` (unions complete in 3.5) |

### Phase 3 — Variadic Args, Comptime & Macros
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 3.1 | Variadic `...args: auto` generic parameter packs & per-call-site instantiation | [x] | [ ] | Needed to lower `builtins.cxy:println` |
| 3.2 | `#for (const x: args)` over variadic packs + `#{x}` parameter forwarding | [x] | [ ] | Needed for `println(...args: auto)` and `alloc[T](...args)` |
| 3.3 | Route `println` & `print` through `builtins.cxy` (delete `lowerPrintCall` specialization) | [x] | [ ] | Removes `printf` shortcut in `src/ir/lower-call.cxy` & `lower-fstr.cxy` |
| 3.4 | `#for` / `#if` inside `switch` (`U.#{mk_ident!(V.name)}`) | [x] | [x] | Done in `src/ir/lower-stmt.cxy` |
| 3.5 | `#for` / `#if` inside `match` (unions: `case #{typeat!(U, i)} as y => ...`) | [x] | [ ] | Required by `OutputStream.<<` and `hash` for unions |
| 3.6 | Mutable `#const` updates (`#{first = false}`) & `#while` (`ComptimeWhile`) | [x] | [ ] | `updateCtVar` done for `#{first = false}`; `ComptimeWhile` still missing in `sema`/`ir` |
| 3.7 | `SpreadExpr` (`...args` / `...&&args`), `XformExpr`/`XformType`, `SymbolExpr` (`:name`), `MacroSdlStmt` | [x] | [ ] | Parsed in `grammar.cxy`, missing in `ir/` (`SymbolExpr`/`MacroSdlStmt` missing in `sema/` too) |
| 3.8 | Comptime intrinsics: `typeat!`, `has_member!` (signature match), `require!`, `error!`, `warn!`, `info!`, `DefinedExpr` | [x] | [ ] | Partial `has_member!` exists; `typeat!`/`require!`/`error!` missing |
| 3.9 | Low-level intrinsics: `mk_bc!`, `init_defaults!`, `zero!`, `ptreq!`, `offsetof!`, `alignof!`, `typeof!` | [x] | [ ] | `typeof!`/`sizeof!`/`alloca!` partial; rest missing |
| 3.10 | Location intrinsics: `line!`, `file!`, `column!`, `func!`, accurate `assert!` line/col | [x] | [ ] | `assert!` currently hardcodes line `1`, col `1` |
| 3.11 | Full `macro` declarations (variadic `...ARGS`, decl/stmt/expr expansion, hygiene) | [x] | [ ] | Only basic expr/`BlockStmt` macros in `lower-macro.cxy` |
| 3.12 | Builtin `OutputStream.<<[U]` & `hash[T]` complete for all types (structs, tuples, unions, slices, `i128`/`u128`, `wchar`) | [x] | [ ] | Unblocks deleting `lower-fstr.cxy` entirely |

### Phase 4 — `cxy test` Command & Test Harness
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 4.1 | `__CXY_TEST__` comptime define when running `cxy test` | [x] | [ ] | Enables `ok!`, `TestFailed`, `runTests` in `builtins.cxy` |
| 4.2 | `test "..." { ... }` lowering + `@setup` / `@cleanup` fixture tags (`0x1` / `0x2`) | [x] | [ ] | `shake.c:shakeTestDecl` + `buildTestsVariable` |
| 4.3 | `allTestCases` synthesis & test-mode C `main()` calling `builtins.runTests` | [x] | [ ] | `generate.c:2263-2301` |
| 4.4 | `src/driver/commands/test.cxy` (`cxy test <file>`) + run all 59 `cxy-cxy` tests with self-hosted `cxy` | [x] | [ ] | Milestone: `cxy-cxy` runs its own test suite |

### Phase 5 — Zero-`#include` C Codegen & C-Import Parity
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 5.1 | Preserve C `#define` & unnamed-enum constant values on `VarSig` and lower as IR literals | [x] | [ ] | Eliminates reliance on C headers for constants (`O_RDONLY`, `AE_READABLE`, etc.) |
| 5.2 | Preserve C named enum option values on `EnumOptionSig` and emit `typedef` + `#define`s | [x] | [ ] | Eliminates `enum X` C-header dependency |
| 5.3 | Propagate `isUnion`, `isPacked`, `align`, `bitWidth`, nested anonymous structs/unions through `cimport` → `IrTypeData` | [x] | [ ] | Stop flattening anonymous unions into structs |
| 5.4 | Emit all reachable C-imported structs/unions in type graph (0-field opaque externs as forward decls) | [x] | [ ] | Remove `if !isExtern` skip in `lowerNominalType` & `if d.isExtern` skip in `c.cxy` |
| 5.5 | Emit `extern` prototypes for all reachable C functions & globals (skip only `@hint` / `prologue.h`) | [x] | [ ] | Remove `!cHeader.empty()` skip in `c.cxy` |
| 5.6 | Lower `errno!` without `#include <errno.h>` (`(*__error())` / `(*__errno_location())`) | [x] | [ ] | Currently injects `#include <errno.h>` in `lower-macro.cxy` |
| 5.7 | `@cDefine` / `@cInclude` / `@cSources` (`CCodeDecl`) handling | [x] | [ ] | Parsed in `grammar.cxy`, not yet handled in `sema/` or `ir/` |
| 5.8 | Delete all `#include` emission, `_mod.cHeaders`, and `emitCHeaderRuntimeShim` from `src/codegen/c.cxy` | [x] | [ ] | Preamble emits only embedded `prologue.h` + `mm.h` |

### Phase 6 — Language, Sema & `tests/lang` Differential Parity
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 6.1 | `for` loop desugaring via `..` (`op__range`) & `iterator` protocol (`IteratorExpr` / `YieldStmt`) | [x] | [ ] | `shake.c:shakeForStmt`, `shakeIteratorExpr`; `IteratorExpr`/`YieldStmt` parsed only |
| 6.2 | `ConstCheck` pass (`const` methods, mutating `const` bindings/refs) | [x] | [ ] | Dedicated stage in stage 0 |
| 6.3 | `exception` decls + stack-trace `push` injection on `raise` | [x] | [ ] | `shake.c:shakeExceptionDecl`, `exceptionTrace` |
| 6.4 | Auto-generated struct/class builtins (`==`, `!=`, `str`, `hash`, `copy`, `destructor`) | [x] | [ ] | `shake.c:createClassOrStructBuiltins` |
| 6.5 | Coroutines & async: `async { ... }` (`AsyncExpr`), `@async call(...)` (`AsyncTaskExpr`), `launch` (`LaunchExpr`), `async func` task wrappers | [x] | [ ] | Parsed in `grammar.cxy`, not yet checked/lowered in `sema/` or `ir/` (`shake.c:shakeFuncDecl`, `takeTaskWrappers`) |
| 6.6 | `TopLevelBlock` (`{ ... }` module init) & `ModulePathExpr` (`module.x`) | [x] | [ ] | Parsed in `grammar.cxy`, not yet checked/lowered in `sema/` or `ir/` |
| 6.7 | Full `i128` / `u128` (`sputi128`/`sputu128`) & `wchar` UTF-8 support | [x] | [ ] | Needed by `builtins.cxy` |
| 6.8 | Attributes: `@nocopy`, `@thread`, `@align(N)`, `@inline`, `@used`, `@unused`, `@deprecated`, `@pure`, `@transient`, `@hint`, `@naked`, `@noreturn`, `@returns_twice`, `@moduleInit`/`@moduleFini` | [x] | [ ] | `@volatile`, `@register`, `@packed`, `@__cc`, `@str`, `@alias` done |
| 6.9 | `Weak[T]` / `Ptr[T]` / full interface vtables & union `match` exhaustiveness | [x] | [ ] | Basic interfaces & unions work |
| 6.10 | Differential test runner across `../cxy/tests/lang` (P3 diagnostics + P7 runtime output) & `../cxy/examples` | [x] | [ ] | `design.md` §9 P3/P7 & §10 exit criterion |

### Phase 7 — Backend, Reachability & Debug / Memory Trace Polish
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 7.1 | Explicit reachability pass pruning dead globals/functions/types | [x] | [ ] | `reachability.c` |
| 7.2 | `static` linkage for internal C functions + `__attribute__((constructor))` for `@moduleInit`/`@moduleFini` | [x] | [ ] | `generate.c:emitFunctionLinkage` |
| 7.3 | `#line` directives emitted under `-g` | [x] | [ ] | `generate.c:emitLineDirective` |
| 7.4 | Full `--memory-trace` (`mm_trace.h`, `__TypeInfo`, `__Site`, `__cxy_roots`, `@memtrace(callsite)`, `-lcxy-trace`) | [x] | [ ] | Currently only emits `#define ENABLE_MEMORY_TRACE 1` |
| 7.5 | Per-module C translation unit emission (`emitC(unit) -> cc`) | [ ] | [ ] | `design.md` §5.6 (both currently emit single C file) |

### Phase 8 — CLI, `cxy package` & Bootstrap Seed
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 8.1 | `--dump-ast=SEXP` | [x] | [x] | Matches stage 0 (`--last-stage=Parse`) |
| 8.2 | `--dump-ast=CXY` (source pretty-printer), `--dump-ast=JSON`, `--dump-ast=YAML` | [x] | [ ] | `CXY` currently falls back to `dumpTree`; `JSON`/`YAML` unimplemented |
| 8.3 | `cxy package` subcommand (`build`, `test`, `run`, `install`, `scripts`, `Cxyfile.yaml`) | [x] | [ ] | Lets `cxy-cxy` build & test itself without stage 0 |
| 8.4 | Automated CI fixpoint check (`stage1 -> stage2 -> stage3`, 0-byte diff) | [ ] | [ ] | `design.md` §10 |
| 8.5 | Bootstrap seed (`seed/*.c`, buildable with `cc seed/*.c -o cxy`) | [ ] | [ ] | `design.md` §8 — final step before retiring stage 0 |

### Phase 9 — IDE & Extensible Platform (`design.md`)
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 9.1 | Core LSP (`hover`, `definition`, `completion`, `references`, `diagnostics`, `cxy-lsp`) | [ ] | [x] | P5 implemented in `src/ide/` + `tools/cxy-lsp.cxy` |
| 9.2 | Memoized macro & comptime expansion syntax trees attached by ID | [ ] | [ ] | `design.md` §5.4 (enables IDE queries inside generated code) |
| 9.3 | Workspace API (`Cxyfile` `projectGraph` query, multi-package config) | [ ] | [ ] | `design.md` §3, §3.1 |
| 9.4 | Analyzer API (`AnalyzerRegistry`, `AnalyzerContext`, `cxy build --lint`, code fixes) & syntax rewriters | [ ] | [ ] | `design.md` §3, §6 |
| 9.5 | Cxy-native syntax expanders replacing C plugins (`regex`, `jsonrpc`, `PluginActionExpr` `base::action!(...)`) | [x] | [ ] | Stage 0 uses C plugin ABI; `PluginActionExpr` parsed only (`design.md` D5) |
| 9.6 | Extra platform tools (`fmt`, `lint`, `doc`, `bindgen`) | [ ] | [ ] | `design.md` §3 |

---

## Architectural Notes on Key Shortcuts

### Why `println` / `print` was specialized
In stage 0 (`builtins.cxy`), `println(...args: auto)` and `print[T]` are regular generic functions lowered through `stdout << #{x}` (`OutputStream.<<[U]`). `cxy-cxy` currently intercepts `print`/`println` in `src/ir/lower-call.cxy` and lowers them to `printf(...)` in `src/ir/lower-fstr.cxy` because variadic `...args: auto` packs (3.1–3.2) and full `OutputStream.<<[U]` comptime features (3.5–3.7) are not implemented yet.

### Why `f"..."` was lowered via `snprintf` instead of shaken
Stage 0's `shakeStringExpr` (`shake.c:1406-1467`) rewrites `f"a {x} b"` into `var __sb = String(); __sb << "a " << x << " b"; &&__sb` (keeping `__sb` borrowed when used as a receiver like `f"...".s()`). Because `cxy-cxy` uses immutable syntax trees (no AST-mutating `Shake` pass), `lowerFString` manually emitted `snprintf` and `String.append` calls. Once `OutputStream.<<[U]` is complete, `lowerFString` can emit `String()` + `OutputStream.<<[T]` directly and delete `lower-fstr.cxy`'s formatting logic.

### Why C `#include`s were emitted
Stage 0 emits zero `#include` directives: all C-imported structs, unions, enums, and extern prototypes are emitted directly into the generated C, and C macro/enum constants become IR literals. `cxy-cxy` fell back to `#include "<header>"` + `emitCHeaderRuntimeShim` because `cimport.cxy` dropped evaluated macro/enum values and `lowerNominalType`/`c.cxy` skipped `isExtern` aggregates and extern prototypes (Phase 5).
