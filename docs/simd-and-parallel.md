# SIMD, Low-Precision Floats, Threads, and `@parallel for`

Cxy provides first-class CPU vectorization, native half-precision floats (`f16` / `bf16`), coroutine-aware OS worker thread pools (`stdlib/thread.cxy`), and structured data-parallel loops (`stdlib/parallel.cxy` + `@parallel for`).

---

## 1. Native `f16` & `bf16` Primitives

Both IEEE 754 binary16 (`f16`, lowered to `_Float16`) and bfloat16 (`bf16`, lowered to `__bf16`) are built-in 2-byte primitive types:

```cxy
var a = 1.5.f16
var b: bf16 = <bf16>3.25.f32
var wide: f32 = <f32>a + <f32>b
assert!(sizeof!(#f16) == 2 && sizeof!(#bf16) == 2)
```

---

## 2. Performance Attributes & `--target-cpu`

- **`@noalias`** on pointer parameters emits C `__restrict__` so Clang/GCC can vectorize without alias checks.
- **`@fastmath`** on functions enables FMA contraction and relaxed floating-point reassociation (`#pragma clang fp contract(fast)` / `float_control(precise, off)` on Clang, `optimize("fast-math")` on GCC).
- **`--target-cpu=<cpu>`** (CLI flag on `cxy build` / `cxy test` / `cxy package build`, or `target-cpu: native` in `Cxyfile.yaml`) passes `-mcpu=<cpu>` on ARM64 and `-march=<cpu>` on x86_64.
- **Comptime SIMD feature defines** automatically exposed on ARM64:
  - `__ARM_NEON__`
  - `__ARM_FEATURE_DOTPROD__` (when `--target-cpu` / Apple Silicon supports `sdot`)
  - `__ARM_FEATURE_FP16_VECTOR_ARITHMETIC__`

```cxy
@fastmath
pub func saxpy(a: f32, @noalias x: ^const f32, @noalias y: ^f32, n: u64): void {
    for i in 0..n {
        y.[i] = a * x.[i] + y.[i]
    }
}
```

---

## 3. First-Class `Simd[T, N]` & `stdlib/simd.cxy`

`Simd[T, N]` is a fixed-width SIMD vector of `N` lanes (power of two, `2..=64`) of element type `T` (`i8..i64`, `u8..u64`, `f16`, `bf16`, `f32`, `f64`). Codegen is 100% headerless (no `<arm_neon.h>` / `<immintrin.h>` collisions), lowering directly to Clang/GCC `ext_vector_type`, `__builtin_elementwise_*`, `__builtin_reduce_*`, `__builtin_convertvector`, and ARM64 `sdot` inline assembly.

### Vector Constructors & Memory Ops

| Operation | Description |
|---|---|
| `Simd[T, N](e0, e1, ...)` | Lane-by-lane construction |
| `Simd[T, N].splat(v)` | Broadcast scalar `v` to all lanes |
| `Simd[T, N].zero()` | All-zero vector |
| `Simd[T, N].load(ptr)` / `.loadUnaligned(ptr)` | Load `N` contiguous lanes from `^const T` |
| `v.store(ptr)` / `v.storeUnaligned(ptr)` | Store `N` lanes to `^T` |
| `v.[i]` | Read/write individual lane `i` |
| `<Simd[U, N]>v` | Lane-wise numeric cast (e.g. `Simd[f16, 4]` → `Simd[f32, 4]`) |
| `+`, `-`, `*`, `/`, `==`, `<`, `>`, ... | Lane-wise arithmetic & comparisons |

### `stdlib/simd.cxy` Helpers & Kernels

```cxy
import {
    hasNeon, hasDotProd, hasFp16Vec,
    fma, min, max, abs, sqrt, select,
    reduceAdd, reduceMax, reduceMin,
    dotI8, prefetch,
    dotF32, dotF16, dotBF16, dotQ8, sumF32, maxF32
} from "stdlib/simd.cxy"

var a = Simd[f32, 4](1.0.f32, 2.0.f32, 3.0.f32, 4.0.f32)
var b = Simd[f32, 4].splat(2.0.f32)
var total = reduceAdd(fma(a, b, Simd[f32, 4].splat(1.0.f32))) // 24.0
```

Compile with `--target-cpu=native -O 3` for full NEON / AVX2 / FMA / `sdot` codegen.

---

## 4. Threads & Coroutine-Aware `ThreadPool` (`stdlib/thread.cxy`)

`stdlib/thread.cxy` requires **`-D __CXY_THREADS_ENABLED__`** (importing it without the define fails at compile time with a clear diagnostic).

### Design Highlights
- **Every thread uses `launch`**: Every worker owns a thread-local `CoroutineScheduler` and tears down cleanly when it exits.
- **Coroutine-aware sync only**: `ThreadPool` synchronizes exclusively via `coro.Mutex`, `coro.ConditionVariable`, `coro.WaitGroup`, and `Atomic` — calling `submit`, `waitIdle`, `offload`, or `dispatchRange` from inside a `@task` suspends the coroutine without blocking its event loop.
- **Fallible construction**: `ThreadPool.create(numWorkers: u64 = 0): !ThreadPool` raises `ThreadError` if spawning any worker fails, automatically shutting down already-started workers via `defer!`.
- **Closure freelist**: `stdlib/native/thread/thread.c` maintains a 64-slot lock-free freelist for `launch` closures ≤ 64 bytes (disable with `-DCXY_THREAD_CLOSURE_POOL_DISABLE`).

### Example

```cxy
import { ThreadPool, defaultThreadPool, cpuCount } from "stdlib/thread.cxy"
import { Atomic, MemoryOrder } from "stdlib/atomic.cxy"
import "stdlib/coro.cxy"

@task
func offloadWork(x: i64): !i64 {
    var pool = defaultThreadPool()
    // Runs on a worker thread while keeping this coroutine's event loop responsive:
    return pool.offload[i64](() => x * 2)
}

func main(): !void {
    println("cores: ", cpuCount())

    var pool = ThreadPool.create(4)
    var total = Atomic[i64](0)
    var tPtr = ptrof total

    for i in 1.i64..=100.i64 {
        var v = i
        pool.submit(() => {
            tPtr.fetchAdd(v, MemoryOrder.Relaxed)
        })
    }
    pool.waitIdle()
    println("sum = ", total.load(MemoryOrder.Acquire))

    var t = @async offloadWork(21)
    println("offloaded = ", t.join())
}
```

### Capture Aliases & Borrowed Class Captures
Both `launch` and closures support explicit capture lists `|a, &b, &&c, &this, alias: expr, &|`:
- `|self: &pool, wid|` evaluates `&pool` in the enclosing scope and binds `self: &ThreadPool` inside the worker (zero RC increment, no retain cycle).
- `|&this|` borrows the enclosing `class` pointer directly (`IrTypeCategory.Reference`).
- `|&&fn, &wg|` moves `fn` into the closure environment and borrows `wg`.

---

## 5. Multi-Core Loops: `@parallel for` & `stdlib/parallel.cxy`

Importing `"stdlib/parallel.cxy"` activates the `@parallel` loop attribute via `@[__override_builtin("__parallel_for")]` and exposes `parallelFor`, `parallelForChunked`, and `cpuCount`.

- With `-D __CXY_THREADS_ENABLED__`, dispatches lock-free chunks across `defaultThreadPool()`.
- Without `-D __CXY_THREADS_ENABLED__`, executes cleanly inline on the calling thread with zero threading overhead.
- Nested `@parallel for` calls inside pool workers execute inline (deadlock-free).

```cxy
import "stdlib/parallel.cxy"
import { dotF32 } from "stdlib/simd.cxy"

func matvec(w: ^const f32, x: ^const f32, y: ^f32, rows: u64, cols: u64): void {
    // Lowers directly to a tight chunked closure (no per-element indirect call):
    @parallel(chunk: 16) for r in 0..rows {
        y.[r] = dotF32(w + <u64>r * cols, x, cols)
    }
}

func filteredSquares(out: ^i64, n: u64, chunkSz: u64, maxThreads: u64): void {
    @parallel(chunk: chunkSz, threads: maxThreads) for i in 0..=n {
        if i % 2 == 1 { continue }
        out.[i] = i * i
    }
}
```

### `@parallel` Rules
- Requires a numeric range (`0..n`, `start..end`, `start..=end`).
- Optional arguments: `chunk: <u64 expr>`, `threads: <u64 expr>` (positional `(chunk, threads)` also accepted; `0` = auto).
- `continue` is allowed; `return`, `raise`, and `break` exiting the `@parallel` loop are rejected at compile time (inner loops may still use `break`).
- Outer variables referenced in the loop body are captured automatically by reference (`|&|`), which is safe because `@parallel` is a fork-join barrier.
