# Phase 6.10 — Differential Parity Gaps & Plan of Attack

Baseline comparison of **Stage 0** (`cxy`) vs **Stage 1** (`./.cxy/build/cxy` @ `fe674ea`) across Stage 0's language tests, examples, and stdlib specs.

---

## 1. Baseline Scorecard

| Suite | Mode | Pass | Total | Rate |
|---|---|---:|---:|---:|
| `../cxy/tests/lang/mem/[0-9]*.cxy` | P7 compile + run (exit code & stdout match) | 37 | 53 | 69.8% |
| `../cxy/tests/lang/middle/nocopy/*.cxy` | Full compile pass/fail parity | 7 | 8 | 87.5% |
| `../cxy/tests/lang/middle/atcopy/*.cxy` | P3 diagnostics pass/fail parity | 0 | 3 | 0.0% |
| `../cxy/examples/*.cxy` (stage0-valid) | Codegen compile check | 13 | 17 | 76.5% |
| `../cxy/src/cxy/stdlib/*.spec.cxy` | `cxy test` execution | 2 | 7 | 28.6% |

> **Note on `nocopy`**: Stage 0 enforces `@nocopy` in its `MemoryMgmt` pass rather than `TypeCheck`, whereas `cxy-cxy` enforces it during `TypeCheck`. Comparing full compile (`--last-stage=Codegen`) gives true parity (`7/8`).

---

## 2. Gap Classification

All 29 failures across the 5 suites collapse into **11 distinct root causes** grouped into 5 architectural categories:

### Category A — Ownership, Borrowing & Memory Management (`7` failures)
| ID | Gap | Priority | Affected Tests | Root Cause & Location |
|---|---|---|---|---|
| **A1** | `@nocopy` inheritance & `@copy` / borrow-to-owner diagnostics | **P0** | `nocopy/copy_inherited.cxy`, `atcopy/copy_literal.cxy`, `atcopy/copy_rvalue.cxy`, `atcopy/reference_to_owner.cxy` | `isTypeNoCopy` in [src/sema/bodies.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/sema/bodies.cxy) doesn't walk `td.baseType` for derived classes; `@copy` doesn't reject non-lvalue/rvalue operands; assigning/passing `&Class` where owned `Class` is expected isn't rejected with a `@copy` hint. |
| **A2** | Rvalue borrow & closure-call rvalue lifetimes | **P0** | `mem/37_borrow_rvalue.cxy`, `mem/38_closure_call_rvalue.cxy` | `var r = &make(2)` drops the temp from `make(2)` before `r.id` reads it; `adder(Node(1))(total)` drops the returned closure env before/during the call. Needs scope-lifetime retention for borrowed rvalues & closure call receivers in [src/ir/lower.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower.cxy) / [src/ir/mem.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/mem.cxy). |
| **A3** | Global teardown order (`stdout` dropped before user globals) & `@thread` global teardown | **P0** | `mem/43_fini_by_flag.cxy`, `mem/44_thread_fini.cxy` | `__cxy_fini_globals` destroys `g_stdout` before user globals whose `deinit()` calls `println(...)` (SIGSEGV); `@thread` globals with destructors need thread-exit teardown (`__cxy_register_thread_fini` / `pthread_key` or `mm.h` hook) in [src/ir/lower.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower.cxy) & [src/codegen/c.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/codegen/c.cxy). |
| **A4** | Destructible exception payload double-drop / user `class String` shadowing | **P1** | `mem/22_exceptions_destructibles.cxy` | Runtime abort (`invalid pointer retain [USE-AFTER-FREE / DOUBLE-DROP]`) when raising/catching an exception holding a destructible class payload (also exercises user-defined `class String` shadowing builtin `String`). Check [src/ir/lower-call.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower-call.cxy) & [src/ir/lower-stmt.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower-stmt.cxy). |

### Category B — Nested Types & Generics (`8` failures)
| ID | Gap | Priority | Affected Tests | Root Cause & Location |
|---|---|---|---|---|
| **B1** | Nested structs & nested enums (`Outer.Inner`, `Outer.Inner[T]`, class-nested, same-name) | **P0** | `mem/48_nested_struct.cxy`, `49`, `50`, `51`, `52`, `stdlib/tls.spec.cxy` (`Form._encoding`) | Qualified nested type lookup (`Outer.Inner`) and nested `StructDecl`/`EnumDecl` lowering in [src/sema/items.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/sema/items.cxy), [src/sema/signatures.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/sema/signatures.cxy), [src/sema/bodies.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/sema/bodies.cxy), and [src/ir/lower.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower.cxy) fall back to `void`. |
| **B2** | Generic static method calls (`T.make()`) | **P0** | `mem/47_generic_static_call.cxy` | `T.make()` inside generic functions/structs/classes doesn't resolve `@static` methods on substituted `T`, emitting an `int` call target in [src/ir/lower-call.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower-call.cxy). |
| **B3** | Variadic generic arity (`Server[...T]`) & module-qualified generic overloads (`json.parse[T](...)`) | **P1** | `examples/http.cxy`, `examples/yaml.cxy`, `stdlib/json.spec.cxy` | Variadic generic params (`...T`) should count as `0` required generic args in [src/sema/items.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/sema/items.cxy); `modNs.fn[T](...)` with overloaded free functions fails overload resolution in [src/sema/bodies.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/sema/bodies.cxy). |

### Category C — Slices, Arrays & Primitive `string` Builtins (`5` failures)
| ID | Gap | Priority | Affected Tests | Root Cause & Location |
|---|---|---|---|---|
| **C1** | Slice range indexing (`arr.[a..b]`, `arr.[a..]`, `arr.[..b]`, `arr.[..]`) & reslicing | **P0** | `mem/16_slices.cxy` | `IndexExpr` with a `RangeExpr` index isn't lowered to a slice `{ data + lo, hi - lo }` in [src/sema/bodies.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/sema/bodies.cxy) & [src/ir/lower.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower.cxy). |
| **C2** | Empty slice literal `[]` coercion to `[T]` | **P0** | `mem/25_empty_slice_literal.cxy` | `[]` typed as `[auto, 0]` lowers to a `void[0]` array instead of `{ nullptr, 0ULL }` when expected type is `TypeKind.Slice` in [src/ir/lower.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower.cxy). |
| **C3** | Fixed-size array initialization / copy / element move in C | **P0** | `mem/15_arrays_mem_managed.cxy` | C arrays aren't assignable (`arr = ...`); `var arr = [Resource(1), ...]` needs element-wise initialization or `memcpy` in [src/ir/lower-stmt.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower-stmt.cxy) / [src/codegen/c.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/codegen/c.cxy). |
| **C4** | Primitive `string.size()` lowered as `s->_size` instead of `strlen(s)` | **P0** | `mem/08_closures_mem_managed.cxy`, `mem/20_iterators.cxy` | Member/method lowering treats `string` (`char *`) `.size()` / `.size` like `String._size` inside closures and iterators ([src/ir/lower.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower.cxy), [src/ir/lower-call.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower-call.cxy)). |

### Category D — Sema Constness & Exception `catch` Bindings (`3` failures)
| ID | Gap | Priority | Affected Tests | Root Cause & Location |
|---|---|---|---|---|
| **D1** | `catch as ex` mutability & `&const` receiver checks | **P1** | `stdlib/json.spec.cxy`, `stdlib/yaml/spec.cxy`, `examples/fs.cxy` | `catch as ex` binds `ex` as `const` in [src/sema/bodies.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/sema/bodies.cxy), rejecting `ex.what()` (which is non-const on `Exception`); `examples/fs.cxy` hits a `&const Address` -> `&Address` constness propagation mismatch. |

### Category E — Deeper Stdlib / Comptime / C-Import Edge Cases (`4` failures)
| ID | Gap | Priority | Affected Tests | Root Cause & Location |
|---|---|---|---|---|
| **E1** | Inferred local/call return types lowering to `void` in stdlib specs | **P2** | `stdlib/coro.spec.cxy`, `stdlib/regex.spec.cxy` | Unresolved call return types (`@async`, static factory methods like `Regex.compile(...)`) fall back to `void` on `var` declarations in [src/ir/lower-stmt.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower-stmt.cxy). |
| **E2** | Comptime class transforms (`#for` / `@__xform` generating methods) & OpenSSL C-import struct field | **P2** | `examples/jsonrpc.cxy`, `stdlib/tls.spec.cxy` (`SSL`) | `jsonrpc` generates RPC client methods (`client.add`) via comptime member generation; `tls.spec.cxy` exposes a C-import `SSL` member name resolution gap. |

---

## 3. Plan of Attack (Ordered Waves)

We execute in **5 focused waves**, building the permanent differential runner first so every wave is measured objectively with zero regressions.

### Wave 0 — Build the Differential Test Runner (`tools/diff-test.cxy`)
- Add [tools/diff-test.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/tools/diff-test.cxy) + `diff-test` target/script in [Cxyfile.yaml](file:///Users/dc/projects/mono-cxy/cxy-cxy/Cxyfile.yaml).
- Supports three modes (runnable individually or all together via `--suite=all|mem|diag|examples|stdlib`):
  1. **P7 runtime diff**: compiles with both `cxy` and `./.cxy/build/cxy`, runs both binaries, compares exit code + stdout byte-for-byte.
  2. **P3 diagnostic diff**: compares compile pass/fail agreement against Stage 0 on `tests/lang/middle/{nocopy,atcopy}`.
  3. **Stdlib & examples check**: compiles examples and executes `../cxy/src/cxy/stdlib/*.spec.cxy` under Stage 1.
- Emits a concise summary table and exits non-zero on unexpected regressions.

### Wave 1 — Quick High-Impact Wins (Categories C & A1: +10 tests)
*Target: `mem` 43/53, `nocopy` 8/8, `atcopy` 3/3*
1. **C4** (`string.size()` -> `strlen(s)`): fixes `08_closures_mem_managed.cxy` & `20_iterators.cxy`.
2. **C2** (`[]` -> empty slice `{ nullptr, 0ULL }`): fixes `25_empty_slice_literal.cxy`.
3. **C1** (range slicing `arr.[a..b]`, `arr.[a..]`, `arr.[..b]`, `arr.[..]`, reslicing): fixes `16_slices.cxy`.
4. **C3** (array init / element-wise copy & move): fixes `15_arrays_mem_managed.cxy`.
5. **A1** (base-class `@nocopy` walk, `@copy` lvalue-only check, `&Class -> Class` diagnostic): fixes `nocopy/copy_inherited.cxy` + all 3 `atcopy/*` tests.

### Wave 2 — Nested Structs/Enums & Generic Static Calls (Category B1–B2: +6 tests)
*Target: `mem` 49/53*
1. **B2** (`T.make()` static method dispatch on generic type parameter): fixes `47_generic_static_call.cxy`.
2. **B1** (nested `StructDecl` / `EnumDecl` inside structs & classes, `Outer.Inner`, generic `Outer.Inner[T]`, same-name nested structs in separate outers): fixes `48`, `49`, `50`, `51`, `52` (and unblocks `Form._encoding` in `tls.spec.cxy`).

### Wave 3 — Remaining Memory Lifetimes, Teardown & Exceptions (Categories A2–A4: +5 tests)
*Target: `mem` **53/53 (100%)**, `nocopy` **8/8 (100%)**, `atcopy` **3/3 (100%)***
1. **A3** (ensure builtins/runtime globals like `stdout` initialize first and tear down **last** in `__cxy_fini_globals`, plus `@thread` global teardown via `__cxy_register_thread_fini`): fixes `43_fini_by_flag.cxy` & `44_thread_fini.cxy`.
2. **A2** (scope lifetime for `&rvalue` borrows and closure call receivers): fixes `37_borrow_rvalue.cxy` & `38_closure_call_rvalue.cxy`.
3. **A4** (fix destructible exception payload ownership + user `class String` shadowing): fixes `22_exceptions_destructibles.cxy`.

### Wave 4 — Examples & Stdlib Spec Parity (Categories B3, D1, E1–E2) — **DONE**
*Result: `examples` **16/17**, `stdlib` specs **6/7** (100% of all non-plugin tests)*
1. **D1** (`catch as ex` binding mutability, Stage 0 `&const T` -> `&T` reference assignability, single-binding `HashMap` `for`-loop tuple unpacking, `op__idx_assign` expression return values, and borrowed `return &s` no-move fix): fixed `stdlib/yaml/spec.cxy` & `examples/fs.cxy`.
2. **B3** (variadic generic tuple packing `Server[...Middlewares]`, `T.attributes` vs `T.annotations` + positional attribute flags, commutative `==`/`!=` operator overloads, structural `TypeKind.AnonStruct`, same-file `TypeAlias` field inference, pointer-receiver generic args, `if`/`while (var ...)` condition bindings, `#{M}()` ctor calls): fixed `examples/http.cxy`, `examples/yaml.cxy`, `stdlib/json.spec.cxy`, `examples/fs.cxy`.
3. **E1** (`__task_spawn!` sema + IR lowering, top-level macro export/bare-import propagation): fixed `stdlib/coro.spec.cxy`. (`stdlib/regex.spec.cxy` uses `import plugin "regex"` -> Phase 9.5.)
4. **E2** (macOS Homebrew include/lib paths, `lambda_of!`, `Enum.Option` field inference, `op__idx_assign` return type, pure C function pointers in `cimport`, `ModuleNs` macro call fallback, transitive `@__cc` native source collection, C `#define` macro evaluation in `comptime.cxy`): fixed `stdlib/tls.spec.cxy` (10/10 live TLS handshake tests). (`examples/jsonrpc.cxy` uses `import plugin "jsonrpc"` -> Phase 9.5.)

### Wave 5 — Final Verification & Parity Sign-off — **DONE**
- `diff-test --suite=all`: **86/88** (**100% of all 86 non-plugin tests** — `mem` 53/53, `nocopy` 8/8, `atcopy` 3/3, `examples` 16/17, `stdlib` 6/7); recorded in [docs/stage0-parity.md](file:///Users/dc/projects/mono-cxy/cxy-cxy/docs/stage0-parity.md) row 6.10 `[x]`.
- Verified `app` + `cxy-lsp` builds, 0 project warnings (`--warnings-all`), Stage 1 → Stage 2 → Stage 3 fixpoint (`FIXPOINT_0_DIFF`, `S2_INCLUDES=0`), and `cxy package test` (65/65).

---

## 4. Invariants Throughout Execution
- Every wave must preserve:
  - `cxy package build app && cxy package build cxy-lsp`
  - `0` project warnings under `cxy dev main.cxy --warnings-all --last-stage=TypeCheck`
  - Stage 1 → Stage 2 → Stage 3 `FIXPOINT_0_DIFF` and `S2_INCLUDES=0`
  - `cxy package test` 100% passing
- Pause after each wave (or milestone) for review before committing.
