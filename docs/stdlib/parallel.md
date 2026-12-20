# Data-Parallel Loops (`stdlib/parallel.cxy` & `@parallel for`)

Cxy provides ergonomic multi-core data parallelism via the `@parallel for` loop attribute and the `stdlib/parallel.cxy` module.

## Overview

- **Zero-boilerplate parallel loops** — Prefix any numeric range `for` loop with `@parallel` (`@parallel for i in 0..n { ... }`) to distribute iterations across CPU cores.
- **Persistent thread pool reuse** — When compiled with `-D __CXY_THREADS_ENABLED__`, parallel loops dispatch onto the persistent, coroutine-aware [`defaultThreadPool()`](thread.md) with lock-free chunk claiming and zero per-call thread spawning overhead.
- **Automatic single-threaded fallback** — Without `-D __CXY_THREADS_ENABLED__`, `@parallel for`, `parallelFor`, and `parallelForChunked` compile and run cleanly inline on the calling thread with zero threading overhead.
- **Deadlock-free nesting & coroutine friendly** — Nested `@parallel for` loops run inline on the current worker thread, and calling `@parallel for` inside an `@task` coroutine suspends that coroutine instead of blocking the event loop.
- **Composable with SIMD** — Combine `@parallel for` with [`Simd[T, N]` and `stdlib/simd.cxy`](simd.md) for multi-core + vector acceleration.

---

## Quick Start

Import `"stdlib/parallel.cxy"` in any module that uses `@parallel for` (the compiler connects `@parallel for` to `parallelForChunked` from this module):

```cxy
// Multi-core:      cxy build -D __CXY_THREADS_ENABLED__ app.cxy
// Single-threaded: cxy build app.cxy
import "stdlib/parallel.cxy"
import { Vector } from "stdlib/vector.cxy"

func main(): void {
    var n = 100000.u64
    var out = Vector[u64]()
    for _ in 0..n { out.push(0.u64) }
    var outPtr = out.data()

    @parallel for i in 0..n {
        outPtr.[i] = i * i
    }

    println("out[100] = ", out.[100]) // 10000
}
```

---

## `@parallel for` Syntax & Options

`@parallel` works on numeric range `for` loops (both half-open `start..end` and inclusive `start..=end`):

```cxy
// Auto-tuned chunk size, all available CPU cores
@parallel for i in start..end {
    // ...
}

// Inclusive range [start, end]
@parallel for i in 0..=100 {
    // ...
}

// Explicit chunk size (iterations per work unit)
@parallel(chunk: 64) for i in 0..n {
    // ...
}

// Explicit maximum worker thread count
@parallel(threads: 4) for i in 0..n {
    // ...
}

// Both options (accepts compile-time constants or runtime expressions)
var chunkSz = 32.u64
var maxThreads = 4.u64
@parallel(chunk: chunkSz, threads: maxThreads) for i in 0..n {
    // ...
}
```

Positional arguments are also accepted: `@parallel(64)` sets `chunk`, and `@parallel(64, 4)` sets `(chunk, threads)`.

### Options

| Option | Default | Description |
|---|---|---|
| `chunk` | `0` (auto) | Number of consecutive iterations per work unit. When `0`, automatically picks `max(1, total / (workers * 4))` for balanced load distribution. |
| `threads` | `0` (all) | Maximum number of worker threads to use (`0` uses all workers in the pool, i.e., `cpuCount()`). |

### Control Flow Rules Inside `@parallel for`

- `continue` **is supported** — skips to the next iteration within the worker's chunk.
- `break`, `return`, and `raise` **are disallowed** inside a `@parallel` loop body (caught at compile time).
- **Thread safety** — Each iteration should write to disjoint memory locations (such as `outPtr.[i]`) or synchronize shared updates with `Atomic[T]` or `Mutex`.

---

## `stdlib/parallel.cxy` API Reference

### Types

```cxy
pub type ChunkFn = func(lo: u64, hi: u64) -> void
pub type ItemFn  = func(i: u64) -> void
```

### Functions

| Function | Signature | Description |
|---|---|---|
| `parallelFor` | `func parallelFor(start: u64, end: u64, body: ItemFn, chunkSize: u64 = 0, numThreads: u64 = 0): void` | Executes `body(i)` for every `i` in `[start, end)` in parallel across CPU cores. |
| `parallelForChunked` | `func parallelForChunked(start: u64, end: u64, body: ChunkFn, chunkSize: u64 = 0, numThreads: u64 = 0): void` | Executes `body(lo, hi)` for contiguous chunks `[lo, hi)` partitioning `[start, end)` in parallel. Also backs `@parallel for`. |
| `cpuCount` | `func cpuCount(): u64` | Returns the number of online logical CPU cores (minimum `1`). Available both with and without `-D __CXY_THREADS_ENABLED__`. |

### Thread Pool Lifecycle & Custom Pools

`stdlib/parallel.cxy` manages worker threads automatically through `defaultThreadPool()` in `stdlib/thread.cxy` — you do not need to manually initialize or shut down a global runtime.

If you need an isolated pool with a fixed worker count or explicit shutdown lifecycle, create a [`ThreadPool`](thread.md#threadpool) directly and call `pool.dispatchRange(start, end, body, chunkSize, maxWorkers)` followed by `pool.shutdown()` (or rely on RAII `deinit`).

---

## Practical Examples

### 1. Parallel Array Transform (`@parallel for` & `parallelFor`)

```cxy
import { parallelFor, cpuCount } from "stdlib/parallel.cxy"
import { Vector } from "stdlib/vector.cxy"

func main(): void {
    println("Using up to ", cpuCount(), " cores")

    var n = 65536.u64
    var src = Vector[f32]()
    var dst = Vector[f32]()
    for i in 0..n {
        src.push(<f32>i)
        dst.push(0.0.f32)
    }

    var srcPtr = src.data()
    var dstPtr = dst.data()

    // Functional style with parallelFor
    parallelFor(0.u64, n, (i: u64): void => {
        dstPtr.[i] = srcPtr.[i] * 2.0.f32 + 1.0.f32
    })

    // Declarative style with @parallel for (supporting `continue`)
    @parallel(chunk: 256) for i in 0..n {
        if i % 2 == 1 { continue }
        dstPtr.[i] *= 0.5.f32
    }

    println("dst[10] = ", dst.[10], ", dst[11] = ", dst.[11])
}
```

### 2. Parallel Dot Product (Lock-Free Per-Block Reduction)

For reductions (sums, dot products, min/max), avoid atomic contention per element by accumulating per block in parallel and summing the small array of block partials at the end:

```cxy
import { parallelForChunked } from "stdlib/parallel.cxy"
import { dotF32 } from "stdlib/simd.cxy"
import { Vector } from "stdlib/vector.cxy"

func parallelDotF32(a: ^const f32, b: ^const f32, n: u64): f32 {
    if n == 0 { return 0.0.f32 }

    var blockSize = 4096.u64
    var numBlocks = (n + blockSize - 1) / blockSize
    var partials = Vector[f32]()
    for _ in 0..numBlocks { partials.push(0.0.f32) }
    var pPtr = partials.data()

    parallelForChunked(0.u64, numBlocks, (lo: u64, hi: u64): void => {
        for blk in lo..hi {
            var start = blk * blockSize
            var count = blockSize
            if start + count > n { count = n - start }
            pPtr.[blk] = dotF32(a + start, b + start, count)
        }
    })

    var total = 0.0.f32
    for blk in 0..numBlocks {
        total += partials.[<i32>blk]
    }
    return total
}

func main(): void {
    var n = 65536.u64
    var a = Vector[f32]()
    var b = Vector[f32]()
    for i in 0..n {
        a.push(1.0.f32)
        b.push(2.0.f32)
    }

    var result = parallelDotF32(a.data(), b.data(), n)
    println("Dot product: ", result) // 131072.0
}
```

### 3. Combining `@parallel for` with `Simd[f32, 4]`

Parallelize outer chunks or rows across cores while processing each inner slice with `Simd[f32, 4]`:

```cxy
import "stdlib/parallel.cxy"
import { fma, dotF32 } from "stdlib/simd.cxy"
import { Vector } from "stdlib/vector.cxy"

/// Multi-core + SIMD SAXPY: y[i] = alpha * x[i] + y[i]
@fastmath
func parallelSimdSaxpy(
    alpha: f32,
    @noalias x: ^const f32,
    @noalias y: ^f32,
    n: u64
): void {
    var vecCount = n / 4
    var vAlpha = Simd[f32, 4].splat(alpha)

    @parallel(chunk: 256) for v in 0..vecCount {
        var off = <u64>v * 4
        var vx = Simd[f32, 4].loadUnaligned(x + off)
        var vy = Simd[f32, 4].loadUnaligned(y + off)
        fma(vAlpha, vx, vy).storeUnaligned(y + off)
    }

    var tail = vecCount * 4
    while tail < n {
        y.[tail] = alpha * x.[tail] + y.[tail]
        tail += 1
    }
}

/// Multi-core + SIMD matrix-vector product: y[r] = dot(mat[r, :], vec)
func parallelMatVec(
    mat: ^const f32,
    vec: ^const f32,
    y: ^f32,
    rows: u64,
    cols: u64
): void {
    @parallel(chunk: 16) for r in 0..rows {
        y.[r] = dotF32(mat + <u64>r * cols, vec, cols)
    }
}
```

### 4. Nested `@parallel for` and Concurrent `@task` Coroutines

Nested parallel loops automatically execute inner loops inline to avoid deadlocking the thread pool, and multiple `@task` coroutines can run `@parallel for` concurrently without blocking each other's event loop:

```cxy
import "stdlib/parallel.cxy"
import { Task } from "stdlib/coro.cxy"
import { Vector } from "stdlib/vector.cxy"

@task
func scaleBuffer(buf: ^f32, n: u64, factor: f32): f32 {
    @parallel for i in 0..n {
        buf.[i] *= factor
    }
    return buf.[n - 1]
}

func main(): void {
    var a = Vector[f32]()
    var b = Vector[f32]()
    for i in 0..1024 {
        a.push(<f32>i)
        b.push(<f32>i)
    }

    var t1 = @async scaleBuffer(a.data(), 1024, 2.0.f32)
    var t2 = @async scaleBuffer(b.data(), 1024, 3.0.f32)
    println("Last elements: ", t1.join(), ", ", t2.join())
}
```

---

## Performance Tips

- **Tune `chunk` for small bodies.** If each iteration is very cheap (a few arithmetic ops), pass `@parallel(chunk: 256)` or higher so chunk claiming overhead is negligible.
- **Avoid false sharing.** When writing into a shared buffer from multiple threads, ensure workers write to contiguous chunks (as `parallelForChunked` and `@parallel for` naturally do) rather than adjacent bytes belonging to different threads.
- **Use `parallelForChunked` when per-chunk setup is needed.** For example, initializing a local accumulator or loading shared SIMD constants once per chunk instead of once per element.
