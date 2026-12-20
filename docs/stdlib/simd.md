# SIMD Vector Operations (`stdlib/simd.cxy`)

Cxy provides portable CPU vectorization through the built-in `Simd[T, N]` vector type and the helpers and numeric kernels in `stdlib/simd.cxy`.

## Overview

- **Built-in `Simd[T, N]` vectors** — Fixed-width vectors over numeric primitives (`f32`, `f64`, `f16`, `bf16`, `i8`, `i16`, `i32`, `i64`, `u8`, `u16`, `u32`, `u64`) with any power-of-2 lane count `N` from `2` to `64`.
- **Portable hardware acceleration** — Maps directly to Apple Silicon NEON (including `dotprod` and FP16), x86_64 AVX2 / AVX-512 / FMA, and ARM SVE, with portable scalar fallbacks on other targets.
- **Lane-wise math & reductions** — `fma`, `min`, `max`, `abs`, `sqrt`, branchless `select`, `reduceAdd`, `reduceMax`, `reduceMin`, and quantized `dotI8`.
- **Ready-to-use numeric kernels** — High-throughput `dotF32`, `dotF16`, `dotBF16`, `dotQ8`, `sumF32`, and `maxF32` with vector loops and scalar tail handling.
- **Optimization attributes** — Combine `Simd[T, N]` with `@fastmath` and `@noalias` for maximum throughput in hot loops.

---

## Quick Start

```cxy
import { fma, reduceAdd } from "stdlib/simd.cxy"

func main(): void {
    var a = Simd[f32, 4](1.0.f32, 2.0.f32, 3.0.f32, 4.0.f32)
    var b = Simd[f32, 4].splat(2.0.f32)
    var c = fma(a, b, Simd[f32, 4].splat(1.0.f32)) // [3.0, 5.0, 7.0, 9.0]

    var total = reduceAdd(c) // 24.0
    println("Total: ", total)
}
```

---

## The `Simd[T, N]` Type

### Supported Element Types and Lane Counts

| Parameter | Valid Values |
|---|---|
| Element type `T` | `f32`, `f64`, `f16`, `bf16`, `i8`, `i16`, `i32`, `i64`, `u8`, `u16`, `u32`, `u64` |
| Lane count `N` | Power of 2 between `2` and `64` (`2`, `4`, `8`, `16`, `32`, `64`) |

Common 128-bit vector widths: `Simd[f32, 4]`, `Simd[f64, 2]`, `Simd[f16, 8]`, `Simd[bf16, 8]`, `Simd[i32, 4]`, `Simd[i16, 8]`, `Simd[i8, 16]`, `Simd[u8, 16]`.

### Construction and Memory Access

| Operation | Description |
|---|---|
| `Simd[T, N](x0, x1, ..., xN-1)` | Constructs a vector with explicit per-lane values. |
| `Simd[T, N](x)` | Broadcasts scalar `x` to every lane (shorthand for `splat`). |
| `Simd[T, N].splat(x)` | Broadcasts scalar `x` to every lane. |
| `Simd[T, N].zero()` | Returns a vector with all lanes set to zero. |
| `Simd[T, N].load(ptr: ^const T)` | Aligned vector load of `N` elements from `ptr`. |
| `Simd[T, N].loadUnaligned(ptr: ^const T)` | Unaligned vector load of `N` elements from `ptr`. |
| `v.store(ptr: ^T)` | Aligned vector store of `N` elements to `ptr`. |
| `v.storeUnaligned(ptr: ^T)` | Unaligned vector store of `N` elements to `ptr`. |

### Lane Indexing, Properties, and Type Conversion

| Operation | Return Type | Description |
|---|---|---|
| `v.len` | `u64` | Compile-time lane count `N`. |
| `v.lanes()` | `u64` | Returns the lane count `N`. |
| `v.[i]` | `T` | Reads or writes lane `i` (`0 <= i < N`). |
| `v.reduceAdd()` | `T` | Horizontal sum across all lanes. |
| `v.reduceMax()` | `T` | Horizontal maximum across all lanes. |
| `v.reduceMin()` | `T` | Horizontal minimum across all lanes. |
| `<Simd[U, N]>v` | `Simd[U, N]` | Lane-wise numeric cast to a vector with the same lane count `N` (e.g., `<Simd[f32, 4]>h` widens `Simd[f16, 4]` or `Simd[bf16, 4]` to `f32`). |

### Operators

All operators work lane-wise between two `Simd[T, N]` values, or between a `Simd[T, N]` and a scalar `T` (which is broadcast automatically):

- **Arithmetic:** `+`, `-`, `*`, `/`, `%`, compound assignments `+=`, `-=`, `*=`, `/=`, and unary `+v`, `-v`.
- **Bitwise (integer vectors):** `&`, `|`, `^`, `<<`, `>>`, and unary `~v`.
- **Comparisons:** `==`, `!=`, `<`, `<=`, `>`, `>=` return a signed integer mask vector of the same lane count and element width (e.g., `Simd[i32, 4]` for `Simd[f32, 4]`, `Simd[i8, 16]` for `Simd[i8, 16]`), where true lanes are all-ones (`-1`) and false lanes are `0`. Pass the mask to `select(...)`.

```cxy
var a = Simd[f32, 4](1.0.f32, 2.0.f32, 3.0.f32, 4.0.f32)
var b = a * 2.0.f32 + 1.0.f32  // [3.0, 5.0, 7.0, 9.0]
b += a                          // [4.0, 7.0, 10.0, 13.0]
b.[1] = 0.0.f32                 // Mutate lane 1

var iv = Simd[u32, 4](0xFF.u32, 0x0F.u32, 0xF0.u32, 0x55.u32)
var masked = (iv & 0x0F.u32) << 2.u32
```

---

## `stdlib/simd.cxy` API Reference

### Target Feature Queries

```cxy
func hasNeon(): bool      // true on ARM64 targets with NEON
func hasDotProd(): bool   // true on ARM64 targets with 8-bit dotprod (vdotq_s32)
func hasFp16Vec(): bool   // true on ARM64 targets with native FP16 vector arithmetic
```

### Lane-Wise Math & Selection

| Function | Signature | Description |
|---|---|---|
| `fma` | `func fma[V](a: V, b: V, c: V): V` | Lane-wise fused multiply-add: `a * b + c`. |
| `min` | `func min[V](a: V, b: V): V` | Lane-wise minimum of `a` and `b`. |
| `max` | `func max[V](a: V, b: V): V` | Lane-wise maximum of `a` and `b`. |
| `abs` | `func abs[V](v: V): V` | Lane-wise absolute value of `v`. |
| `sqrt` | `func sqrt[V](v: V): V` | Lane-wise square root of `v`. |
| `select` | `func select[M, V](mask: M, a: V, b: V): V` | Branchless lane-wise select: picks lanes from `a` where `mask` is non-zero, otherwise from `b`. |

### Horizontal Reductions

| Function | Signature | Description |
|---|---|---|
| `reduceAdd` | `func reduceAdd[T, N](v: Simd[T, N]): T` | Sum of all lanes in `v`. |
| `reduceMax` | `func reduceMax[T, N](v: Simd[T, N]): T` | Maximum lane value in `v`. |
| `reduceMin` | `func reduceMin[T, N](v: Simd[T, N]): T` | Minimum lane value in `v`. |

*(These are also available directly as methods on any vector: `v.reduceAdd()`, `v.reduceMax()`, `v.reduceMin()`.)*

### Quantized Dot Product & Cache Prefetch

| Function | Signature | Description |
|---|---|---|
| `dotI8` | `func dotI8(a: Simd[i8, 16], b: Simd[i8, 16], acc: Simd[i32, 4]): Simd[i32, 4]` | Accumulates 4 groups of 4 `i8 * i8` products into `acc` (uses hardware `vdotq_s32` on ARM64 dotprod targets, or a portable fallback). |
| `prefetch` | `func prefetch[T](ptr: ^const T): void` | Hints the CPU to prefetch the cache line containing `ptr` for reading. |

### High-Level Numeric Kernels

All kernels accept unaligned pointers, handle arbitrary lengths `n` (including non-multiple scalar tails), and use `@noalias` / `@fastmath` where appropriate:

| Function | Signature | Description |
|---|---|---|
| `dotF32` | `func dotF32(@noalias a: ^const f32, @noalias b: ^const f32, n: u64): f32` | 4-wide unrolled FMA dot product of `f32` arrays. |
| `dotF16` | `func dotF16(@noalias a: ^const f16, @noalias b: ^const f16, n: u64): f32` | Dot product of `f16` arrays with SIMD widening to `f32`. |
| `dotBF16` | `func dotBF16(@noalias a: ^const bf16, @noalias b: ^const bf16, n: u64): f32` | Dot product of `bf16` arrays with SIMD widening to `f32`. |
| `dotQ8` | `func dotQ8(@noalias a: ^const i8, @noalias b: ^const i8, n: u64): i32` | 16-wide quantized `i8` dot product accumulated in `i32`. |
| `sumF32` | `func sumF32(@noalias a: ^const f32, n: u64): f32` | Sum of `n` `f32` elements using 4-wide SIMD accumulation. |
| `maxF32` | `func maxF32(@noalias a: ^const f32, n: u64): f32` | Maximum of `n` `f32` elements (`0.0.f32` when `n == 0`). |

---

## Complete Examples

### 1. Dot Product (Built-in Kernels & Custom Loop)

```cxy
import { fma, reduceAdd, dotF32, dotQ8 } from "stdlib/simd.cxy"

@fastmath
func customDotF32(@noalias a: ^const f32, @noalias b: ^const f32, n: u64): f32 {
    var acc = Simd[f32, 4].zero()
    var i = 0.u64
    while i + 4 <= n {
        var va = Simd[f32, 4].loadUnaligned(a + i)
        var vb = Simd[f32, 4].loadUnaligned(b + i)
        acc = fma(va, vb, acc)
        i += 4
    }
    var sum = reduceAdd(acc)
    while i < n {
        sum += a.[i] * b.[i]
        i += 1
    }
    return sum
}

func main(): void {
    var a: [f32, 6] = [1.0.f32, 2.0.f32, 3.0.f32, 4.0.f32, 5.0.f32, 6.0.f32]
    var b: [f32, 6] = [2.0.f32, 2.0.f32, 2.0.f32, 2.0.f32, 2.0.f32, 2.0.f32]

    println("dotF32:       ", dotF32(ptrof a.[0], ptrof b.[0], 6))       // 42.0
    println("customDotF32: ", customDotF32(ptrof a.[0], ptrof b.[0], 6)) // 42.0

    var qa: [i8, 4] = [1.i8, 2.i8, 3.i8, 4.i8]
    var qb: [i8, 4] = [10.i8, 20.i8, 30.i8, 40.i8]
    println("dotQ8:        ", dotQ8(ptrof qa.[0], ptrof qb.[0], 4))      // 300
}
```

### 2. ReLU and Branchless Clamp (`max`, `min`, `select`)

Clamping a SIMD vector to `[lo, hi]` composes `max` and `min`, while conditional transforms use comparison masks with `select`:

```cxy
import { min, max, select } from "stdlib/simd.cxy"

/// Applies ReLU (`max(x, 0)`) and clamps output to `[0.0, cap]`.
@fastmath
func reluClamp(@noalias dst: ^f32, @noalias src: ^const f32, n: u64, cap: f32): void {
    var vZero = Simd[f32, 4].zero()
    var vCap = Simd[f32, 4].splat(cap)
    var i = 0.u64
    while i + 4 <= n {
        var v = Simd[f32, 4].loadUnaligned(src + i)
        var clamped = min(max(v, vZero), vCap)
        clamped.storeUnaligned(dst + i)
        i += 4
    }
    while i < n {
        var x = src.[i]
        if x < 0.0.f32 { x = 0.0.f32 }
        if x > cap { x = cap }
        dst.[i] = x
        i += 1
    }
}

func main(): void {
    var input: [f32, 8] = [-3.0.f32, -0.5.f32, 0.0.f32, 1.5.f32, 4.0.f32, 6.0.f32, 9.5.f32, -1.0.f32]
    var output: [f32, 8] = [0.0.f32]

    reluClamp(ptrof output.[0], ptrof input.[0], 8, 6.0.f32)
    // output = [0.0, 0.0, 0.0, 1.5, 4.0, 6.0, 6.0, 0.0]

    // Branchless Leaky ReLU on a single 4-lane vector using `select`
    var v = Simd[f32, 4].loadUnaligned(ptrof input.[0])
    var posMask = v > 0.0.f32
    var leaky = select(posMask, v, v * 0.01.f32)
    println("Leaky lane 0: ", leaky.[0], ", lane 3: ", leaky.[3])
}
```

### 3. SAXPY (`y[i] = a * x[i] + y[i]`) with `@fastmath` and `@noalias`

Marking pointer parameters `@noalias` lets the optimizer keep vector values in registers without reload checks, and `@fastmath` enables hardware FMA contraction and associative floating-point optimizations:

```cxy
import { fma, prefetch } from "stdlib/simd.cxy"

@fastmath
func saxpy(a: f32, @noalias x: ^const f32, @noalias y: ^f32, n: u64): void {
    var va = Simd[f32, 4].splat(a)
    var i = 0.u64
    while i + 4 <= n {
        if i + 32 < n {
            prefetch(x + i + 32)
            prefetch(y + i + 32)
        }
        var vx = Simd[f32, 4].loadUnaligned(x + i)
        var vy = Simd[f32, 4].loadUnaligned(y + i)
        var res = fma(va, vx, vy)
        res.storeUnaligned(y + i)
        i += 4
    }
    while i < n {
        y.[i] = a * x.[i] + y.[i]
        i += 1
    }
}

func main(): void {
    var x: [f32, 6] = [1.0.f32, 2.0.f32, 3.0.f32, 4.0.f32, 5.0.f32, 6.0.f32]
    var y: [f32, 6] = [10.0.f32, 20.0.f32, 30.0.f32, 40.0.f32, 50.0.f32, 60.0.f32]

    saxpy(2.5.f32, ptrof x.[0], ptrof y.[0], 6)
    // y = [12.5, 25.0, 37.5, 50.0, 62.5, 75.0]
    for i in 0..6 {
        println("y[", i, "] = ", y.[i])
    }
}
```

---

## Best Practices

- **Use `loadUnaligned` / `storeUnaligned` by default.** Only use `load` / `store` when you guarantee pointer alignment to `sizeof!(#Simd[T, N])` bytes (e.g., 16-byte alignment for `Simd[f32, 4]`).
- **Always handle scalar tails** when `n` is not guaranteed to be a multiple of the lane width `N`.
- **Unroll with multiple accumulators** (as `dotF32` does with `acc0` and `acc1`) to hide FMA instruction latency on large arrays.
- **Pair with `@parallel for`** from [`stdlib/parallel.cxy`](parallel.md) to combine multi-core parallelism with per-core SIMD vectorization.
