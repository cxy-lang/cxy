# Native Threads & Thread Pool (`stdlib/thread.cxy`)

The Cxy standard library provides native OS threading, a coroutine-aware persistent worker pool, and cross-thread synchronization primitives through `stdlib/thread.cxy` (paired with `stdlib/coro.cxy`).

> **Compile flag required:** Importing `stdlib/thread.cxy` requires building with `-D __CXY_THREADS_ENABLED__` (or `-D__CXY_THREADS_ENABLED__`). Compiling without this define produces a compile-time error.

## Overview

- **Native OS threads via `launch` and `Thread`** — Spawn real OS threads that run concurrently across CPU cores. Every launched thread automatically initializes its own coroutine scheduler.
- **Coroutine-aware `ThreadPool`** — Persistent worker pool supporting FIFO task queues (`submit`, `waitIdle`), synchronous-looking async offloading (`offload[R]`), and lock-free fork-join range dispatch (`dispatchRange`).
- **Process-wide `defaultThreadPool()`** — Lazily initialized shared pool sized to `cpuCount()`, also backing [`stdlib/parallel.cxy`](parallel.md) and `@parallel for`.
- **Cross-thread synchronization (`stdlib/coro.cxy`)** — Coroutine-aware `Mutex`, `ConditionVariable`, `WaitGroup`, `Semaphore`, and `SharedChannel[T]` suspend waiting coroutines instead of blocking an event loop.
- **RAII cleanup** — `ThreadPool` automatically drains and joins all workers in its `deinit` destructor.

---

## Quick Start

```cxy
// Compile with: cxy build -D __CXY_THREADS_ENABLED__ app.cxy
import { ThreadPool, cpuCount } from "stdlib/thread.cxy"

func main(): !void {
    println("Logical CPU cores: ", cpuCount())

    var pool = ThreadPool.create(4) // RAII: automatically calls shutdown() on drop

    pool.submit(() => {
        println("Running asynchronously on a worker thread")
    })
    pool.waitIdle()

    var answer = pool.offload[i64](() => 21.i64 * 2)
    println("Offloaded result: ", answer)
}
```

---

## Launching OS Threads (`launch` & `Thread`)

Use the `launch` expression to start a new OS thread. `launch` returns `!Thread` and raises `ThreadError` if thread creation fails.

```cxy
import "stdlib/thread.cxy"

func main(): !void {
    var base = 100.i64
    var message = "hello from worker".S

    // Capture alias `|start: base + 1|` and move capture `&&message`
    var worker = launch |start: base + 1, &&message| {
        println("Thread ", Thread.current().id(), ": ", message, " (", start, ")")
    }
    defer worker.join()

    println("Main thread: ", Thread.current().id())
}
```

> **Important:** `Thread` does **not** have a destructor that auto-joins or detaches. Always call `t.join()` (or `defer t.join()`) before dropping a joinable `Thread`.

You can also launch a function call directly:

```cxy
func doWork(id: i32): void {
    println("Worker ", id, " running")
}

func main(): !void {
    var t = launch doWork(1)
    defer t.join()
}
```

### `Thread` API

| Symbol | Signature | Description |
|---|---|---|
| `ThreadError` | `exception ThreadError(msg: String)` | Raised when spawning a native OS thread fails. |
| `cpuCount` | `func cpuCount(): u64` | Returns the number of online logical CPU cores (minimum `1`). |
| `t.join()` | `func join(): void` | Blocks until the thread finishes; no-op if already joined. |
| `t.id()` | `func id(): u64` | Returns the thread's numeric OS thread identifier. |
| `Thread.current()` | `func current(): Handle` | Returns a handle for the current OS thread (supports `.id()` and `==`). |
| `t1 == t2` | `func ==(other: &const Thread): bool` | Checks whether two handles refer to the same underlying OS thread. |

---

## Cross-Thread Synchronization (`Mutex`, `WaitGroup`, `ConditionVariable`)

When compiled with `-D __CXY_THREADS_ENABLED__`, `stdlib/coro.cxy` exports coroutine-aware, cross-thread synchronization primitives. Because they suspend the calling coroutine instead of stalling the scheduler, they are safe to use from both `launch` threads and `@task` coroutines.

### `Mutex` and `WaitGroup` Example

Use `defer mtx.unlock()` and `defer wg.done()` so locks and barriers are always released even on early returns or raised errors:

```cxy
import "stdlib/thread.cxy"
import { Mutex, WaitGroup } from "stdlib/coro.cxy"
import { Vector } from "stdlib/vector.cxy"

func main(): !void {
    var mtx = Mutex()
    var wg = WaitGroup()
    var total = 0.i64
    var threads = Vector[Thread]()

    for wid in 0.i64..4.i64 {
        wg.add(1)
        var t = launch |id: wid, &mtx, &wg, &total| {
            defer wg.done()
            var local = (id + 1) * 10

            mtx.lock()
            defer mtx.unlock()
            total += local
        }
        threads.push(&&t)
    }

    wg.wait()
    for i in 0..threads.size() {
        threads.[<i32>i].join()
    }
    println("Total: ", total) // 100
}
```

### Synchronization Primitives Summary (`stdlib/coro.cxy`)

| Type | Key Methods | Notes |
|---|---|---|
| `Mutex` | `lock()`, `tryLock(): bool`, `unlock()` | Non-copyable (`@nocopy`), non-reentrant, FIFO wakeup order. |
| `ConditionVariable` | `wait(mutex: &Mutex)`, `waitTimeout(mutex: &Mutex, ms: i64): bool`, `notify()`, `notifyAll()` | Always re-check your predicate in a `while` loop after `wait()`. |
| `WaitGroup` | `add(n: i32)`, `done()`, `wait()` | Call `add(n)` before spawning tasks; `wait()` suspends until count hits `0`. |
| `Semaphore` | `Semaphore(initial: i32)`, `acquire()`, `tryAcquire(): bool`, `release()` | Counting semaphore limiting concurrent access. |
| `SharedChannel[T]` | `SharedChannel[T](capacity: i32 = 1)`, `send(x: T, dd: i64 = 0): bool`, `receive(dd: i64 = 0): T?` | Bounded cross-thread channel (`dd` = timeout in ms, `0` = wait forever). Both `send` and `receive` wake immediately on `Task.cancel()`, returning `false` and `null` respectively. |

---

## `ThreadPool`

`ThreadPool` manages a persistent set of worker threads created via `launch`. Workers stay alive and wait efficiently on a coroutine-aware `ConditionVariable`, avoiding per-task OS thread creation overhead.

### Creating, Submitting, Offloading, and Shutting Down

```cxy
import { ThreadPool } from "stdlib/thread.cxy"
import { Atomic, MemoryOrder } from "stdlib/atomic.cxy"

func main(): !void {
    // 0 defaults to cpuCount(); explicit count starts that many workers
    var pool = ThreadPool.create(4)
    println("Workers: ", pool.workerCount())

    // 1. Fire-and-forget tasks with move capture (`|&&label|`) and atomic aggregation
    var sum = Atomic[i64](0)
    var sumPtr = ptrof sum
    for i in 1.i64..=100.i64 {
        var label = f"job-{i}"
        pool.submit(|val: i, &&label, sumPtr|() => {
            if val == 100 {
                println("Running final task: ", label)
            }
            sumPtr.fetchAdd(val, MemoryOrder.Relaxed)
        })
    }
    pool.waitIdle()
    println("Sum 1..100: ", sum.load(MemoryOrder.Acquire)) // 5050

    // 2. Offload CPU-heavy or blocking work and get a typed return value
    var payload = "compute-this".S
    var len = pool.offload[u64](|&&payload|() => payload.size() * 2)
    println("Offloaded length * 2: ", len)

    // 3. Explicit shutdown (optional: ThreadPool.deinit also calls shutdown() automatically)
    pool.shutdown()
}
```

### Passing Move-Only Tasks (`|&&task|`)

When wrapping or forwarding a closure or move-only state into `pool.submit(...)` or `pool.offload(...)`, capture it by move (`|&&task|`) so ownership transfers cleanly to the worker thread:

```cxy
import { ThreadPool, PoolTaskFn } from "stdlib/thread.cxy"
import { WaitGroup } from "stdlib/coro.cxy"

func runTracked(pool: &ThreadPool, wg: &WaitGroup, @escaping task: PoolTaskFn): void {
    wg.add(1)
    pool.submit(|&&task, &wg|() => {
        defer wg.done()
        task()
    })
}
```

### Fork-Join Range Dispatch (`dispatchRange`)

`dispatchRange` partitions `[start, end)` into chunks claimed lock-free by workers using an atomic counter, with zero per-chunk heap allocation. Nested calls from inside a pool worker run inline automatically (deadlock-free).

```cxy
import { ThreadPool } from "stdlib/thread.cxy"
import { Vector } from "stdlib/vector.cxy"

func main(): !void {
    var pool = ThreadPool.create(0) // uses cpuCount() workers

    var n = 4096.u64
    var data = Vector[u64]()
    for _ in 0..n { data.push(0.u64) }
    var ptr = data.data()

    // chunkSize = 0 auto-tunes chunk size; maxWorkers = 0 uses all pool workers
    pool.dispatchRange(0.u64, n, (lo: u64, hi: u64): void => {
        for i in lo..hi {
            ptr.[i] = i * i
        }
    }, chunkSize: 128, maxWorkers: 4)

    println("data[10] = ", data.[10]) // 100
}
```

### Process-Wide `defaultThreadPool()`

Use `defaultThreadPool()` when you want a shared pool without creating and managing your own instance. It initializes lazily on first use with `cpuCount()` workers:

```cxy
import { defaultThreadPool } from "stdlib/thread.cxy"
import { Task } from "stdlib/coro.cxy"

@task
func computeAsync(x: i64): !i64 {
    var pool = defaultThreadPool()
    // Suspends this coroutine while a worker computes `x * x`,
    // keeping the caller's event loop responsive for other @task coroutines.
    return pool.offload[i64](() => x * x)
}

func main(): !void {
    var t1 = @async computeAsync(12)
    var t2 = @async computeAsync(25)
    println("Results: ", t1.join(), ", ", t2.join()) // 144, 625
}
```

### `ThreadPool` API Reference

```cxy
pub type PoolTaskFn   = func() -> void
pub type RangeChunkFn = func(lo: u64, hi: u64) -> void
```

| Method / Function | Signature | Description |
|---|---|---|
| `ThreadPool.create` | `func create(numWorkers: u64 = 0): !ThreadPool` | Creates and starts a pool with `numWorkers` threads (`0` = `cpuCount()`). Raises `ThreadError` on failure (cleaning up any started workers). |
| `pool.workerCount` | `const func workerCount(): u64` | Returns the number of persistent background worker threads. |
| `pool.submit` | `func submit(@escaping task: PoolTaskFn): void` | Enqueues a closure to run asynchronously on a worker thread. |
| `pool.waitIdle` | `func waitIdle(): void` | Suspends the calling coroutine/thread until all `submit()` tasks finish. |
| `pool.offload` | `func offload[R = void](@escaping fn: func() -> R): R` | Runs `fn` on a worker thread and returns its result (`void` or `R`), suspending the caller coroutine until complete. Runs inline if already inside a pool worker. |
| `pool.dispatchRange` | `func dispatchRange(start: u64, end: u64, body: RangeChunkFn, chunkSize: u64 = 0, maxWorkers: u64 = 0): void` | Fork-join parallel execution over `[start, end)` with lock-free chunk claiming. Nested calls inside a worker run inline. |
| `pool.shutdown` | `func shutdown(): void` | Drains queued tasks, stops, and joins all workers. Safe to call manually; also called automatically by `ThreadPool`'s RAII `deinit`. |
| `defaultThreadPool` | `func defaultThreadPool(): !&ThreadPool` | Returns a reference to the process-wide lazily initialized `ThreadPool`. |
