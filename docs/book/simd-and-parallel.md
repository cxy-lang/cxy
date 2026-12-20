# SIMD, Half-Precision Floats, and Parallelism

Cxy has built-in support for high-throughput numerical and multi-core code:
native 16-bit floats (`f16` and `bf16`), portable fixed-width SIMD vectors
(`Simd[T, N]`), compiler optimization hints (`@noalias`, `@fastmath`),
data-parallel loops (`@parallel for`), and coroutine-aware OS thread pools
(`ThreadPool`).

## Half-precision floats (`f16` and `bf16`)

Cxy provides two built-in 2-byte floating-point types alongside `f32` and `f64`:

- **`f16`** (IEEE 754 binary16): 5-bit exponent, 10-bit significand — higher
  precision over a narrower numeric range, common in graphics and audio.
- **`bf16`** (bfloat16): 8-bit exponent, 7-bit significand — matches `f32`'s
  dynamic range at half the memory footprint, common in machine learning.

```cxy
var a = 1.5.f16
var b = 2.25.f16
var sum = a + b                       // f16 arithmetic

var w: bf16 = <bf16>3.25.f32          // explicit narrowing cast
var wide: f32 = <f32>sum + <f32>w     // widen to f32 for accumulation

assert!(sizeof!(#f16) == 2 && sizeof!(#bf16) == 2)
```

For large dot products and reductions, prefer loading `f16` / `bf16` values from
memory and widening to `f32` for accumulation so rounding error does not build
up.

## Portable SIMD vectors (`Simd[T, N]` and `stdlib/simd.cxy`)

`Simd[T, N]` is a built-in fixed-width vector holding `N` lanes (any power of
two from `2` to `64`) of element type `T` (`i8`..`i64`, `u8`..`u64`, `f16`,
`bf16`, `f32`, or `f64`). It compiles to native hardware instructions (NEON on
ARM64, AVX2/AVX-512/FMA on x86_64) with portable fallbacks.

### Core `Simd[T, N]` operations

| Operation | Meaning |
| --- | --- |
| `Simd[T, N](e0, e1, ...)` | construct a vector lane by lane |
| `Simd[T, N].splat(v)` | broadcast scalar `v` to every lane |
| `Simd[T, N].zero()` | all-zero vector |
| `Simd[T, N].load(ptr)` | aligned load of `N` lanes from `^const T` |
| `Simd[T, N].loadUnaligned(ptr)` | unaligned load of `N` lanes from `^const T` |
| `v.store(ptr)` / `v.storeUnaligned(ptr)` | aligned or unaligned store of `N` lanes to `^T` |
| `v.[i]` | read or write lane `i` |
| `v.len` / `v.lanes()` | number of lanes (`N`) |
| `<Simd[U, N]>v` | lane-wise numeric cast (e.g. `Simd[f16, 4]` to `Simd[f32, 4]`) |
| `+`, `-`, `*`, `/`, `==`, `<`, `>`, ... | lane-wise arithmetic, scalar-vector ops, and comparisons |

### Helpers and kernels in `stdlib/simd.cxy`

`stdlib/simd.cxy` adds portable SIMD math, horizontal reductions, quantized dot
products, cache prefetching, and ready-to-use numeric kernels:

- **Lane-wise math:** `fma(a, b, c)`, `min(a, b)`, `max(a, b)`, `abs(v)`,
  `sqrt(v)`, `select(mask, a, b)`
- **Horizontal reductions:** `reduceAdd(v)` (also `v.reduceAdd()`),
  `reduceMax(v)`, `reduceMin(v)`
- **Quantized & cache helpers:** `dotI8(a, b, acc)` (4 groups of 4 `i8 * i8`
  products accumulated into `Simd[i32, 4]`, using hardware dot-product
  instructions when available) and `prefetch(ptr)`
- **Ready-to-use kernels:** `dotF32`, `dotF16`, `dotBF16`, `dotQ8`, `sumF32`,
  `maxF32`
- **Target feature queries:** `hasNeon()`, `hasDotProd()`, `hasFp16Vec()`

```cxy
import {
    fma, select, reduceAdd, dotF32
} from "stdlib/simd.cxy"

func reluScale(@noalias dst: ^f32, @noalias src: ^const f32, n: u64, scale: f32): void {
    var vZero = Simd[f32, 4].zero()
    var vScale = Simd[f32, 4].splat(scale)
    var i = 0.u64

    // Process 4 lanes at a time
    while i + 4 <= n {
        var v = Simd[f32, 4].loadUnaligned(src + i)
        var pos = select(v > vZero, v, vZero)
        (pos * vScale).storeUnaligned(dst + i)
        i += 4
    }

    // Scalar tail for remaining elements
    while i < n {
        var x = src.[i]
        dst.[i] = x > 0.0.f32 ? x * scale : 0.0.f32
        i += 1
    }
}
```

A quick example using `fma` and `reduceAdd`:

```cxy
var a = Simd[f32, 4](1.0.f32, 2.0.f32, 3.0.f32, 4.0.f32)
var b = Simd[f32, 4].splat(2.0.f32)
var total = reduceAdd(fma(a, b, Simd[f32, 4].splat(1.0.f32))) // 24.0
```

## Performance attributes and compiler flags

Even ordinary scalar loops benefit heavily from telling the compiler about
aliasing, floating-point rules, and your target CPU:

- **`@noalias`** on pointer parameters promises that the pointer does not
  overlap other pointers passed to the function. This lets the optimizer keep
  values in registers and auto-vectorize loops without runtime overlap checks.
- **`@fastmath`** on a function allows fused multiply-add (FMA) contraction and
  floating-point reassociation. Avoid it in routines that rely on strict IEEE
  `NaN`, `-0.0`, or exact rounding order.
- **`-O 3`** turns on full optimization.
- **`--target-cpu native`** (or `--target-cpu=<cpu>`, or `target-cpu: native` in
  `Cxyfile.yaml`) enables instructions available on your machine — such as ARM64
  NEON, `dotprod`, and FP16 vector arithmetic on Apple Silicon, or AVX2/FMA on
  x86_64.

```cxy
@fastmath
pub func saxpy(a: f32, @noalias x: ^const f32, @noalias y: ^f32, n: u64): void {
    for i in 0..n {
        y.[i] = a * x.[i] + y.[i]
    }
}
```

```
cxy build -O 3 --target-cpu native app.cxy
```

## Data-parallel loops (`@parallel for` and `stdlib/parallel.cxy`)

Import `"stdlib/parallel.cxy"` to split numeric `for` loops across CPU cores
with `@parallel`:

```cxy
import "stdlib/parallel.cxy"
import { dotF32 } from "stdlib/simd.cxy"

func matvec(w: ^const f32, x: ^const f32, y: ^f32, rows: u64, cols: u64): void {
    @parallel(chunk: 16) for r in 0..rows {
        y.[r] = dotF32(w + <u64>r * cols, x, cols)
    }
}
```

### Controlling chunks and thread count

`@parallel` accepts optional `chunk` and `threads` arguments (any `u64`
expression; `0` selects an automatic default):

```cxy
@parallel for i in 0..n {
    out.[i] = a.[i] + b.[i]
}

@parallel(chunk: 64, threads: 4) for i in 0..=n {
    if i % 2 == 1 { continue }
    out.[i] = i * i
}
```

Rules and behavior:

- The loop range must be a numeric range (`0..n`, `start..end`, or
  `start..=end`).
- `continue` is allowed. `break`, `return`, and `raise` cannot exit a
  `@parallel` loop (an inner sequential loop inside the body may still use
  `break`).
- Outer variables used in the body are captured automatically by reference.
  Avoid racing on shared variables — write to disjoint indices (`out.[i]`) or
  use atomics / per-chunk accumulators.
- When built with `-D__CXY_THREADS_ENABLED__`, work runs across
  `defaultThreadPool()`. Without that flag, the loop runs cleanly inline on the
  calling thread with zero threading overhead.
- Nested `@parallel for` loops inside a worker execute inline so they never
  deadlock.

### Functional helpers: `parallelFor`, `parallelForChunked`, and `cpuCount`

`stdlib/parallel.cxy` also exposes function-based entry points:

| Function | Purpose |
| --- | --- |
| `cpuCount(): u64` | number of online logical CPU cores (at least `1`) |
| `parallelFor(start, end, body, chunkSize = 0, numThreads = 0)` | calls `body(i)` for every `i` in `[start, end)` |
| `parallelForChunked(start, end, body, chunkSize = 0, numThreads = 0)` | calls `body(lo, hi)` for contiguous chunks `[lo, hi)` partitioning `[start, end)` |

`parallelForChunked` is ideal for **parallel reductions** because each chunk
accumulates into a fast local variable before merging once into a shared total:

```cxy
import { parallelForChunked } from "stdlib/parallel.cxy"
import { Atomic, MemoryOrder } from "stdlib/atomic.cxy"

func parallelSum(data: ^const i64, n: u64): i64 {
    var total = Atomic[i64](0)
    var totalPtr = ptrof total

    parallelForChunked(0.u64, n, (lo: u64, hi: u64): void => {
        var local = 0.i64
        for i in lo..hi {
            local += data.[i]
        }
        totalPtr.fetchAdd(local, MemoryOrder.Relaxed)
    })

    return total.load(MemoryOrder.Acquire)
}
```

For **parallel maps**, write each output index directly in `@parallel for`:

```cxy
@parallel for i in 0..n {
    dst.[i] = transform(src.[i])
}
```

## Managed thread pools (`stdlib/thread.cxy`)

For general background work beyond range loops, `stdlib/thread.cxy` provides
`ThreadPool` and the lazy process-wide `defaultThreadPool()`. Importing
`stdlib/thread.cxy` requires **`-D__CXY_THREADS_ENABLED__`**.

### `ThreadPool` API

| Method | Meaning |
| --- | --- |
| `ThreadPool.create(numWorkers: u64 = 0): !ThreadPool` | start a pool (`0` uses `cpuCount()`); raises `ThreadError` if a worker fails to spawn |
| `defaultThreadPool(): !&ThreadPool` | borrow the shared process-wide pool (created once on first use) |
| `pool.workerCount(): u64` | number of worker threads in the pool |
| `pool.submit(fn)` | enqueue a `func() -> void` closure to run on a worker |
| `pool.waitIdle()` | wait until all submitted tasks finish |
| `pool.offload[R = void](fn): R` | run `fn` on a worker and suspend the caller until it returns `R` |
| `pool.dispatchRange(start, end, body, chunkSize = 0, maxWorkers = 0)` | fork-join chunk dispatch over `[start, end)` |
| `pool.shutdown()` | drain queued work and join all workers (also runs automatically in `deinit`) |

Every worker thread in a `ThreadPool` has its own coroutine scheduler, and all
pool synchronization is coroutine-aware. Calling `submit`, `waitIdle`,
`offload`, or `@parallel for` from inside a `@task` suspends only that
coroutine instead of blocking the thread's event loop.

```cxy
import { ThreadPool, defaultThreadPool, cpuCount } from "stdlib/thread.cxy"
import { Atomic, MemoryOrder } from "stdlib/atomic.cxy"
import "stdlib/coro.cxy"

@task
func offloadWork(x: i64): !i64 {
    var pool = defaultThreadPool()
    // Runs on a worker thread without blocking this coroutine's scheduler:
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

## Build flags summary

| Goal | Command |
| --- | --- |
| Full SIMD + auto-vectorization for this CPU | `cxy build -O 3 --target-cpu native app.cxy` |
| Enable OS threads (`ThreadPool`, multi-core `@parallel for`) | `cxy build -D__CXY_THREADS_ENABLED__ app.cxy` |
| Maximum numerical + multi-core performance | `cxy build -O 3 --target-cpu native -D__CXY_THREADS_ENABLED__ app.cxy` |
