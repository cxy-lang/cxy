# `gpu` Plugin — Seamless GPU Functions in Cxy (Design Exploration)

> **Status**: Design exploration (macOS / Apple Silicon Metal first, portable to Vulkan/SPIR-V, WebGPU/WGSL, and CUDA later).

This document explores a `gpu` compiler plugin (packaged as a standalone `cxy-gpu` package, like `cxyml`) where **GPU functions look, type-check, and call identically to ordinary Cxy functions**. No undeclared `grid` arguments at call sites, no manual `Device`/`Queue`/`Pipeline` ceremony, automatic CPU fallback unless `gpuOnly: true`, and `gpu::async` for coroutine-native GPU pipelines.

---

## 1. Core Principles

1. **1-to-1 Declared and Called Signatures**:
   - No magic undeclared parameters at call sites.
   - Inside a kernel, `gpu.tid`, `gpu.lid`, `gpu.gid` are built-in intrinsics (just like `currentTask!()` inside `@task`), not function parameters.
   - Launch geometry (`grid`) is **automatically inferred** from the single mutable output slice (`&[T]`) for 1D kernels, or declared explicitly in terms of the function's own parameters via `@gpu::kernel(grid: (m, n))` for 2D/3D/multi-output kernels.
2. **One Function, GPU or CPU**:
   - Unless `gpuOnly: true` is set, the plugin automatically generates an `if !gpu::available()` CPU fallback loop from the same function body.
   - Both plain Cxy slices (`&const [T]`, `&[T]`) and unified-memory `GpuBuf[T]` work with the exact same function signature (`GpuBuf[T]` gives zero-copy execution on Apple Silicon).
3. **Sync by Default, `gpu::async` for Async Pipelines**:
   - Calling `saxpy(a, x, y)` directly executes synchronously.
   - Wrapping a call or a multi-kernel block in `gpu::async(...)` / `gpu::async { ... }` plumbs `@async` / `@task`, batches every kernel in the block into a **single Metal command buffer**, keeps intermediate buffers resident on GPU, and returns a standard `Task[T]`.
4. **Raw MSL Escape Hatch (`@gpu::msl`)**:
   - Drop down to hand-tuned Metal Shading Language (e.g. `simdgroup_matrix`) on a normal Cxy signature while keeping compile-time `xcrun metal` validation and the same generated host call.

---

## 2. Example 1 — `saxpy` (Exact Signature, Zero Boilerplate)

```cxy
import plugin "gpu" as gpu

// Single mutable output slice `y: &[f32]` -> plugin infers `grid = y.len` automatically!
// `gpu.tid` is a kernel intrinsic (no extra param in the signature).
@gpu::kernel
func saxpy(a: f32, x: &const [f32], y: &[f32]): void {
    var i = gpu.tid.x
    if i < y.len {
        y.[i] = a * x.[i] + y.[i]
    }
}

func main(): !void {
    var x = Vector[f32](...)
    var y = Vector[f32](...)

    // Synchronous call — signature matches declaration 1-to-1!
    // Runs on Metal GPU if available, or auto-generated CPU loop otherwise.
    saxpy(2.5.f32, x.slice(), y.slice())

    // Asynchronous call via `gpu::async` — returns a standard `Task[void]`!
    var job = gpu::async(saxpy(2.5.f32, x.slice(), y.slice()))
    job.join()

    println("y[10] = ", y.[10])
}
```

### How Grid Inference Works (No Undeclared Call Args)

| Case | Declaration | Inferred Grid |
|---|---|---|
| Single mutable slice `&[T]` | `@gpu::kernel func saxpy(a: f32, x: &const [f32], y: &[f32])` | `Grid.linear(y.len)` |
| Single read-only slice (reduction) | `@gpu::reduce(op: +) func sum(x: &const [f32]): f32` | `Grid.linear(x.len)` |
| Multiple mutable slices | `@gpu::kernel(grid: out1.len) func split(src: &const [f32], out1: &[f32], out2: &[f32])` | `Grid.linear(out1.len)` |
| 2D / 3D kernels | `@gpu::kernel(grid: (m, n), block: (16, 16)) func matmul(m: u32, n: u32, k: u32, ...)` | `Grid.dim2(m, n)` with `16×16` threadgroups |
| Ambiguous (no `&[T]` or >1 `&[T]` without `grid:`) | Compile-time plugin diagnostic | Tells you to add `grid: ...` on `@gpu::kernel(...)` |

### What the `gpu` plugin generates behind the scenes for `saxpy`

1. **Compiled Metal shader** (transpiled to MSL and compiled to `.metallib` via `xcrun metal`, embedded as bytes):
   ```metal
   #include <metal_stdlib>
   using namespace metal;

   struct __cxy_saxpy_args {
       float a;
       uint64_t x_len;
       uint64_t y_len;
   };

   kernel void saxpy(
       constant __cxy_saxpy_args &__args [[buffer(0)]],
       device const float *x [[buffer(1)]],
       device float *y [[buffer(2)]],
       uint3 __tid [[thread_position_in_grid]]
   ) {
       uint i = __tid.x;
       if (i < __args.y_len) {
           y[i] = ((__args.a * x[i]) + y[i]);
       }
   }
   ```
2. **Generated host function** (same exact signature as declared!) + internal async/batched entry point used by `gpu::async`:
   ```cxy
   const __gpu_lib_saxpy: [u8, 4128] = [0x4d, 0x54, 0x4c, 0x42, ...] // "MTLB"

   func saxpy(a: f32, x: &const [f32], y: &[f32]): !void {
       if !gpu::available() {
           for __gx in 0..y.len {
               var i = __gx
               if i < y.len { y.[i] = a * x.[i] + y.[i] }
           }
           return
       }
       var __batch = gpu.activeBatchOrNew()
       var __bx = __batch.mapReadOnly(x)
       var __by = __batch.mapReadWrite(y)
       var __args = __cxy_saxpy_args{ a: a, x_len: x.len, y_len: y.len }
       __batch.encode("saxpy".s, __gpu_lib_saxpy, gpu.Grid.linear(y.len), &__args, [__bx, __by])
       if __batch.isAutoOwned() {
           __batch.commitSync()
           __by.syncBackIfStaged(y)
       }
   }
   ```

Notice that `gpu.activeBatchOrNew()` trick:
- Called standalone (`saxpy(a, x, y)`): submits & waits immediately (`commitSync()`).
- Called inside `gpu::async { ... }`: encodes into the block's shared Metal command buffer with **zero intermediate syncs**, and commits once asynchronously at the end of the block!

---

## 3. `gpu::async` — Coroutine-Native GPU Pipelines

Because `gpu::async` is a plugin expression that sees the **entire block of code to process**, it can do much more than a bare `@async`:

```cxy
// Single kernel launched asynchronously -> returns `Task[void]`
var t1 = gpu::async(saxpy(2.5.f32, x.slice(), y.slice()))

// Multi-kernel pipeline -> ONE Metal command buffer, ONE submission, ONE coroutine suspend!
// Intermediate buffer `tmp` stays resident on GPU between `normalize` and `saxpy`
// without bouncing back to CPU memory.
var t2 = gpu::async {
    normalize(x, &tmp)
    saxpy(2.5.f32, tmp, &y)
    relu(&y)
}

// Do CPU work or other coroutines concurrently while the GPU executes the pipeline
doOtherWork()

// Suspend until Metal signals completion (via `addCompletedHandler` -> `task.wake()`)
t2.join()
```

### What `gpu::async` does under the hood
1. Synthesizes an internal `@task` function wrapping the block (and plumbs `@async` at the call site, returning a standard `Task[T]`).
2. Opens a scoped `gpu.Batch` (`MTLCommandBuffer`) for the coroutine so every `@gpu::kernel` call inside encodes onto the same command buffer.
3. Deduplicates buffer mappings (`tmp` is mapped once for the whole batch and only synced back if read on CPU after the batch).
4. Submits once with `commitAndAwait()` (Metal's `addCompletedHandler` calls `task.wake()`, parking only this coroutine without blocking an OS thread).
5. If `!gpu::available()`, runs the CPU fallback paths cleanly inside the task (or raises `GpuUnavailableError` if any kernel in the block is `gpuOnly: true`).

---

## 4. More Features That Fit Cxy Naturally

### 4.1 Built-in Reductions (`@gpu::reduce`)

Scalar reductions (`sum`, `dot`, `max`, `min`) are everywhere in ML, search, and analytics, and painful to hand-write in Metal. With `@gpu::reduce(op: + | * | min | max)`:

```cxy
// Grid inferred from `a.len`; plugin generates SIMDgroup + threadgroup tree reduction
// in MSL, AND a plain accumulator loop for the CPU fallback!
@gpu::reduce(op: +)
func dotProduct(a: &const [f32], b: &const [f32]): f32 {
    var i = gpu.tid.x
    return a.[i] * b.[i]
}

// Returns `f32` directly — no output buffer allocation needed by the caller!
var score = dotProduct(q.slice(), doc.slice())

// Or async (returns `Task[f32]`):
var scoreTask = gpu::async(dotProduct(q.slice(), doc.slice()))
var s = scoreTask.join()
```

### 4.2 Inline Parallel Loops (`gpu::for`)

When you don't even want to name a separate function:

```cxy
// Plugin captures `scale`, `bias`, `data`, synthesizes an anonymous MSL kernel,
// and falls back to an ordinary `for` loop if `!gpu::available()` or `data.len < 4096`.
gpu::for i in 0..data.len {
    data.[i] = gpu.max(0.0.f32, data.[i] * scale + bias)
}
```

### 4.3 Shared POD Structs & Cosine Similarity

```cxy
@align(16)
struct SearchParams {
    dim: u32 = 0
    count: u32 = 0
    queryNorm: f32 = 1.0
    _pad: u32 = 0
}

// Grid inferred from single mutable output slice `scores: &[f32]`.
// `minElems: 256` keeps tiny queries on CPU automatically!
@gpu::kernel(minElems: 256)
func cosineScores(
    params: SearchParams,
    query: &const [f32],
    corpus: &const [f32],
    scores: &[f32]
): void {
    var row = gpu.tid.x
    if row >= params.count { return }

    var base = row * params.dim
    var dot = 0.0.f32
    var normSq = 0.0.f32
    for d in 0..params.dim {
        var v = corpus.[base + d]
        dot += query.[d] * v
        normSq += v * v
    }
    var denom = params.queryNorm * gpu.sqrt(normSq)
    scores.[row] = denom > 0.0.f32 ? dot / denom : 0.0.f32
}

// Call matches the signature 1-to-1:
var scores = gpu.alloc[f32](<u64>count) // Apple Silicon unified memory (zero-copy!)
cosineScores(params, queryBuf, corpusBuf, &scores)
```

### 4.4 2D Tiled Matmul (`grid:` + `block:` on Attribute, `gpuOnly: true`)

```cxy
const TILE: u32 = 16

@gpu::kernel(grid: (m, n), block: (16, 16), gpuOnly: true)
func matmulTiled(
    m: u32, n: u32, k: u32,
    a: &const [f32],
    b: &const [f32],
    c: &[f32]
): void {
    var tileA = gpu.shared[f32, 16, 16]()
    var tileB = gpu.shared[f32, 16, 16]()

    var row = gpu.gid.y * TILE + gpu.lid.y
    var col = gpu.gid.x * TILE + gpu.lid.x
    var acc = 0.0.f32

    var t = 0.u32
    while t < (k + TILE - 1) / TILE {
        var aCol = t * TILE + gpu.lid.x
        var bRow = t * TILE + gpu.lid.y
        tileA.[gpu.lid.y].[gpu.lid.x] = (row < m && aCol < k) ? a.[row * k + aCol] : 0.0.f32
        tileB.[gpu.lid.y].[gpu.lid.x] = (bRow < k && col < n) ? b.[bRow * n + col] : 0.0.f32
        gpu.barrier()

        for i in 0..TILE {
            acc += tileA.[gpu.lid.y].[i] * tileB.[i].[gpu.lid.x]
        }
        gpu.barrier()
        t += 1
    }
    if row < m && col < n { c.[row * n + col] = acc }
}

// Still called with its exact declared signature!
matmulTiled(M, N, K, aBuf, bBuf, &cBuf)
```

### 4.5 `@gpu::api` — Host Functions with Custom CPU/GPU Branches

When you want a hand-written CPU algorithm (rather than a per-thread loop) or want the plugin to preprocess a host orchestration function (`isAsync: true` → `@task`, `gpuOnly: true` → disable CPU path):

```cxy
@gpu::api(isAsync: true)
func embedSearch(query: &const [f32], corpus: &const [f32], scores: &[f32], dim: u32): !void {
    if !gpu::available() {
        cpuSimdCosine(query, corpus, scores, dim)
        return
    }
    var params = SearchParams{ dim: dim, count: <u32>scores.len, queryNorm: 1.0 }
    cosineScores(params, query, corpus, scores)
}
```

### 4.6 Raw MSL Escape Hatch (`@gpu::msl`)

```cxy
@gpu::msl(grid: out.len, source: """
    #include <metal_stdlib>
    using namespace metal;
    kernel void rmsNorm(
        constant float &eps         [[buffer(0)]],
        device const float *x       [[buffer(1)]],
        device const float *w       [[buffer(2)]],
        device float *out           [[buffer(3)]],
        uint tid                    [[thread_position_in_grid]],
        uint simd_size              [[threads_per_simdgroup]]
    ) {
        float v = x[tid];
        float ss = simd_sum(v * v) / float(simd_size);
        out[tid] = v * rsqrt(ss + eps) * w[tid];
    }
""")
func rmsNorm(eps: f32, x: &const [f32], w: &const [f32], out: &[f32]): void

// Called with exact signature (sync or via `gpu::async`):
rmsNorm(1e-5.f32, xBuf, wBuf, &outBuf)
```

### 4.7 Zero-Copy Unified Memory (`GpuBuf[T]`) + Compile-Time Pruning

- `var buf = gpu.alloc[f32](n)` allocates `MTLResourceStorageModeShared` memory on Apple Silicon.
- `GpuBuf[T]` coerces/slices directly into `&[T]` / `&const [T]`, and the runtime checks whether a slice pointer belongs to a known `GpuBuf` allocation (via a lightweight address table) — so **passing `buf` to any `@gpu::kernel` is 100% zero-copy** without needing separate `GpuBuf` overloads!
- Building with `-D GPU_DISABLE=1` constant-folds `gpu::available()` to `false`, prunes all Metal code & linkage, and runs non-`gpuOnly` kernels purely on CPU.

---

## 5. Summary of Attribute Options

| Attribute | Options | Purpose |
|---|---|---|
| `@gpu::kernel(...)` | `grid`, `block`, `gpuOnly`, `isAsync`, `minElems`, `cpuThreads`, `trace` | Transpile Cxy body → MSL (+ auto CPU fallback unless `gpuOnly: true`) |
| `@gpu::reduce(...)` | `op` (`+`, `*`, `min`, `max`), `grid`, `gpuOnly`, `isAsync`, `minElems` | Parallel GPU reduction returning a scalar value (+ CPU fallback) |
| `@gpu::api(...)` | `isAsync`, `gpuOnly`, `trace` | Host-side GPU orchestration (`isAsync: true` → `@task`, `gpuOnly: true` → forbid CPU fallback) |
| `@gpu::msl(...)` | `source`, `grid`, `block`, `isAsync` | Raw MSL kernel on a typed Cxy signature (always `gpuOnly: true`, validated with `xcrun metal`) |
| `@gpu::device` | — | Device helper function callable from `@gpu::kernel` / `@gpu::reduce` (and CPU fallback!) |
| `gpu::async(...)` / `gpu::async { ... }` | — | Plumbs `@async`/`@task`, batches kernels into 1 command buffer, returns `Task[T]` |
| `gpu::for i in a..b { ... }` | — | Inline anonymous GPU parallel loop with automatic CPU fallback |

---

## 6. Cxy-Subset Rules for `@gpu::kernel` / `@gpu::reduce`

| Allowed | Rejected (compile-time plugin diagnostic) |
|---|---|
| `bool`, `i8..i64`, `u8..u64`, `gpu.f16`, `f32`, `vec2/3/4`, `mat2/3/4` | `f64` (warning/error on Metal), `String`, `Vector`, classes |
| POD `struct`s (flat value fields, checked alignment) | Heap allocation, class constructors, `deinit` |
| Buffer slices `&const [T]`, `&[T]` | Raw host pointers, recursion, closures / fn pointers |
| Fixed arrays `[T, N]`, `gpu.shared[T, ...]` (requires `gpuOnly: true`) | Exceptions (`!T`, `raise`, `catch`), nested `@async` |
| `if`/`else`, `while`, `for i in a..b`, `switch`, `break`/`continue`, `return` | Dynamic dispatch / virtual methods / `interface` calls |
| Math & atomics (`gpu.sqrt`, `gpu.fma`, `gpu.atomicAdd`, `gpu.barrier`, `gpu.simdSum`) | I/O (`println`, syscalls) |
| `@gpu::device` helper functions | Calling arbitrary host functions |

---

## 7. Architecture & Prerequisites

### Standalone Package Layout (`cxy-gpu`)

```
cxy-gpu/
├── Cxyfile.yaml             # Builds plugin (`cxy build --plugin`) + links Metal
├── index.cxy                # Public API: alloc[T], GpuBuf[T], available(), math intrinsics
├── src/
│   ├── device.cxy           # Default Device/Queue singleton, Pipeline cache, `available()`
│   ├── batch.cxy            # Scoped command buffer (`activeBatchOrNew`), buffer deduplication
│   ├── buffer.cxy           # GpuBuf[T] (unified memory) + zero-copy pointer registry + staging
│   ├── types.cxy            # vec2/3/4, mat4, f16, Grid
│   └── backend/
│       └── metal.cxy        # Bindings to native/metal_rt.h + coro Task.wake hook
├── native/
│   ├── metal_rt.h           # ~15 flat C functions (backend-agnostic C ABI)
│   └── metal_rt.m           # ~250 lines Obj-C ARC (-framework Metal -framework Foundation)
└── plugin/
    ├── index.cxy            # Plugin entry (`@gpu::kernel`, `@gpu::reduce`, `@gpu::api`, `@gpu::msl`, `gpu::async`, `gpu::for`)
    ├── subset.cxy           # AST validator, grid inference, CPU-compatibility checker
    ├── emit_msl.cxy         # Cxy AST -> Metal Shading Language emitter
    ├── emit_cpu.cxy         # Cxy AST -> automatic CPU fallback emitter
    ├── metallib.cxy         # Compile-time `xcrun metal` + `metallib` invocation
    └── codegen_host.cxy     # Rewrites decorated `func` + `gpu::async` blocks via AstBuilder
```

### Small Prerequisites in `cxy-core` / `cxy-cxy`

1. **Declaration-attribute plugin hooks (`@plugin::action` / `@plugin::action(args...)`)**:
   - `cxy-core` (`src/syntax/grammar.cxy:237-243`) already parses `@name::action`; removing 1 early `return` after `DColon` enables `@name::action(grid: (m, n), gpuOnly: true)`.
   - Wire declaration-attribute dispatch in `src/plugin/expand.cxy` (and Sema plugin dispatch) so `@plugin::action(...)` receives the attribute args + decorated `FuncDecl`/`StructDecl` AST and splices the emitted AST in place.
2. **Block argument support for `gpu::async { ... }` / `gpu::for`**:
   - Allow `plugin::action { ... }` (or `plugin::action(...)`) to receive a raw `BlockStmt` AST in `src/plugin/expand.cxy`.
3. **Objective-C `.m` files + `-framework` flags**:
   - Verify `src/codegen/c.cxy` passes `@__cc "./native/metal_rt.m"` and `-framework Metal -framework Foundation` cleanly on macOS.

### Multi-Backend Path (Future)

Because `subset.cxy` validates a backend-neutral GPU AST, adding future backends only swaps the emitter + native shim:
- **macOS / iOS**: `emit_msl.cxy` → Metal (`native/metal_rt.m`)
- **Linux / Windows**: `emit_wgsl.cxy` → WebGPU (`wgpu-native`) or `emit_spirv.cxy` → Vulkan Compute
- **NVIDIA**: `emit_cuda.cxy` → PTX / NVRTC (`libcuda` / `libnvrtc`)

### Phased Rollout

- **Phase 0 — `@plugin::action(...)` Attribute Hooks in `cxy-core` / `cxy-cxy`** (~1 day)
- **Phase 1 — Metal Runtime + `@gpu::msl` + `gpu::async`** (~2–3 days)
- **Phase 2 — `@gpu::kernel` (Cxy → MSL + Grid Inference + Auto CPU Fallback)** (~1 week)
- **Phase 3 — `@gpu::reduce`, `gpu::for`, `@gpu::api`, Shared POD Structs & `@gpu::device`**
- **Phase 4 — Graphics (`@gpu::vertex`, `@gpu::fragment`) & Portable Backends (Vulkan/WGSL/CUDA)**
