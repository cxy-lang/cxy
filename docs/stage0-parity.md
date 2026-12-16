# Stage 0 Parity & Feature Checklist

Tracks every feature and architectural gap between the stage-0 C compiler (`/Users/dc/projects/mono-cxy/cxy`) and `cxy-cxy`, ordered by implementation priority.

**Baseline:** Phases 1–8.4 + 9.1/9.2/9.5 complete, automated `stage1 -> stage2 -> stage3` byte-for-byte fixpoint (`0` bytes diff via `tools/fixpoint.sh`), `88 / 88` differential tests passing, `0` leaks under `--shared-rt --memory-trace` on self-host.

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
| 3.1 | Variadic `...args: auto` generic parameter packs & per-call-site instantiation | [x] | [x] | `enqueueVariadicFunc` + `CtKind.ParamPack` in `src/ir/lower.cxy` & `lower-call.cxy` |
| 3.2 | `#for (const x: args)` over variadic packs + `#{x}` parameter forwarding | [x] | [x] | `CtKind.VarRef` + `len!(args)` in `lower-comptime.cxy` & `lower-macro.cxy` |
| 3.3 | Route `println` & `print` through `builtins.cxy` (delete `lowerPrintCall` specialization) | [x] | [x] | Deleted `lowerPrintCall`/`appendPrintArg`/`primFormatSpec` from `lower-fstr.cxy` |
| 3.4 | `#for` / `#if` inside `switch` (`U.#{mk_ident!(V.name)}`) | [x] | [x] | Done in `src/ir/lower-stmt.cxy` |
| 3.5 | `#for` / `#if` inside `match` (unions: `case #{typeat!(U, i)} as y => ...`) | [x] | [x] | `MatchBuild` + `lowerMatchItems` + `resolveMatchCaseType` in `lower-stmt.cxy` |
| 3.6 | Mutable `#const` updates (`#{first = false}`, `#{k += 1}`) & `#while` (`ComptimeWhile`) | [x] | [x] | `updateCtVar` + compound assigns + `lowerComptimeWhile` in `lower-comptime.cxy` |
| 3.7 | `SpreadExpr` (`...args` / `...&&args`), `XformExpr`, `SymbolExpr` (`:name`), `MacroSdlStmt` | [x] | [x] | `tryExpandSpreadArg` in `lower-call.cxy`; `SymbolExpr`/`XformExpr`/`MacroSdlStmt` in `sema`/`ir` |
| 3.8 | Comptime intrinsics: `typeat!`, `has_member!` (signature match), `require!`, `error!`, `warn!`, `info!`, `DefinedExpr` | [x] | [x] | `IrModule.diagnostics` + `emitLowerDiagnostics` + 3-arg `has_member!` |
| 3.9 | Low-level intrinsics: `mk_bc!`, `init_defaults!`, `zero!`, `ptreq!`, `offsetof!`, `alignof!`, `typeof!` | [x] | [x] | `IrExprTag.Alignof`/`Offsetof` + `lower-macro.cxy` + generic-safe `sizeof!` |
| 3.10 | Location intrinsics: `line!`, `file!`, `column!`, `func!`, accurate `assert!` line/col | [x] | [x] | Call-site `LineIndex` lookup respecting active user-macro `MacroFrame` |
| 3.11 | Full `macro` declarations (variadic `...ARGS`, stmt/expr expansion, call-site context) | [x] | [x] | AST-level lazy `MacroFrame` + `tryExpandVariadicMacroArg` in `lower-macro.cxy` & `lower-call.cxy` |
| 3.12 | Builtin `OutputStream.<<[U]` & `hash[T]` complete for all types (structs, tuples, unions, arrays/slices, pointers, `op__str`/`op__hash`) | [x] | [x] | Verified 0-diff vs stage 0 across all types; `lower-fstr.cxy` holds only `f"..."` |

### Phase 3B — Sema Comptime, Preprocessing & Macro Expansion (Architectural Cleanup)
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 3B.1 | Shared comptime value & evaluator module in `src/sema/comptime.cxy` (`CtVal`, `evalCtExpr`, `evalStaticCond`, constant folding) | [x] | [x] | Upgraded `src/sema/comptime.cxy` (`typeof!`, `SymbolExpr`, `AssignExpr`, `formatDiag`, `EvaluatorTypeHooks`) |
| 3B.2 | Preprocess / expansion query layer in `src/sema/expand.cxy` (macro registration, arity/override diagnostics, memoized macro expansion + early `#if`/numeric folding) | [x] | [x] | `src/sema/expand.cxy` (`evalStaticExpr`/`evalStaticCond`, `PreprocessTable`, memoized `MacroExpander`); wired into `items.cxy` |
| 3B.3 | Sema `#const` / `typeof!` / `#{...}` resolution in expressions & `TypeResolver` (`#const T = typeof!(y); var x: (#{T}, i32)`) | [x] | [x] | Wired `ComptimeTypeHooks` + `_comptimeInts` in `signatures.cxy` & `bodies.cxy`; catches type mismatches in `cxy check` |
| 3B.4 | Type-check expanded user `macro` bodies in `src/sema/bodies.cxy` (catching errors inside `ok!(...)`, `assert!(...)`, custom macros during `TypeCheck`) | [x] | [x] | `expandAndCheckUserMacro` + `MacroExpander` + builtins macro scope export; remaps spans to call site |
| 3B.5 | Move `require!` / `error!` / `warn!` / `info!` diagnostics into `sema` (`TypeCheck` / instantiated body checks) | [x] | [x] | Evaluated in `BodyChecker` (`_speculativeDepth == 0`) with preserved `Error`/`Warning`/`Note` severities |
| 3B.6 | Memoized instantiated generic/variadic body checking in `sema` (`bodyInstance(defId, typeArgs, variadicTypes)`) | [x] | [x] | `CompilerDb.bodyInstance` + `checkFuncInstantiated` + `#for`/`#while` unrolling + `checkFile` worklist |
| 3B.7 | Thin `src/ir/lower*.cxy` to consume `sema` comptime/expansion results & delete IR fallback type/method resolution hacks | [x] | [x] | `lowerFuncBody` consumes `db.bodyInstance(...)`; removed `IrModule.diagnostics`, `formatComptimeDiag`, and `emitLowerDiagnostics` |

### Phase 4 — `cxy test` Command & Test Harness
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 4.1 | `__CXY_TEST__` comptime define when running `cxy test` | [x] | [x] | `CompilerDb.setTestMode(true)` + `DriverOptions.testMode`; activates `ok!`, `TestFailed`, `runTests` |
| 4.2 | `test "..." { ... }` lowering + `@setup` / `@cleanup` fixture tags (`0x1` / `0x2`) | [x] | [x] | `DefKind.Test`, `test { ... }`, `test :name`, `@setup`/`@cleanup` ordering, `catch as ex`, `!void` implicit ok |
| 4.3 | `allTestCases` synthesis & test-mode C `main()` calling `builtins.runTests` | [x] | [x] | `IrTestEntry`, `lowerTestEntry`, static closure thunks + `__cxy_allTestCases` in `src/codegen/c.cxy` |
| 4.4 | `src/driver/commands/test.cxy` (`cxy test <file>`) + run all 62 `cxy-cxy` tests with self-hosted `cxy` | [x] | [x] | Milestone achieved: **62 / 62** `src/**/*.cxy` test files pass under `./.cxy/build/cxy test` |

### Phase 5 — Zero-`#include` C Codegen & C-Import Parity
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 5.1 | Preserve C `#define` & unnamed-enum constant values on `VarSig` and lower as IR literals | [x] | [x] | `ConstValKind` on `VarSig`, multi-pass macro folding, IR literal lowering for C `#define` & unnamed enums |
| 5.2 | Preserve C named enum option values on `EnumOptionSig` and emit `typedef` + `#define`s | [x] | [x] | Real `value: i64` on `EnumOptionSig` (both C & Cxy enums), `typedef <base> <Name>` + `#define`s |
| 5.3 | Propagate `isUnion`, `isPacked`, `align`, `bitWidth`, nested anonymous structs/unions through `cimport` → `IrTypeData` | [x] | [x] | Preserves `union`, `__attribute__((packed))`, `aligned(N)`, bitfields, inline C11 anon records, designated init |
| 5.4 | Emit all reachable C-imported structs/unions in type graph (0-field opaque externs as forward decls) | [x] | [x] | Emits all complete C aggregates; incomplete/0-field externs stay forward-declared; C fn-ptr fields via `lowerExternType` |
| 5.5 | Emit `extern` prototypes for all reachable C functions & globals (skip only `@hint` / `prologue.h`) | [x] | [x] | `@hint` on `FuncSig`/`IrFunction`, deduplicated extern prototypes & globals, C ABI fn-ptr params |
| 5.6 | Lower `errno!` without `#include <errno.h>` (`(*__error())` / `(*__errno_location())`) | [x] | [x] | Deleted `lowerErrnoMacro`; expands through `builtins.cxy` `macro errno()` (macros preserved separately from namespaces) |
| 5.7 | `@cDefine` / `@cInclude` / `@cSources` (`CCodeDecl`) handling | [x] | [x] | Feeds both `cimport` (`CToolchainConfig`) and `cc` (`IrModule.cDefines`/`cIncludeDirs`/`nativeSources`) |
| 5.8 | Delete all `#include` emission, `_mod.cHeaders`, and `emitCHeaderRuntimeShim` from `src/codegen/c.cxy` | [x] | [x] | Preamble emits only embedded `prologue.h` + `mm.h`; `0` `#include` directives in generated C |

### Phase 6 — Language, Sema & `tests/lang` Differential Parity
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 6.1 | `for` loop desugaring via `..` (`op__range`) & `iterator` protocol (`IteratorExpr` / `YieldStmt`) | [x] | [x] | `TypeKind.Iterator`, `src/ir/lower-iterator.cxy`, custom `op__range` `for` loops (incl. `LinkedList[T]` & tuple destructuring), `iterator` decl validation, `yield` catch checks |
| 6.2 | `ConstCheck` pass (`const` methods, mutating `const` bindings/refs) | [x] | [x] | `^const T` on `TypeTable.pointer`, `_curFuncIsConst`, `isExprConst`/`isPathPrefixConst`, const-aware overload selection, assignment/`++`/`--`/non-const method/`&const -> &` checks in `src/sema/bodies.cxy` |
| 6.3 | `exception` decls + stack-trace `push` injection on `raise` | [x] | [x] | Synthetic `what()` virtual override + field items, default-param ordering/type/lowering checks, inherited `deinit` chain, `Exception.push` on `raise` & `!T` propagation, `main(): !T` unhandled-exception panic, `raise`/`ex!` sema checks |
| 6.3b | Generic literal types (`TypeKind.Literal`, `.isLiteral`, `.value`, `[T, #{N.value}]`) | [x] | [x] | Int/float/string/bool/char/neg-int literal generic args & defaults, symbolic array length substitution, `.isLiteral`/`.value`/`#{N}` unwrapping, distinct C mangling, type-mismatch diagnostics |
| 6.4 | Auto-generated struct/class builtins (`==`, `!=`, `str`, `hash`, `copy`, `destructor`) | [x] | [x] | User `copy`/`destructor` hooks, recursive `copy`/`destructor` synthesis for structs/classes/tuples/arrays/unions/optionals, base-first class destructor & `super()` init, `isDestructible` & synthesized `has_member!`/`.op__copy()`/`.op__destructor()`, struct `==`/`!=` sema checks, non-shadowing operator overloads (`hash`/`str`) |
| 6.5 | Coroutines & async: `async { ... }` (`AsyncExpr`), `@async call(...)` (`AsyncTaskExpr`), `@task`, `currentTask!()`, `launch` (`LaunchExpr`), `module.x`, `mk_bc!(bfiAtomic*, ...)` | [x] | [x] | `src/ir/lower-async.cxy`, 3-field Stage 0 closure ABI `{ env, fn, dtor }`, escaping heap env + dtor for `launch`, ARM64/x86_64 coro inline asm, `@task`/`@async`/`currentTask!()` sema & lowering, `bfiAtomic*` builtins, Elvis `?:`, inherited base-class ctor, global receiver `GlobalRef` fix |
| 6.5b | System-wide Arena & Interned String alignment (LSP-safe) | — | [x] | Slab-backed `Interner` + `Arena`; `IrModule`/`IrTypeTable` share `db.names` (`Interner`), all IR/Codegen identifiers (`IrModule`/`IrFunction`/`IrGlobalVar`/`IrTypeData`/`IrTypeKey`/`IrField`/`IrEnumOption`/`IrVar`/`IrExpr.memberName`/`fieldNames`) & maps/sets (`_funcByName`/`_globalByName`/`_byName`/`_funcByMangled`/`emittedEnums`/`emittedExternFns`/`emittedExternGlobals`) migrated to `Name` (`u32`) + pre-interned `Sym.*`; zero-alloc synthetic var names (`__t{n}`, `__drop_{n}`, `v{id}_{name}`) formatted on emission; `BlockLabel: u8`; zero-copy static coro inline asm; all 1,425 `strview("...")` literals converted to compile-time `"...".s`; `LowerCtx._typeCache` switched to `HashMap[TypeId, IrTypeId]`; `VarSig`/`CMacroConst`/`ImportInfo`/`StaticVal`/`ComptimeVal` strings migrated to `Name`; `CompilerDb._bodyInstCache` switched to structured `BodyInstKey`; `Vfs._byPath` & `MacroExpander._cache` arena-backed; `0` `HashMap[String, ...]` left in `src/` |
| 6.6 | `ModulePathExpr` (`module.x` / `module.T` / macro hygiene) & module global teardown (`__cxy_fini_globals`) | [x] | [x] | Removed unused `TopLevelBlock` enum (Stage 0 has no `{}` top-level blocks); `module.T` bypasses generic/enclosing shadowing in `TypeResolver` & `resolveAstTypeNodeCt`; `module.x` calls/methods/ctors/generics/closure-captures in sema & IR; macro-hygienic `module.x` resolves in defining module scope (`_macroDefScope`); reverse-order `__cxy_fini_globals()` teardown for destructible module globals |
| 6.7 | Full `i128` / `u128` (`sputi128`/`sputu128`) & `wchar` UTF-8 support | [x] | [x] | `parseIntLiteral128`/`parseCxyU128`, `decodeUtf8At`, `\uXXXX`/`\UXXXXXXXX`/octal escapes, `wchar` default char literal typing (4-byte `uint32_t`), `IrExprTag.Int128Const`/`UInt128Const` (zero `IrExpr` size growth) emitted as `INT128`/`UINT128`, `T.min`/`T.max` for all integer/char/wchar/128-bit types, `INT64_MIN`/`INT32_MIN` & `LL`/`U` C suffixes, `builder.charConst` `uintVal` fix, octal-safe `\0` C string escaping |
| 6.8 | Attributes: `@nocopy`, `@thread`, `@align(N)`, `@inline`, `@used`, `@unused`, `@deprecated`, `@pure`, `@transient`, `@hint`, `@naked`, `@noreturn`, `@returns_twice`, `@moduleInit`/`@moduleFini` | [x] | [x] | `@nocopy` direct+transitive copy rejection in sema, `@thread` `_Thread_local` globals, `@align(N)` power-of-two validation + C emission on structs/globals/locals, `@inline`/`@noinline`, `@used` roots + C attr, `@unused` params/locals/globals/funcs, `@deprecated`/`@deprecated("msg")` warnings, `@pure` raw C fn-ptr lowering, `@transient`, `@hint`, `@naked`/`@noreturn`/`@returns_twice`, `@moduleInit`/`@moduleFini` (`constructor`/`destructor`) |
| 6.9 | `Weak[T]` / `Ptr[T]` / full interface vtables & union `match` exhaustiveness | [x] | [x] | `@weak T` unified with builtins `Weak[T]`; `Ptr[T]` (`*p` `op__deref`, `&.` `op__redirect`, `alloc[T]` generic `T{}` & variadic overload arity, mutually-recursive struct dtor pre-reservation); `test { ... }` unnamed decl blocks; borrowed `&ClassType` no-copy fix + `mem.cxy` pre-terminator temp spill; interface implementation checks (non-interface, duplicate, missing/mismatched methods), abstract class instantiation rejection, closed virtual override checks & vtable slots, `?.` / `&.` optional virtual calls (`Optional[void]` safe); union `match` non-union / non-member / duplicate errors + non-exhaustive warnings |
| 6.10 | Differential test runner across `../cxy/tests/lang` (P3 diagnostics + P7 runtime output) & `../cxy/examples` | [x] | [x] | `tools/diff-test.cxy`; **88/88** (**100% parity**: `mem` 53/53, `nocopy` 8/8, `atcopy` 3/3, `examples` 17/17, `stdlib` 7/7) |
| 6.11 | Class RTTI (`__tid` + hierarchy chain in vtables), `is` (class hierarchy, union, static fold), checked `as` downcast (single-eval, `null` on mismatch, refcount-safe), & `op__cast` (`func 'as'[T]()`) | [x] | [x] | Every non-extern class vtable has `{ __tid, __base, ...slots }` + `__cxy_isa` walk; supports multi-level `GrandChild is Child` / `as Child`, non-virtual hierarchies, exception RTTI, single-eval `as`, `(&Child)?` ref downcast, unrelated-cast rejection, and generic `op__cast` |
| 6.12 | `super.method(...)` static base dispatch, `op__idx_assign` (`=[]`), & compound-assignment overloads (`+=`, etc.) | [x] | [x] | Multi-level `super.method(...)` static dispatch + closure capture + ancestor `this` cast + `super` diagnostics (no-base, `@static`, abstract); `[]=` full sema/IR + value-indexed `grid.[i] += v` & ref-indexed `vec.[i] += v` single-eval; direct `+=`..`>>=` overloads + binary-op fallback + `var x = (a *= b)` expression value fix |
| 6.13 | Private member visibility (`-`, `@private`, `_member`) enforcement & `@final` classes/methods | [x] | [x] | Module-private visibility (`-`, `@private`, leading `_` on non-extern members; same-file & companion `.spec.cxy` allowed; cross-file access errors on fields/methods/ctors/overloads; warning on cross-file struct-literal init); `@final` base-class extension error, `@final` method override error, abstract `@final` error, vtable slot closing |
| 6.14 | Missing builtin macros: bit intrinsics (`clz!`, `ctz!`, `popcount!`, `parity!`), reflection (`select!`, `tupleof!`, `base_of!`, `has_type!`, `member_of!`, `lambda_of!`, `hash!`, `lshift!`, `destructor!`), escape hatches (`unchecked!`, `unmanaged!`, `__forcedrop!`), & AST builders (`mk_ast_list!`, `ast_list_add!`, `ast_paste!`, `mk_field!`, `mk_field_expr!`, `mk_struct_expr!`, `mk_tuple_expr!`, `varargs_def!`) | [x] | [x] | Bit intrinsics (comptime + runtime `__builtin_*ll` with `0 -> 64` guard), Stage 0 FNV-1a `hash!`, `mk_integer!`/`mk_str!`, reflection & type macros (`select!`, `tupleof!`, `base_of!`, `has_type!`, `member_of!`, `lambda_of!`, `destructor!`, `lshift!`), escape hatches (`unchecked!`, `unmanaged!` LHS pre-drop suppression, `__forcedrop!` + `mem.cxy` early drop without double-drop, `varargs_def!`), and snapshot-backed comptime AST builders (`mk_ast_list!`, `ast_list_add!`, `mk_field_expr!`, `mk_struct_expr!`, `mk_tuple_expr!`, `ast_paste!`) |
| 6.15 | `XformExpr` full sema + tuple/array comprehension lowering, `switch` range cases (`1..10`) / `fallthrough` / enum exhaustiveness, & remaining attributes (`@nodiscard`, `@likely`/`@unlikely`, `@poco`, `@linkage`/`@section`, `@escaping`, `@testonly`, `@explicit`, `@builtin` contracts) | [x] | [x] | `XformExpr` (range/array/tuple/comptime iterators + filter cond -> array/tuple) & `XformType` sema + lowering; `switch` inclusive range cases (`lo..hi`), string switch, empty-case fallthrough, duplicate/overlap/bounds checks, and enum exhaustiveness warnings; `@nodiscard`, `@likely`/`@unlikely` (`__builtin_expect`), `@poco`, `@linkage`/`@section`, `@escaping`, `@testonly`, `@explicit`, and `@builtin` contract checks |

### Phase 7 — Backend, Reachability & Debug / Memory Trace Polish
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 7.1 | Explicit reachability pass pruning dead globals/functions/types | [x] | [x] | `src/ir/reachability.cxy` (`runReachability` after `runMemoryMgmt`); `isReachable` on `IrFunction`/`IrGlobalVar`; CFG-aware BFS from entry/test/`@used`/`@moduleInit`/`@moduleFini`/exported roots + `Malloc`/`Copy`/`Drop`/`InlineAsm` hooks; `CEmitter` skips dead functions/globals/vtables/types |
| 7.2 | `static` linkage for internal C functions + `__attribute__((constructor))` for `@moduleInit`/`@moduleFini` | [x] | [x] | `src/codegen/c.cxy`: `static` / `static inline` default linkage for all non-extern functions & globals (unless `@linkage("External")` / `@linkage("Weak")`); all `@moduleFini` functions registered via `__attribute__((constructor))` -> `__cxy_register_process_fini` so LIFO shutdown runs user `@moduleFini` before `__cxy_fini_globals` and `__mm_trace_report` |
| 7.3 | Debug info under `-g` (`#line`, artificial glue, readable symbols, `__cxy_symtab`, LLDB formatters) | [x] | [x] | Smart `#line` on user functions/statements only (glue + runtime + `__builtins.cxy` emitted before `#line` with `__attribute__((artificial, nodebug))`); direct `int main` for `func main(): void/i32`; unmangled non-colliding local names; `IrFunction.displayName` (`Owner.method`); non-`static` / non-inlined user symbols under `-g`; embedded `__cxy_symtab` + `tools/cxy_lldb.py` (`String`/`strview`/`Vector`/slice/`Optional`/`Result` summaries + `cxy-vars`/`cxy-bt`) |
| 7.4 | Borrowed-ref debug check (`__mm_ref`), `__cxy_start_runtime()`, & full `--memory-trace` (`mm_trace.h`, `__TypeInfo`, `__Site`, `__cxy_sites`, `__cxy_roots`, `*_trace`, `@memtrace(callsite)`) | [x] | [x] | Embedded `mm_trace.h` in `tools/gen-runtime.cxy` & `src/runtime/embedded.cxy`; `resolveMemoryTraceLibDir()` `$HOME/.cxy/lib` fallback; `@memtrace(callsite)` sema validation (`SIG_FUNC_ATTR_CALLSITE` -> `IR_FUNC_ATTR_CALLSITE` + `__defaults_init_*` callsite forwarding); source `(file, line, col)` & `displayName` on IR; `__TypeInfo`, `__visit_*`, `__visitel_*`, `__Site`, `__cxy_roots`/`__cxy_sites`/`__cxy_types`, `__mm_alloc`/`__mm_alloc_trace`, `__*_buffer_trace`, `__smart_ptr_{get,drop}_trace`, `__mm_ref` on borrowed class member loads & call returns, and `__cxy_start_runtime()` in `main()` |
| 7.5 | Per-module C translation unit emission (`emitC(unit) -> cc`) | [ ] | [ ] | Skipped for now (`design.md` §5.6; both currently emit single C file) |
| 7.6 | Full Stage 0 parity re-audit (codegen, runtime hooks, CLI flags, diagnostics, stdlib) | — | [x] | Completed; uncovered gaps broken into rows `6.11`–`6.15` and expanded `7.4` |

### Phase 8 — CLI, `cxy package` & Bootstrap Seed
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 8.1 | `--dump-ast=SEXP` | [x] | [x] | Matches stage 0 (`--last-stage=Parse`) |
| 8.2 | `--dump-ast=CXY` (source pretty-printer) | [x] | [x] | `src/syntax/pretty.cxy` (`CxyPrinter`, `prettyPrintCxy`); wired via `--dump-ast=CXY` (`-o` and `--clean-ast`); `--dump-ast=JSON` and `--dump-ast=YAML` deferred for this version |
| 8.3 | `cxy package` subcommand (full Stage 0 parity: `create`, `add`, `remove`, `update`, `install`, `build`, `test`, `run`, `publish`, `yank`, `list`, `info`, `clean`, `find-system`, `login`, `completion`) | [x] | [x] | Detached command group + `bash`/`zsh`/`fish` shell completion in `stdlib/args.cxy`; `src/package/{glob,cxyfile,env,semver,system,manage,registry}.cxy` + `src/driver/commands/package.cxy`: YAML `Cxyfile.yaml` loader/writer, recursive `**` globbing, mtime script caching, `{{VAR}}` env templates, script DAG + `@dep:script`, semver constraint resolution, 3-tier system library discovery, `/api/v1` HTTP registry client, and `fork()`-isolated `test`; `cxy-cxy` builds and tests itself without Stage 0 |
| 8.3b | `cxy utils` subcommand (full Stage 0 parity: `async-cmd-start`, `async-cmd-stop`, `async-cmd-logs`, `async-cmd-status`, `wait-for`, `wait-for-port`, `find-free-port`, `env-check`, `lock`, `mem`, `mem analyze`, `completion`) | [x] | [x] | Detached command group in `src/driver/commands/utils.cxy` + `src/utils/{async_cmd,wait_lock,mem_client,mem_snapshot,mem_rules,mem_report}.cxy`: `AsyncTracker` wired into `cxy package run` (`CXY_ASYNC_TRACKER`), POSIX flock locking, TCP port probing/wait, Unix domain socket memory-trace client, and full 12-rule `mem analyze` engine (`G1`/`G2`/`G3`/`C1`/`D1`/`Z1`/`K1`/`X1`/`B1`/`H1`/`M1`/`A1`, suspect path grouping, `--watch`, `--fail-on`, text + `version: 1` JSON reports) |
| 8.4 | Automated CI fixpoint check (`stage1 -> stage2 -> stage3`, 0-byte diff) | [x] | [x] | `tools/fixpoint.sh` + `fixpoint` script in `Cxyfile.yaml`; builds `stage1 -> stage2 -> stage3`, verifies 0-byte diff on emitted C, and smoke-tests `stage3` (`mem.cxy` + `regex` plugin) |
| 8.5 | Bootstrap seed (`seed/*.c`, buildable with `cc seed/*.c -o cxy`) | [ ] | [ ] | Deferred until Stage 0 retirement (`design.md` §8) |

### Phase 9 — IDE & Extensible Platform (`design.md`)
| # | Feature | Stage 0 | cxy-cxy | Notes |
|---|---|:---:|:---:|---|
| 9.1 | Core LSP (`hover`, `definition`, `completion`, `references`, `diagnostics`, `cxy-lsp`) | [ ] | [x] | P5 implemented in `src/ide/` + `tools/cxy-lsp.cxy` |
| 9.2 | Memoized macro & comptime expansion syntax trees attached by ID | [x] | [x] | Plugin expansion CSTs memoized in `PluginManager` (`src/plugin/host.cxy`) & `CompilerDb._typePluginCache` (`src/engine/db.cxy`) |
| 9.3 | Workspace API (`Cxyfile` `projectGraph` query, multi-package config) | [ ] | [ ] | `design.md` §3, §3.1 |
| 9.4 | Analyzer API (`AnalyzerRegistry`, `AnalyzerContext`, `cxy build --lint`, code fixes) & syntax rewriters | [ ] | [ ] | `design.md` §3, §6 |
| 9.5 | Cxy-native syntax expanders replacing C plugins (`regex`, `jsonrpc`, `PluginActionExpr` `base::action!(...)`) | [x] | [x] | Sibling `../cxy-core` v2 flat C-ABI + `AstBuilder` (`host.intern`, `host.alloc`/`ctx.alloc`, zero-reparse `emitTree` + direct `spliceSyntaxTree`), `cxy build --plugin`, `plugins/regex.cxy`, `plugins/jsonrpc.cxy` |
| 9.6 | Extra platform tools (`fmt`, `lint`, `doc`, `bindgen`) | [ ] | [ ] | `design.md` §3 |

---

## Architectural Notes on Key Shortcuts

### Why `println` / `print` was specialized (resolved in Phase 3)
`println(...args: auto)` and `print[T]` now lower directly through `builtins.cxy` via variadic parameter packs (`CtKind.ParamPack`), `#for (const x: args)` / `#{x}`, and `OutputStream.<<[U]`. The temporary `lowerPrintCall` / `printf` shortcut has been deleted.

### Why `f"..."` was lowered via `snprintf` instead of shaken (resolved in Phase 2)
`lowerFString` in `src/ir/lower-fstr.cxy` now folds adjacent constant segments into single `strview{data, len}` shifts (preserving `String` type) and emits `String()` + `OutputStream.<<[U]` directly, matching stage 0's `shakeStringExpr` with borrowed receiver lifetime for `f"...".s()` / `f"...".view()`.

### Why comptime & macros lived in `src/ir/` (resolved in Phase 3B)
In stage 0, `Preprocess` expands user `macro`s and folds constant `#if`s before `Bind`/`TypeCheck`, and `middle/eval/` evaluates type-dependent comptime (`#const`, `#if`, `#for`, `typeof!`, `typeat!`, `require!`) during `TypeCheck` instantiation. `cxy-cxy` now implements `src/sema/expand.cxy` (Preprocess + memoized `MacroExpander`), `ComptimeTypeHooks` in `signatures.cxy`, expanded macro type checking and `require!`/`error!`/`warn!`/`info!` diagnostics in `src/sema/bodies.cxy`, and memoized `CompilerDb.bodyInstance(...)` consumed by both `checkFile` and `src/ir/lower.cxy` (removing `IrModule.diagnostics` and `emitLowerDiagnostics`).

### Why C `#include`s were emitted (resolved in Phase 5)
Stage 0 emits zero `#include` directives: all C-imported structs, unions, enums, and extern prototypes are emitted directly into the generated C, and C macro/enum constants become IR literals. `cxy-cxy` now preserves C macro/enum values on `VarSig`/`EnumOptionSig`, propagates `union`/`packed`/`align`/`bitWidth`/inline anonymous aggregates and C function pointers (`lowerExternType`), emits all reachable C aggregates and extern prototypes directly, expands `errno!` through `builtins.cxy`, handles `@cDefine`/`@cInclude`/`@cSources`, and has deleted all `#include` emission, `cHeaders`, and `emitCHeaderRuntimeShim`.
