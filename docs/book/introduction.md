# The Cxy Programming Language

Cxy is a statically typed systems programming language built for performance,
clarity, and productivity. It compiles straight to native binaries with no
garbage-collector pauses, while giving you expressive modern syntax,
zero-overhead compile-time metaprogramming, lightweight coroutines, portable
SIMD, and a batteries-included toolchain.

## Why Cxy?

- **Native performance without a garbage collector.** Cxy compiles to native
  machine code with direct C interoperability. Value types (`struct`s, tuples,
  arrays, primitives) live inline with zero allocation overhead.
- **Deterministic memory management.** Heap-allocated `class` objects use
  automatic reference counting with explicit moves (`&&`), borrows (`&T`),
  destructor hooks (`` `deinit` ``), and scope-bound `defer` / `defer!` cleanup.
  Resources are released at predictable points in your code — never during
  unpredictable GC sweeps.
- **Expressive, ergonomic syntax.** Write clean code with range loops (`0..n`,
  `1..=n`), safe optional binding (`if var`, `while var`), null coalescing
  (`??`, `?.`), membership checks (`in`, `!in`), `@property` accessors, scoped
  `extend` methods, payload `enum` algebraic data types, exhaustive `match`, and
  typed exceptions (`!T`, `raise`, `catch match`).
- **Zero-overhead compile-time programming.** Inspect types, validate generic
  contracts, run full `@comptime func` helpers, and generate specialized code at
  compile time with `#if`, `#for`, type reflection, and `quote!` — with zero
  runtime reflection tables or binary bloat.
- **Built-in concurrency and data parallelism.** Run thousands of cooperatively
  scheduled coroutines (`async`, `launch`, channels, non-blocking I/O) alongside
  multi-core OS thread pools (`ThreadPool`), `@parallel for` loops, and portable
  hardware SIMD vectors (`Simd[T, N]`).
- **One cohesive toolchain.** Formatting, linting, testing, package management,
  editor LSP support, and code-intelligence tools all ship inside the single
  `cxy` executable (`build`, `run`, `test`, `package`, `fmt`, `lint`, `ide`,
  `ai`).

## A Taste of Cxy

Here is a small program combining payload `enum`s, structured error handling,
`defer`, string formatting, and built-in unit tests:

```cxy
exception ParseError(msg: String) => msg.str()

enum Event {
    Ping,
    Metric(name: String, value: f64),
    Alert(code: i32, msg: String),
}

func parseEvent(line: strview): !Event {
    if line == "ping".s {
        return Event.Ping
    }
    if line.startswith("alert:".s) {
        var msg = line.substr(6).trim()
        if msg.empty() {
            raise ParseError("alert message cannot be empty".S)
        }
        return Event.Alert(500, String(msg))
    }
    raise ParseError(f"unknown event: {line}")
}

func formatEvent(ev: &const Event): String => match *ev {
    .Ping => "PING".S
    .Metric(m) => f"METRIC {m.name}={m.value}"
    .Alert(a) => f"ALERT[{a.code}] {a.msg}"
}

func main() {
    var samples = ["ping".s, "alert: disk almost full".s, "bad".s]
    for raw in samples {
        var ev = parseEvent(raw) catch as ex {
            println("skipped: ", ex.what())
            continue
        }
        println(formatEvent(&ev))
    }
}

test "parseEvent handles valid and invalid inputs" {
    var ping = parseEvent("ping".s) catch {
        ok!(false)
        return
    }
    ok!(ping is .Ping)

    var failed = false
    parseEvent("unknown".s) catch { failed = true }
    ok!(failed)
}
```

Run it directly or execute its embedded tests from the terminal:

```bash
cxy run events.cxy
cxy test events.cxy
```

## How This Book Is Organized

### Getting Started
- [Installing & Running Cxy](./getting-started.md) — set up the `cxy` CLI,
  compile native binaries, type-check files, run unit tests, and scaffold your
  first package.
- [Packages & Workspaces](./packages.md) — manage projects with `Cxyfile.yaml`,
  dependencies, build targets, scripts, and the package registry.

### The Language
- [Variables, Types & Values](./basics.md) — `var`/`const`, numeric types,
  literals, casts, `string`/`strview`/`String`, format strings, arrays, slices,
  tuples, references, pointers, and `@distinct` newtypes.
- [Control Flow & Pattern Matching](./control-flow.md) — `if`/`if var`,
  `while`/`for` ranges, labeled loops, `switch`, exhaustive `match`, `in`/`!in`,
  and `defer`/`defer!`.
- [Functions, Closures, Operators & Iterators](./functions-and-closures.md) —
  functions, default/named arguments, closures & capture lists, operator
  overloading, and custom iterators.
- [Structs, Classes, Enums, Unions & Optionals](./types.md) — value `struct`s,
  `@property`, RC `class`es & inheritance, `interface`s, `extend`, plain &
  payload `enum` ADTs, tagged unions, and optionals (`T?`).
- [Generics & Contracts](./generics.md) — generic types and functions, default
  and variadic type parameters, value parameters (`#{N}`), per-parameter bounds,
  `@contract`, and `require!`.
- [Memory Management & Ownership](./memory.md) — value types vs. classes,
  copying, moving (`&&`), borrowing (`&T`), destructors, weak references, and
  built-in memory leak tracing.
- [Error Handling & Exceptions](./exceptions.md) — declaring exceptions,
  fallible `!T` functions, `raise`, `catch`, `catch match`, block `catch`, and
  error-path cleanup with `defer!`.
- [Modules, Macros, Attributes & Testing](./modules-and-macros.md) — modules,
  visibility, imports/exports, preprocessor `macro`s, attributes, and inline
  unit testing.
- [Compile-Time Programming & Reflection](./comptime.md) — `#const`, `#if`,
  `#for`, builtin macros, `@comptime func`, type reflection (including
  `@distinct` and tagged `enum`s), and `Ast`/`quote!` code generation.
- [Asynchronous Programming](./async.md) — lightweight coroutines, `async` and
  `launch`, timers, channels, synchronization primitives, and async I/O.
- [SIMD & Parallel Computing](./simd-and-parallel.md) — `f16`/`bf16` floats,
  portable `Simd[T, N]` vectors, `@parallel for`, and coroutine-aware
  `ThreadPool`s.
- [C Interoperability & Inline Assembly](./c-interop.md) — importing C headers
  directly, `@__cc`, C callbacks, pointer/slice bridging, and inline `asm`.
- [Modern Syntax & Ergonomics Cheat Sheet](./syntax-and-sugar.md) — concise
  reference to Cxy's everyday syntactic sugar and idioms.

### Tooling & Ecosystem
- [Formatting & Linting](./lint-and-fmt.md) — keeping code clean with `cxy fmt`
  and `cxy lint` (including automated modernization presets).
- [Editor Integration & LSP](./lsp.md) — configuring `cxy lsp` for completions,
  diagnostics, go-to-definition, and hover docs.
- [AI & Code Intelligence CLI](./ai-tools.md) — compact diagnostics, codebase
  scanning, and symbol queries with `cxy ai`.
- [Compiler Plugins](./plugins.md) — extending Cxy with custom compiler plugins.

### Standard Library
- [Standard Library Overview](../stdlib/README.md) — reference guides for
  collections, time/paths/logging, crypto/SQLite/testing, networking/HTTP/WS,
  JSON/YAML, regex, Redis, SIMD, threads, and parallel loops.
