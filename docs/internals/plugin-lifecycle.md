# Multi-Phase Compiler Plugin Architecture

> **Status:** Design Proposal (Backwards-Compatible with Plugin ABI v2)
> **Scope:** `cxy-core` (`src/plugin/{abi,sdk}.cxy`), `cxy-cxy` (`src/plugin/`, `src/sema/`, `src/ir/`, `src/codegen/`, `src/driver/`)
> **Motivating Case:** `cxy-gpu` (cross-module `@gpu::struct` / `@gpu::device`, generic kernels, `@gpu::loop for i in a..b { ... }`, skip-lowering of GPU-only blocks, compile-time shader validation & AOT `.metallib` / SPIR-V codegen) — plus general backend/DSL plugins (WASM, eBPF, SQL, serialization).

---

## 1. Why Parse-Only Plugins Break Down

Today `cxy-cxy` supports two plugin hooks ([abi.cxy](file:///Users/dc/projects/mono-cxy/cxy-core/src/plugin/abi.cxy#L26-L27)):
- `CXY_PLUGIN_PHASE_PARSE` (`expandParsePlugins` in [expand.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/plugin/expand.cxy)): rewrites `PluginActionExpr` and `@plugin::action` declarations on raw syntax trees, **per file, top-to-bottom, before imports and type checking**.
- `CXY_PLUGIN_PHASE_SEMA` ([db.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/engine/db.cxy#L699-L711)): currently only invokes member-generating hooks inside struct/class bodies (e.g., `jsonrpc::service`).

Building `cxy-gpu` purely in `PARSE` exposed four fundamental limitations:

1. **Order-dependent & cross-module breakage**: Plugin-global registries (`g_gpuStructs`, `g_gpuDevices`) depend on parse order. A `@gpu::struct` declared below a kernel or imported from another module fails; unrelated modules leak symbols into each other's shader preambles.
2. **No semantic information**: Type aliases (`type Real = f32`), `const` values (`const TILE = 16`), generics (`func saxpy[T]`), struct ABI layouts (`size`/`align`/offsets), and local variable types for `@gpu::loop` captures are invisible at parse time.
3. **No control over CPU lowering**: GPU-only blocks using `gpu.shared`/`gpu.barrier` or raw `@gpu::msl` have no meaningful CPU lowering, yet the compiler has no way for a plugin to say *"type-check this, keep its typed IR for my backend, and skip CPU C codegen."*
4. **No backend codegen / artifact phase**: Shaders had to be embedded as raw MSL text strings during parse and JIT-compiled at runtime, delaying shader syntax errors until execution and preventing AOT `.metallib` / SPIR-V binary emission or per-program shader deduplication.

---

## 2. Pipeline Architecture Overview

Instead of cramming syntax rewriting, validation, IR translation, and backend emission into `PARSE`, plugins participate cleanly at the exact compiler stage where each responsibility belongs:

```mermaid
flowchart LR
    Src["Source (.cxy)"] --> P["1. PARSE Phase<br/>Desugar AST + Attach Tags"]
    P --> S["2. SEMA Phase<br/>Validate Rules + Type Queries +<br/>Type-Informed Rewrites"]
    S --> L["3. LOWER Phase<br/>Normal CPU IR +<br/>Skip / Isolate Plugin-Owned IR"]
    L --> G["4. CODEGEN Phase<br/>Plugin Backend Consumes Typed IR<br/>Emits Blobs / Shaders / Link Flags"]
    G --> C["5. C EMIT + CC<br/>Emit C + Embedded Blobs +<br/>Link Native Binary"]
```

### Responsibility per Phase

| Phase | Constant | What Runs Here | What the Plugin Sees | What the Plugin Emits |
| :--- | :--- | :--- | :--- | :--- |
| **1. Parse** | `CXY_PLUGIN_PHASE_PARSE` | Pure syntax desugaring, signature plumbing (`@task`, `!void`), attaching metadata tags (`@__plugin_tag`, `@__skip_lower`). **No cross-module state, no shader text.** | Raw `SyntaxTree` / `PluginArg`s | CST via `AstBuilder` (`emitExprTree`, `emitStmtTree`, `emitItemsTree`) |
| **2. Sema** | `CXY_PLUGIN_PHASE_SEMA` | Semantic validation (POD structs, no recursion/heap in GPU code, alignment checks), generic/member generation, **type-inferred statement/expr rewrites** (e.g. `@gpu::loop for i in ...` inferring capture types from lexical scope). | Resolved `TypeInfo` (with `size`/`align`/field offsets), `resolveLocalType`, `evalConst`, imports, transitive callees | Diagnostics, CST via `AstBuilder` (re-checked in place), or semantic tags on `DefId`s |
| **3. Lower** | `CXY_PLUGIN_PHASE_LOWER` | Lowering control on tagged functions/blocks: **skip CPU lowering**, **replace with stub**, or **lower to `PLUGIN_ONLY` typed IR** (monomorphized, const-folded, loops & operators lowered). | Tagged `DefId` / `AstNode` during `lowerProgram` | Lowering directive (`NORMAL`, `SKIP_BODY`, `PLUGIN_ONLY_IR`, `CUSTOM_STUB`) |
| **4. Codegen** | `CXY_PLUGIN_PHASE_CODEGEN` | Whole-program backend emission (MSL / SPIR-V / PTX / WASM / eBPF / tables), compile-time shader compilation & validation, deduplicating referenced structs & device helpers once per program. | Read-only flat C ABI view of `IrModule` (`PLUGIN_ONLY` `IrFunction`s, reachable `IrType` layouts, `IrGlobal`s, source locations) | Binary blobs (`addBlob`), C globals/symbols, native sources (`addNativeSource`), link libs (`addLinkLib`), compile diagnostics |

---

## 3. Zero-Breakage Compatibility Strategy

Existing v2 plugins (`regex`, `jsonrpc`, `cxyml2`, and current parse-only `cxy-gpu`) must continue working **with zero source changes**.

1. **Additive ABI (`CXY_PLUGIN_API_VERSION = 3`, backwards-accepting v2)**:
   - `PluginManager.load()` in [host.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/plugin/host.cxy) accepts `ver == 2 || ver == 3` (instead of strict `ver != CXY_PLUGIN_API_VERSION`).
   - All existing v2 fields in `CxyPluginHost` keep their **exact offsets and signatures**; new v3 callbacks are **appended at the end** of `CxyPluginHost` and guarded by `apiVersion >= 3 && fn != null`.
2. **Opt-in Zero Overhead**:
   - If no loaded plugin registers a `SEMA` decl/stmt hook, `LOWER` hook, or `CODEGEN` hook, the compiler takes a single `if plugins.hasHooks(phase)` fast-path and executes **zero** extra work.
   - Existing `snap-test` (261 tests), `cxy-core` tests, and `migent` builds remain untouched.

---

## 4. Detailed Phase Specifications

### 4.1 Phase 1: `PARSE` — Pure Desugaring + Structured Tagging

Keep `expandParsePlugins` doing **only** syntax-level work:
- Rewrite ergonomic syntax into valid Cxy ASTs (`AstBuilder`) so the rest of the compiler (LSP, formatter, type checker, borrow checker) sees clean, well-typed Cxy.
- Attach compiler-recognized **plugin metadata attributes** instead of generating backend code:

```cxy
// Built-in compiler-recognized metadata attributes (preserved through Parse -> Sema -> Lower):
@__plugin_tag("gpu", "kernel", grid: "out.len", block: "16,16", gpuOnly: true)
@__plugin_tag("gpu", "device")
@__plugin_tag("gpu", "struct")
@__plugin_tag("gpu", "reduce", op: "add")
@__plugin_tag("gpu", "msl", source: "...")
@__skip_lower("gpu")    // optional: ask lowerer to skip CPU lowering of a marked block/func
```

Why `@__plugin_tag` + `@__skip_lower` is so clean:
- **Zero grammar changes**: `@__plugin_tag(...)` is already valid Cxy attribute syntax (`Attribute` + `AttributeArgList`, with our expression-arg support in `cxy-core`).
- **Survives incremental caching & cross-module imports**: Because tags live on the `DefId` / `ItemTree` / `FuncSig` / `TypeDefSig` inside `CompilerDb` (just like `@inline`, `@align(16)`, `@packed`), importing a `@gpu::struct` or `@gpu::device` from another module automatically brings its tag with it — regardless of parse order or incremental cache hits!
- **Normal Cxy type checking works automatically**:
  - For `@gpu::kernel func saxpy[T](a: T, x: const [T], y: [T]): !void { ... }`, the parse phase simply emits:
    1. A tagged device body (`@__plugin_tag("gpu", "kernel_ir", ...) func __gpu_dev_saxpy[T](...)` — type-checked normally as Cxy, marked `PLUGIN_ONLY` in Lower!).
    2. The host wrapper `func saxpy[T](a: T, x: const [T], y: [T]): !void` containing:
       - the CPU fallback loop (omitted if `gpuOnly: true`), and
       - a call to `cxy_gpu.dispatchBlob(__cxy_plugin_blob!("gpu", saxpy), ...)` whose symbol is populated in Codegen!
  - Notice: **no MSL string exists yet** — and generic `saxpy[T]` type-checks for any `T`!

---

### 4.2 Phase 2: `SEMA` — Validation & Type-Informed Rewrites

Extend `CXY_PLUGIN_PHASE_SEMA` beyond struct/class members to three clean hook points inside `CompilerDb` / `BodyChecker`:

1. **Type / Decl Validation Hook** (`registerSemaDecl(tagName, fn)`):
   - Fires after signatures and layouts are built for any `FuncDecl` / `StructDecl` / `ClassDecl` carrying `@__plugin_tag(pluginSpec, tagName, ...)`, and **per monomorphized generic instantiation**!
   - New host queries on `CxyPluginHost` (v3):
     - `typeLayout(callData, typeHandle, out: ^CxyPluginLayoutInfo)` → exact `size`, `align`, and per-field `offset`!
       - `cxy-gpu` validates that every `@gpu::struct` is POD (no RC classes, no pointers, no strings) and verifies host↔MSL padding/alignment at compile time!
     - `funcInfo(callData, defHandle, out: ^CxyPluginFuncInfo)` → resolved param types (`typeHandle`s), return type, generic args, attributes, and `bodyTree` access.
     - `resolveSymbol(callData, namePtr, nameLen, out: ^CxyPluginSymInfo)` → inspect callees referenced inside a kernel body (to verify every called function is either a `gpu.*` builtin or tagged `@__plugin_tag("gpu", "device")`, and reject recursion!).
     - `evalConst(callData, exprSpan, out: ^CxyPluginConstVal)` → read compile-time `const` integers/floats/strings (e.g., `const TILE = 16; gpu.shared[f32, TILE, TILE]()`!).

2. **Statement / Expression Sema Hook** (`registerSemaStmt` / `registerSemaExpr`):
   - Fires inside `BodyChecker` ([bodies.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/sema/bodies.cxy)) when type checking encounters either:
     - a **statement carrying a `@plugin::action` attribute** (already parsed by `statement()` in [grammar.cxy](file:///Users/dc/projects/mono-cxy/cxy-core/src/syntax/grammar.cxy#L1550-L1561) — zero grammar changes!), or
     - a `PluginActionExpr` whose registered action is `CXY_PLUGIN_PHASE_SEMA` (already skipped by `expandParsePlugins` at [expand.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/plugin/expand.cxy#L382-L384)).
   - New host query on `CxyPluginHost` (v3):
     - `lookupLocalType(callData, namePtr, nameLen, outTypeHandle: ^u64, outIsConst: ^bool)` → queries `BodyChecker`'s active lexical scope!
   - **Result for `@gpu::loop`**:
     ```cxy
     // Normal Cxy `for` loop — remove `@gpu::loop` and it's plain sequential Cxy!
     @gpu::loop
     for i in 16..n {
         y.[i] = y.[i] + alpha * gelu(x.[i])
     }

     // Nested 2D loop collapses onto a 2D GPU grid `(cols, rows)`:
     @gpu::loop(collapse: 2)
     for row in 0..rows {
         for col in 0..cols {
             d.[col * rows + row] = s.[row * cols + col]
         }
     }
     ```
     `BodyChecker` already knows the exact types of `alpha`, `x`, `y`, `s`, `d` in scope. The plugin discovers free variables in the loop body, resolves their types via `lookupLocalType(...)`, detects read-only vs mutated slices (`x` → `const`, `y` → writable), keeps the original `for` loop verbatim as the `!cxy_gpu.available()` CPU fallback, and isolates the loop body into an `IR_FUNC_ATTR_PLUGIN_ONLY` kernel function for GPU codegen!

---

### 4.3 Phase 3: `LOWER` — Skip-Lowering & Plugin-Owned Typed IR

This is the key bridge between Cxy's front-end and plugin backends. It requires minimal, surgical changes to [ir.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/ir.cxy) and [lower.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower.cxy):

1. **New `IrFunction` / `IrBlock` metadata** (2 fields on `IrFunction` in [ir.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/ir.cxy)):
   - `IR_FUNC_ATTR_PLUGIN_ONLY: u16 = 1.u16 << 13`:
     - Lowered normally to typed, monomorphized 3-address `IrFunction` (with full `IrTypeTable`, resolved struct layouts, folded `const`s, lowered `for`/`while`/`if`/`switch`, monomorphized generics like `saxpy__f32` and `saxpy__f16`).
     - **Skipped by `CEmitter`** ([c.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/codegen/c.cxy)) so it emits **zero** C code!
   - `pluginTag: IrPluginTag` (`pluginSpec: Name`, `tagKind: Name`, `tagArgs: strview`):
     - Preserves the `@__plugin_tag(...)` metadata directly on the monomorphized `IrFunction` (and `IrType` for `@gpu::struct`).

2. **Skip-Lowering Directive (`@__skip_lower` / `CXY_PLUGIN_PHASE_LOWER`)**:
   - **Block-level `@__skip_lower("gpu") { ... }`**:
     - During `lowerStmt` ([lower-stmt.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/lower-stmt.cxy)), if a `BlockStmt` carries `@__skip_lower(plugin)`, the lowerer checks whether a `LOWER` hook is registered for `plugin`:
       - `CXY_PLUGIN_LOWER_SKIP` → emits nothing (no-op) into CPU IR (e.g., skipping CPU body lowering of a `gpuOnly: true` block or a `@gpu::msl` stub).
       - `CXY_PLUGIN_LOWER_KEEP` → lowers normally.
       - `CXY_PLUGIN_LOWER_ISOLATE` → lowers the block into a standalone `IR_FUNC_ATTR_PLUGIN_ONLY` `IrFunction` attached to `IrModule`, leaving no CPU code at the call site!
   - **Intrinsic preservation in `PLUGIN_ONLY` functions**:
     - Inside an `IR_FUNC_ATTR_PLUGIN_ONLY` function, calls to declared GPU intrinsics (`gpu.tid`, `gpu.lid`, `gpu.gid`, `gpu.shared`, `gpu.barrier`, `gpu.sqrt`, etc.) lower cleanly to standard `IrExprTag.Call` / `IrExprTag.Member` nodes referencing their `DefId`/`Name` — so the plugin backend receives clean, typed, unambiguous IR calls instead of guessing from raw CST text!

3. **Shader Blob Placeholder (`__cxy_plugin_blob!("gpu", symbol)`)**:
   - Lowers to a read-only `IrGlobalVar` (`__cxy_pblob_<plugin>_<symbol>`) of type `(^const u8, u64)` (pointer + byte length) — or `string` for text shaders — whose initializer is filled in during Phase 4 (`CODEGEN`)!

---

### 4.4 Phase 4: `CODEGEN` — Whole-Program Plugin Backend & Artifact Emission

Runs once in [build.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/driver/commands/build.cxy#L58-L60) (and `test.cxy` / `run.cxy` via a shared `runCodegenPlugins(mod, db, diags)` helper) **between `lowerProgram` and `CEmitter.emit`**:

```
mod = lowerProgram(db, rootFid)
runCodegenPlugins(db.plugins, &mod, &codegenDiags)   // <-- NEW (no-op if no codegen plugins)
if codegenDiags.hasErrors() { emit diagnostics & abort }
CEmitter(mod, ...).emit(&bw)
compileCFileToBinary(...)
```

What a `CODEGEN` plugin receives via a flat, versioned C ABI (`CxyPluginCodegenCtx`):
- **Read-only IR inspection**:
  - Iterate `IrFunction`s tagged with this plugin (`funcCount`, `funcAt`, `funcBlock`, `blockStmt`, `funcExpr`, `funcVar`).
  - Query `IrType` definitions (`irTypeInfo`, `irTypeField` with exact `size`, `align`, `offset`, `elemType`).
  - Every `IrExpr` / `IrStmt` already carries `locFile`, `locLine`, `locCol` ([ir.cxy](file:///Users/dc/projects/mono-cxy/cxy-cxy/src/ir/ir.cxy#L107-L109)) so backend errors report **exact Cxy source locations**!
- **Artifact & build-graph outputs** (written directly onto `IrModule` before `CEmitter` & `compileCFileToBinary`):
  - `emitBlob(namePtr, nameLen, bytesPtr, bytesLen)` → fills the `__cxy_pblob_<plugin>_<name>` `IrGlobalVar` (emitted by `CEmitter` as `static const uint8_t __cxy_pblob_...[] = { ... };`).
  - `emitTextGlobal(namePtr, nameLen, textPtr, textLen)` → fills a `const char*` global (e.g., validated MSL source when AOT `.metallib` toolchain isn't installed).
  - `addNativeSource(pathPtr, pathLen)` → appends to `mod.nativeSources` (compiled alongside `.c` by `compileCFileToBinary`).
  - `addLinkLib(libPtr, libLen)` → appends to `mod.linkLibs` (e.g., `"framework:Metal"`, `"framework:Foundation"`, `"vulkan"`, `"cuda"`).
  - `addCDefine(defPtr, defLen)` → appends to `mod.cDefines`.
  - `diag(severity, span, msg)` → emits real Cxy diagnostics and aborts the build before invoking `cc` if any errors occurred!

### What This Unlocks for `cxy-gpu`
1. **True whole-program shader compilation**:
   - Collects all `IR_FUNC_ATTR_PLUGIN_ONLY` kernels (`saxpy__f32`, `saxpy__f16`, `matmulTiled`, `dotProduct`, `__gpu_for_1`), walks their IR call graphs to find the **exact** set of referenced `@gpu::device` functions and `@gpu::struct` types across **all imported modules** (zero leakage, zero order bugs!).
   - Translates monomorphized typed IR → MSL (or SPIR-V / PTX depending on target OS/flag!).
2. **Compile-time shader validation & AOT `.metallib`**:
   - On macOS with Xcode CLI: invokes `[MTLCreateSystemDefaultDevice() newLibraryWithSource:msl ...]` during `CODEGEN` to catch any MSL error (including inside `@gpu::msl`) at **`cxy build` time**!
   - When `xcrun metal` / `xcrun metallib` is available: compiles all kernels into **one single AOT `.metallib` binary blob** emitted via `emitBlob("gpu_metallib", bytes, len)` → runtime loads ONE precompiled `MTLLibrary` via `newLibraryWithData:` with **zero runtime JIT latency**!
   - Falls back transparently to `emitTextGlobal` + `newLibraryWithSource:` when `xcrun metal` isn't installed.
3. **Zero boilerplate in `src/gpu.cxy`**:
   - The `CODEGEN` plugin automatically registers `metal_rt.m` + `framework:Metal` + `framework:Foundation` on macOS (or `vulkan_rt.c` + `vulkan` on Linux) — backend selection becomes a compile-time target switch (`-DGPU_BACKEND=metal|vulkan|cpu`).

---

## 5. End-to-End Walkthrough: Generic Cross-Module Kernel + `@gpu::loop`

Consider a user program spanning two modules:

```cxy
// math.cxy
@gpu::struct @align(16)
pub struct ScaleCfg { alpha: f32 = 1.0, beta: f32 = 0.0, _p0: u32 = 0, _p1: u32 = 0 }

@gpu::device
pub func fma3[T](a: T, x: T, b: T): T => a * x + b
```

```cxy
// main.cxy
import { ScaleCfg, fma3 } from "./math.cxy"
import plugin "gpu" as gpu

@gpu::kernel
func affine[T](cfg: ScaleCfg, x: const [T], y: [T]): !void {
    var i = gpu.tid.x
    if i < y.len {
        y.[i] = fma3(cfg.alpha, x.[i], y.[i]) + cfg.beta
    }
}

func run(n: u64, alpha: f32, x: const [f32], y: [f32]): !void {
    affine[f32](ScaleCfg{ alpha: alpha, beta: 1.0.f32 }, x, y)

    // Plain Cxy loop — Sema infers captures (`alpha`, `x`, `y`) from lexical scope:
    @gpu::loop
    for i in 0..n {
        y.[i] = alpha * x.[i] + y.[i]
    }
}
```

### Trace Through the 5 Phases

1. **Parse (`CXY_PLUGIN_PHASE_PARSE`)**:
   - `math.cxy`: `@gpu::struct` → `@__plugin_tag("gpu", "struct") @align(16) pub struct ScaleCfg { ... }`. `@gpu::device` → `@__plugin_tag("gpu", "device") pub func fma3[T](...)`.
   - `main.cxy`: `@gpu::kernel` → splits into:
     - `@__plugin_tag("gpu", "kernel_ir", ...) func __gpu_ir_affine[T](...)` (device body, untouched Cxy), and
     - `func affine[T](...)` (host wrapper with CPU fallback + `cxy_gpu.dispatchBlob(__cxy_plugin_blob!("gpu", __gpu_ir_affine), ...)`).
   - `@gpu::loop for i in 0..n { ... }` is registered as `SEMA`, so `expandParsePlugins` leaves it untouched in the CST.
2. **Sema (`CXY_PLUGIN_PHASE_SEMA`)**:
   - Resolves `import { ScaleCfg, fma3 } from "./math.cxy"`.
   - Instantiates `affine[f32]` → triggers `gpu`'s decl sema hook:
     - Verifies `ScaleCfg` is POD via `typeLayout` (size=16, align=16, all scalar fields).
     - Verifies `fma3[f32]` is tagged `@__plugin_tag("gpu", "device")`.
     - Verifies `T = f32` is a legal GPU scalar (rejects `affine[String]` with a clear Cxy type error!).
   - Inside `run(...)`, `BodyChecker` hits `@gpu::loop for i in 0..n { ... }` → invokes `gpu`'s sema stmt hook:
     - Calls `lookupLocalType` for free vars `alpha` (`f32`), `x` (`const [f32]`), `y` (`[f32]`).
     - Keeps the original `for` loop as the CPU fallback and emits the isolated GPU dispatch path via `AstBuilder`!
3. **Lower (`CXY_PLUGIN_PHASE_LOWER`)**:
   - Lowers `affine[f32]`'s host wrapper into normal CPU IR.
   - Lowers `__gpu_ir_affine__f32`, `fma3__f32`, and `__gpu_loop_1` into `IR_FUNC_ATTR_PLUGIN_ONLY` `IrFunction`s (monomorphized, `const`s folded, `for` loops lowered, `ScaleCfg` layout resolved in `mod.types`).
   - If a kernel is `gpuOnly: true`, `@__skip_lower("gpu")` skips CPU fallback lowering completely.
4. **Codegen (`CXY_PLUGIN_PHASE_CODEGEN`)**:
   - `gpu` plugin receives `mod`, finds all `IR_FUNC_ATTR_PLUGIN_ONLY` functions tagged `"gpu"`, walks their IR call graphs (`__gpu_ir_affine__f32` → `fma3__f32` + `ScaleCfg`; `__gpu_loop_1`), and translates the 3-address IR into a single deduplicated MSL library.
   - Validates MSL at compile time (reporting any Metal error at the exact `locFile:locLine:locCol`!).
   - Emits the compiled `.metallib` (or validated MSL) into the `__cxy_pblob_gpu_*` globals and adds `metal_rt.m` + `framework:Metal` + `framework:Foundation` to `mod`.
5. **C Emit + Compile**:
   - `CEmitter` skips `IR_FUNC_ATTR_PLUGIN_ONLY` functions, emits the host C code + `static const uint8_t __cxy_pblob_gpu_*[]` blobs, and `cc` links the final binary.

---

## 6. Proposed ABI v3 Additions (`cxy-core/src/plugin/abi.cxy`)

All additions are **purely trailing** in `CxyPluginHost` — v2 fields are untouched:

```cxy
// New execution phases (additive to PARSE = 0, SEMA = 1)
pub const CXY_PLUGIN_PHASE_LOWER: u32   = 2 // Lowering control (skip / isolate / replace)
pub const CXY_PLUGIN_PHASE_CODEGEN: u32 = 3 // Whole-program IR backend & artifact emission

// Sema hook target kinds (default 0 = existing TypeMember hook for v2 compatibility)
pub const CXY_PLUGIN_SEMA_MEMBER: u32 = 0 // Struct/class member hook (existing v2)
pub const CXY_PLUGIN_SEMA_DECL: u32   = 1 // Tagged FuncDecl / StructDecl / ClassDecl validation
pub const CXY_PLUGIN_SEMA_EXPR: u32   = 2 // Statement / Expression rewrite inside BodyChecker

// Lowering directives returned by PHASE_LOWER hooks
pub const CXY_PLUGIN_LOWER_KEEP: u32    = 0 // Lower normally to CPU IR
pub const CXY_PLUGIN_LOWER_SKIP: u32    = 1 // Omit from CPU IR completely
pub const CXY_PLUGIN_LOWER_ISOLATE: u32 = 2 // Lower into IR_FUNC_ATTR_PLUGIN_ONLY IrFunction

// POD layout reflection (SEMA & CODEGEN)
pub struct CxyPluginLayoutInfo {
    size: u64 = 0
    align: u64 = 0
    isPod: bool = false
    isCopyable: bool = false
    _pad: [u8, 6] = [0.u8, 0, 0, 0, 0, 0]
}

// Flat read-only IR views for PHASE_CODEGEN (mirrors IrExpr/IrStmt/IrType POD fields)
pub struct CxyPluginIrFuncInfo { ... }
pub struct CxyPluginIrBlockInfo { ... }
pub struct CxyPluginIrStmtInfo { ... }
pub struct CxyPluginIrExprInfo { ... }
pub struct CxyPluginIrTypeInfo { ... }

// Appended to the end of `CxyPluginHost` (v3; null when apiVersion == 2):
//   registerSemaHook(hostData, name, semaKind, fn, userData) -> bool
//   registerLowerHook(hostData, tagName, fn, userData) -> bool
//   registerCodegenHook(hostData, fn, userData) -> bool
//   typeLayout(callData, typeHandle, out) -> bool
//   lookupLocalType(callData, namePtr, nameLen, outTypeHandle, outIsConst) -> bool
//   evalConstInt / evalConstFloat / evalConstStr(callData, ...) -> bool
//   irFuncCount / irFuncInfo / irBlockInfo / irStmtInfo / irExprInfo / irTypeInfo(...)
//   emitBlob(callData, symPtr, symLen, dataPtr, dataLen) -> bool
//   emitTextGlobal(callData, symPtr, symLen, textPtr, textLen) -> bool
//   addNativeSource(callData, pathPtr, pathLen) -> bool
//   addLinkLib(callData, libPtr, libLen) -> bool
//   addCDefine(callData, defPtr, defLen) -> bool
```

---

## 7. Beyond GPU: Other Plugins Enabled by This Architecture

| Plugin | `PARSE` | `SEMA` | `LOWER` | `CODEGEN` |
| :--- | :--- | :--- | :--- | :--- |
| **`cxy-gpu`** | Desugar `@gpu::*` & attach tags | Validate POD/device calls; infer `@gpu::loop` captures | Isolate device bodies (`PLUGIN_ONLY`); skip `gpuOnly` CPU paths | Lower IR → MSL/SPIR-V/PTX, compile/validate shaders, emit `.metallib` blob + link flags |
| **SQL / Query** | Desugar `sql::query { ... }` | Check parameter & row-mapping struct fields against query | Keep host call | Emit deduplicated prepared-statement table blob |
| **eBPF / WASM** | Mark `@bpf::prog` / `@wasm::export` | Validate restricted subset (bounded loops, no heap) | Isolate into `PLUGIN_ONLY` IR | Emit eBPF bytecode or `.wasm` binary blob embedded in executable |
| **Derive / RPC / OpenAPI** | Attach `@rpc::service` | Existing `SEMA_MEMBER` + `typeLayout` | Normal | Emit embedded OpenAPI JSON schema or binary wire-format descriptor |
| **`regex` / `cxyml2`** | Unchanged (v2) | Unchanged (v2) | Unchanged | Unchanged |

---

## 8. Incremental Implementation Plan (Non-Breaking)

Each phase ships independently with tests and leaves existing plugins green:

1. **Step A — ABI v3 + Metadata Attributes (`cxy-core` + `cxy-cxy`)**:
   - Accept v2 & v3 in `PluginManager`; append v3 fields to `CxyPluginHost`.
   - Preserve `@__plugin_tag(...)` and `@__skip_lower(...)` on `ItemTree`, `FuncSig`, `TypeDefSig`, and `IrFunction`.
2. **Step B — Sema Decl & Stmt/Expr Hooks (`src/sema/bodies.cxy`, `src/engine/db.cxy`)**:
   - Add `SEMA_DECL` (triggered on tagged decls + generic instantiations) with `typeLayout` & `resolveSymbol`.
   - Add `SEMA_STMT` / `SEMA_EXPR` inside `BodyChecker` with `lookupLocalType` (unlocks `@gpu::loop for i in ... { ... }`).
3. **Step C — Lower Skip & `PLUGIN_ONLY` IR (`src/ir/{ir,lower,lower-stmt}.cxy`, `src/codegen/c.cxy`)**:
   - Add `IR_FUNC_ATTR_PLUGIN_ONLY`, `@__skip_lower` handling, and `__cxy_plugin_blob!` placeholder globals.
   - Skip `IR_FUNC_ATTR_PLUGIN_ONLY` functions in `CEmitter`.
4. **Step D — Codegen Phase (`src/plugin/host.cxy`, `src/driver/commands/{build,test,run}.cxy`)**:
   - Wire `runCodegenPlugins` between `lowerProgram` and `CEmitter.emit` with read-only IR queries + `emitBlob` / `emitTextGlobal` / `addNativeSource` / `addLinkLib` / `diag`.
5. **Step E — Migrate `cxy-gpu` to the Full 4-Phase Pipeline**:
   - Move MSL codegen from `PARSE` → `CODEGEN` (reading monomorphized `IrFunction`s), remove plugin-global `g_gpuStructs`/`g_gpuDevices`, add cross-module + generic kernel tests, add compile-time Metal validation, and replace `gpu::for` with `@gpu::loop for i in ... { ... }`.
