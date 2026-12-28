# Modules, Macros, Attributes & Testing

As a Cxy program grows beyond a single file, you organize code into **modules**
with explicit visibility and imports, eliminate repetitive boilerplate with
**macros**, guide compilation and semantics with **attributes**, and verify
behavior directly alongside your code with **inline unit tests**.

---

## Modules & Visibility

Every `.cxy` file is a module. You can optionally name it at the top of the
file with `module` (or `package` at the root `index.cxy` of a library package):

```cxy
module accounts
```

### Top-level visibility (`pub`)

Top-level declarations (`func`, `struct`, `class`, `interface`, `enum`, `type`,
`exception`, `var`, `const`, and `extend`) are **module-private by default**.
Prefix any top-level declaration with `pub` to export it to other modules:

```cxy
module accounts

// Visible to any module that imports this file
pub exception InsufficientFunds(msg: String) => msg.str()

pub const MIN_BALANCE = 0.i64

pub struct Account {
    owner: String
    - _balance: i64 = 0

    pub func `init`(owner: String, initial: i64 = 0) {
        this.owner = &&owner
        this._balance = initial
    }

    const func balance(): i64 => _balance

    func deposit(amount: i64): void {
        if amount > 0 {
            _balance += amount
        }
    }

    @private
    func applyFee(cents: i64): void {
        _balance -= cents
    }
}

// Private to the `accounts` module — cannot be imported elsewhere
func auditLog(msg: strview): void {
    println("[audit] ", msg)
}
```

### Member visibility (`-`, `@private`, `_member`)

Inside a `struct` or `class`, the default is the opposite: **members are public
by default** (provided the enclosing type itself is accessible). To restrict a
field or method to the defining module, use any of three equivalent forms:

| Form | Example | Scope |
| --- | --- | --- |
| Leading `-` | `- _balance: i64 = 0`, `- func helper()` | Module-private |
| `@private` attribute | `@private func applyFee(cents: i64)` | Module-private |
| Leading single `_` | `_size: u64 = 0`, `func _reset()` | Module-private |

> **Tip:** Combining `-` with a leading underscore (`- _balance: i64`) makes
> private backing fields immediately obvious both at the declaration and at
> every use site inside the module, and pairs cleanly with `@property` getters
> and setters.

Names starting with a **double underscore** (`__name`) are reserved for the
language and standard library runtime. Avoid defining `__`-prefixed identifiers
in application code.

### Doc comments (`///`)

Place `///` documentation comments directly above a declaration — and above any
`@attributes` on that declaration — with no blank lines in between:

```cxy
/// Clamps `x` to the inclusive range `[lo, hi]`.
@inline
pub func clamp(x: i32, lo: i32, hi: i32): i32 =>
    x < lo ? lo : (x > hi ? hi : x)
```

---

## Imports & Exports

Cxy uses `import` to bring symbols, namespaces, packages, and C headers into
scope, and `export` to re-export symbols from other modules.

### Import forms

```cxy
module app

// 1. Named import — brings specific public symbols directly into scope
import { Vector } from "stdlib/vector.cxy"
import { HashMap } from "stdlib/hash.cxy"

// 2. Named import with renaming (`as`)
import { join as joinPath, dirname } from "stdlib/path.cxy"

// 3. Namespace import — binds the entire module under an alias
import "stdlib/path.cxy" as path
import "./helpers.cxy" as helpers

// 4. Bare import — binds the module's own name (`coro.*`) and activates
//    any runtime overrides provided by the module (e.g. `sleepAsync`)
import "stdlib/coro.cxy"

// 5. Test-only import — compiled and resolved only during test runs
import test "stdlib/testing.cxy"
import test { sampleUser } from "./fixtures.cxy"
```

> **Watch out:** Named imports are checked against the target module's public
> exports: importing an unknown or non-`pub` symbol is a compile error
> (**`E0403`**). In particular, some standard library modules — notably
> `stdlib/coro.cxy` — install built-in runtime overrides such as `sleepAsync`,
> `timeout`, and `timestamp`. Always import them with a **bare import**
> (`import "stdlib/coro.cxy"`), not `import { sleepAsync } from "stdlib/coro.cxy"`.

### How import paths resolve

The compiler resolves import paths in three categories:

1. **Standard library** — `"stdlib/..."` (e.g. `"stdlib/http.cxy"`, `"stdlib/json.cxy"`).
2. **Installed packages** — `"@pkg"` resolves to `.cxy/packages/<pkg>/index.cxy`,
   and `"@pkg/sub/file.cxy"` imports a specific submodule inside that package:
   ```cxy
   import { alloc, deviceName } from "@cxy-gpu"
   import "@cxy-json" as json
   import { parseEnumOr } from "@cxy-core/src/base/enum.cxy"
   ```
3. **Relative files** — `"./..."` and `"../..."` resolve relative to the
   importing file.

See [Packages & Workspaces](packages.md) for managing dependencies with
`Cxyfile.yaml`.

### Re-exports (`export`)

Use `export` to re-export public symbols from another module — the standard way
to assemble a clean public API in a package's `index.cxy`:

```cxy
// index.cxy
package my_toolkit

// Re-export selected symbols (with optional renaming)
export { Parser, parse as parseDocument } from "./src/parser.cxy"

// Re-export an entire submodule under a namespace alias
export "./src/format.cxy" as fmt

// Re-export all public symbols and macros from a module
export "./src/types.cxy"
```

Every `export` form only re-exports symbols that are already marked `pub` in
their defining module.

### Conditional imports (`##if`)

When imports depend on the target operating system or compile-time defines
(`-D NAME`), wrap them in `##if` at the top of the file:

```cxy
##if (defined MACOS) {
    import "./platform/macos.cxy" as plat
} else ##if (defined LINUX) {
    import "./platform/linux.cxy" as plat
} else {
    import "./platform/fallback.cxy" as plat
}

##if (defined __CXY_THREADS_ENABLED__) {
    import { ThreadPool, defaultThreadPool } from "stdlib/thread.cxy"
}
```

Use `##if` for **top-of-file imports and C build directives**, and `#if` for
**conditional declarations and code** inside the module body:

```cxy
#if (defined MACOS) {
    pub const PLATFORM_NAME = "macOS"
} else {
    pub const PLATFORM_NAME = "other"
}
```

---

## Preprocessor Macros

Macros let you define lightweight syntactic expansions invoked with `!`. They
are useful for constant shorthands, capturing caller source locations
(`file!`, `line!`), thin wrappers over C macros, and trailing-block control
syntax.

### Defining and invoking macros

Cxy supports four common macro shapes:

```cxy
// 1. Constant / value macro
macro MAX_RETRIES 5
macro CRLF = "\r\n"

// 2. Expression macro — wrapped in `=( ... )`
macro minVal(A, B) =((A!) < (B!) ? (A!) : (B!))

// 3. Block-expression macro — evaluates statements and yields the final expression
macro clampPositive(X) =({
    @temp var v = X!
    v < 0 ? 0 : v
})

// 4. Statement macro — body in `{ ... }`
macro logTrace(msg) {
    println("[", file!, ":", line!, "] ", msg!)
}
```

Key rules when writing and calling macros:

- Invoke a macro by appending `!`: `minVal!(a, b)`, `logTrace!("started")`.
- Zero-argument macros can be invoked with or without parentheses: `CRLF!` or
  `CRLF!()`.
- Inside a macro body, expand each parameter by appending `!` (`A!`, `B!`).
- Accept variadic trailing arguments with `...REST` and expand them with
  `REST!`:
  ```cxy
  macro logAll(tag, ...args) {
      println("[", tag!, "] ", args!)
  }
  ```

### Trailing-block macros

When a macro's final parameter is used as a statement block inside the macro
body, callers can pass that block directly after the argument list:

```cxy
macro withFlag(flag, body) {
    flag! = true
    body!
}

var ran = false
var total = 0
withFlag!(ran) {
    total = 42
}
```

This makes it easy to build concise scoped helpers without closure overhead.

### Built-in macros (`todo!()`, `unreachable!()`, and friends)

Cxy ships with a set of built-in macros that are always available:

| Macro | Purpose |
| --- | --- |
| `todo!()` / `todo!("msg")` | Aborts with file/line/col; type `Never` (marks unimplemented paths) |
| `unreachable!()` / `unreachable!("msg")` | Aborts with file/line/col; type `Never` (marks impossible branches) |
| `panic!("msg")` | Prints message with file/line/col and aborts immediately |
| `assert!(cond)` | Runtime invariant check; compiled out when `-D DISABLE_ASSERT` is set |
| `ok!(cond)` / `ok!(cond, msg)` | Test assertion that raises `TestFailed` on failure |
| `file!`, `line!`, `column!` | Current source file (`string`), line (`u64`), and column (`u64`) |
| `len!(arr)` | Length of a fixed array or slice |
| `slice!(ptr, count)` | Construct a slice `[T]` from a pointer or array and length |
| `ptroff!(ptr + n)` | Pointer arithmetic offset by `n` elements |
| `sizeof!(#T)`, `alignof!(#T)`, `offsetof!(#T, "f")` | Compile-time size, alignment, and field offset |
| `typeof!(expr)` | Compile-time type `#T` of an expression |
| `has_member!(#T, "m")`, `implements!(#T, #I)`, `base_of!(#T)` | Compile-time reflection queries |
| `require!(cond, "msg")`, `error!("msg")`, `warn!("msg")` | Compile-time checks and diagnostics |
| `quote! { ... }` / `quote!(expr)` | Hygienic code quoting inside `@comptime func ...: Ast` |

Because `todo!()` and `unreachable!()` have the diverging type **`Never`**,
they satisfy any expected type in expression `if`, `switch`, `match`, `??`,
`catch`, and `?:`:

```cxy
var label = switch status {
    .Ok => "ok"
    .Pending => todo!("handle pending status")
    .Invalid => unreachable!("validated earlier")
}
```

### Hygiene & best practices

Preprocessor macros expand syntactically at the call site, so keep two
pitfalls in mind:

1. **Avoid double evaluation.** Writing `minVal!(nextId(), 10)` with
   `((A!) < (B!) ? (A!) : (B!))` evaluates `nextId()` twice. Bind arguments to
   `@temp` local variables so each argument is evaluated once and does not
   collide with caller names:
   ```cxy
   macro assertPositive(x) {
       @temp var val = x!
       if val <= 0 {
           panic!(f"expected positive value, got {val}")
       }
   }
   ```
2. **Parenthesize parameter expansions** in expression macros (`(A!) + (B!)`)
   so operator precedence at the call site cannot split an argument.

When deciding between `macro`, `@inline func`, and `@comptime func`, use the
simplest tool that fits:

| Need | Prefer | Why |
| --- | --- | --- |
| Reusable runtime logic (generic or concrete) | `@inline func` / `func[T]` | Type-checked once, evaluates arguments once, clean stack traces |
| Compile-time computation or type reflection | `@comptime func` | Real Cxy control flow, type-safe, zero runtime footprint |
| Reusable, type-safe code generation | `@comptime func ...: Ast` + `quote!` | Hygienic identifier resolution, loops over `T.fields` / `T.variants` |
| Caller `file!`/`line!`, trailing-block sugar, C-macro shorthands | `macro` | Direct access to call-site syntax and source location |

See [Compile-Time Programming & Reflection](comptime.md) for a complete guide
to `@comptime func` and `quote!`.

---

## Attributes Reference

Attach a single attribute directly above a declaration with `@name` or
`@name(args)`, or combine multiple attributes in brackets with `@[a, b, c]`:

```cxy
@json
pub struct User {
    name: String
    @json(optional: true)
    email: String? = null
}

@[inline, mustUse]
pub func doubleIt(x: i32): i32 => x * 2
```

### Visibility, OOP & Type Semantics

| Attribute | Applies to | Description |
| --- | --- | --- |
| `@private` | Struct/class members | Restricts a field or method to the defining module |
| `@static` | Struct/class methods | Declares a type-level method called as `Type.method()` |
| `@property` | 0-arg getter / 1-arg setter | Exposes methods as field-like `obj.prop` / `obj.prop = val` access |
| `@distinct` | `type` alias | Creates a zero-cost nominal newtype distinct from its underlying type |
| `@override` | Class methods | Explicitly marks a method as overriding a `virtual` base method |
| `@final` | Classes, methods | Prevents subclassing a class or overriding a virtual method |
| `@nocopy` | Structs, classes | Forbids implicit copying; requires explicit moves (`&&`) or borrows (`&`) |
| `@copy` | Expressions (`@copy x`) | Explicitly clones an owning value (or copies out of a `&T` reference) |
| `@scoped` | Structs, classes | Marks a borrowing view/wrapper holding `&T` fields so the compiler forbids it from escaping its lexical scope (`W0713` / `E0713`) |
| `@weak` | Class fields | Stores a non-owning weak reference to break reference cycles (`E0712`) |
| `@poco` | Structs | Marks a plain-old-data struct (no custom lifecycle hooks) |
| `@explicit` | Constructors | Disallows implicit conversion through a single-argument constructor |

### Optimization, Performance & Diagnostics

| Attribute | Applies to | Description |
| --- | --- | --- |
| `@inline` | Functions, methods | Hints the compiler to inline calls |
| `@noinline` | Functions, methods | Prevents inlining (useful for cold error paths or profiling) |
| `@pure` | Functions, params, fields, vars | Uses a raw C function pointer (no closure capture environment) |
| `@noalias` | Pointer parameters | Marks pointer parameters as non-aliasing (`restrict`) for vectorization |
| `@fastmath` | Functions | Enables FMA contraction and relaxed floating-point reassociation |
| `@noreturn` | Functions | Declares that a function never returns to its caller (e.g. `_exit`) |
| `@likely` / `@unlikely` | `if` statements | Provides branch-prediction hints on hot paths |
| `@mustUse` | Functions, types | Emits a warning if a caller discards the return value |
| `@unused` | Params, locals, globals, funcs | Silences unused-symbol warnings |
| `@used` | Functions, globals | Prevents dead-code elimination of symbols referenced externally |
| `@deprecated("msg")` | Declarations | Warns callers with a deprecation message |

### Memory Layout, Threading & Tracing

| Attribute | Applies to | Description |
| --- | --- | --- |
| `@align(N)` | Structs, vars, fields | Enforces `N`-byte memory alignment (power of two) |
| `@packed` | Structs | Removes padding between struct fields (useful for wire/hardware formats) |
| `@thread` | Module globals | Places a variable in thread-local storage (one copy per OS thread) |
| `@volatile` | Variables, `asm(...)` | Prevents the optimizer from caching, reordering, or eliminating accesses |
| `@memtrace(callsite)` | Functions | Attributes heap allocations inside helper wrappers to the caller's source site |

### Concurrency & Parallelism

| Attribute | Applies to | Description |
| --- | --- | --- |
| `@task` | Functions | Declares a coroutine task launched via `@async` (requires explicit return type) |
| `@async` | Calls (`@async fn(...)`) | Spawns a `@task` coroutine and returns a `Task[T]` handle |
| `@parallel` | `for` loops | Runs loop iterations across the default thread pool (`@parallel(chunk: 64, threads: 4)`) |

### Metaprogramming & Contracts

| Attribute | Applies to | Description |
| --- | --- | --- |
| `@comptime` | Functions | Compile-time-only (`consteval`) function with zero runtime binary footprint |
| `@contract` | 1-arg `bool` functions | Reusable generic type constraint used in `[T: MyContract]` (implies `@comptime`) |

### Serialization & Display

| Attribute | Applies to | Description |
| --- | --- | --- |
| `@json` | Structs, fields | Enables JSON serialization; fields accept `@json(name: "...", optional: true, ignore: true)` |
| `@str("...")` | Enum variants | Customizes the string representation used by `println` and `f"..."` |

### Linking & Module Lifecycle

| Attribute | Applies to | Description |
| --- | --- | --- |
| `@linkage("External")` | Top-level funcs/globals | Preserves the exact unmangled C symbol name for external callers (also `"Internal"`, `"Weak"`) |
| `@moduleInit` | Top-level functions | Runs automatically during program startup before `main` |
| `@moduleFini` | Top-level functions | Runs automatically during program shutdown |

### Testing

| Attribute | Applies to | Description |
| --- | --- | --- |
| `@testonly` | Any declaration | Restricts a helper or type to test builds; calling it in production code is a compile error |
| `@setup` / `@testSetup` | Functions, `test` blocks | Per-file setup hook executed before the file's tests run |
| `@cleanup` / `@testCleanup` | Functions, `test` blocks | Per-file teardown hook executed after the file's tests finish |

---

## Inline Unit Testing

Cxy treats unit tests as a first-class language construct. You can write `test`
blocks directly inside the module they test (so they can exercise private
helpers without exposing them publicly) or organize them into dedicated
`*.spec.cxy` / `tests/*.cxy` files.

### Writing inline tests with `test` and `ok!`

A `test` block takes a descriptive string label and runs inside a fallible test
harness:

```cxy
func clamp(x: i32, lo: i32, hi: i32): i32 =>
    x < lo ? lo : (x > hi ? hi : x)

test "clamp keeps values within bounds" {
    ok!(clamp(5, 0, 10) == 5)
    ok!(clamp(-3, 0, 10) == 0)
    ok!(clamp(42, 0, 10) == 10, "upper bound should cap at 10".S)
}
```

- **`ok!(cond)`** and **`ok!(cond, msg)`** raise `TestFailed` with the source
  file and line number if `cond` is false. Because `TestFailed` is caught by
  the test runner, a failure in one `test` block is reported cleanly without
  aborting the rest of the file.
- **`assert!(cond)`** checks runtime invariants in production code and aborts
  immediately (and is compiled out when `-D DISABLE_ASSERT` is set). Prefer
  `ok!` or `stdlib/testing.cxy` macros inside tests.

### Rich assertions from `stdlib/testing.cxy`

For clearer failure messages showing both actual and expected values, import
`stdlib/testing.cxy` as a test-only import:

```cxy
import test "stdlib/testing.cxy"

test "arithmetic comparisons" {
    assertEq!(2 + 2, 4)
    assertNe!(2 + 2, 5)
    assertTrue!(10 > 3)
    assertFalse!(10 < 3)
    assertLt!(1, 2)
    assertLte!(2, 2)
    assertGt!(5, 3)
    assertGte!(5, 5)

    var maybe: i32? = null
    assertNull!(maybe)
    maybe = 99
    assertNotNull!(maybe)
}
```

Available macros in `stdlib/testing.cxy`:

| Macro | Fails with `TestFailed` when... |
| --- | --- |
| `assertEq!(a, b)` | `a != b` |
| `assertNe!(a, b)` | `a == b` |
| `assertTrue!(a)` | `!a` |
| `assertFalse!(a)` | `a` is truthy |
| `assertNull!(a)` | `a != null` |
| `assertNotNull!(a)` | `a == null` |
| `assertLt!(a, b)` / `assertLte!(a, b)` | `a >= b` / `a > b` |
| `assertGt!(a, b)` / `assertGte!(a, b)` | `a <= b` / `a < b` |
| `assertThrows!(expr, ExType)` | `expr` raises an exception that is not an instance of `ExType` |

### Testing exceptions

Because `test` blocks run in a fallible context, any uncaught exception raised
by code under test automatically fails that test with the exception's message.

To assert that an operation **must** raise a specific exception, catch it and
verify both that it was raised and that it has the expected type:

```cxy
exception ParseError(msg: String) => msg.str()

func parsePort(raw: strview): !u16 {
    if raw.empty() { raise ParseError("empty port".S) }
    return 8080.u16
}

test "parsePort rejects empty input with ParseError" {
    var raised = false
    var _ = parsePort("") catch match {
        ParseError as ex => {
            raised = true
            ok!(ex.what() == "empty port")
            yield 0.u16
        }
        ... => {
            ok!(false, "expected ParseError".S)
            yield 0.u16
        }
    }
    ok!(raised, "expected parsePort to raise".S)
}
```

> **Note:** `assertThrows!(expr, ExType)` from `stdlib/testing.cxy` verifies
> that *if* `expr` throws, the caught exception is an instance of `ExType`; it
> does not fail if `expr` completes without raising. When you must guarantee an
> exception is actually thrown, use the `var raised = false` pattern above.

### Test-only helpers and fixtures (`test { ... }`, `@testonly`, `@setup`, `@cleanup`)

Keep test scaffolding completely out of production binaries using `test { ... }`
blocks, `@testonly`, and `import test`:

```cxy
import test "stdlib/testing.cxy"

test {
    var tempDir: String = "".S

    @setup
    func initFixture(): void {
        tempDir = "/tmp/my_app_test".S
    }

    @cleanup
    func tearDownFixture(): void {
        tempDir = "".S
    }
}

@testonly
func makeTestPath(name: strview): String => f"{tempDir}/{name}"

test "fixture initializes before tests" {
    assertEq!(makeTestPath("a.txt"), "/tmp/my_app_test/a.txt".S)
}
```

- Everything inside `test { ... }` and every `import test ...` is ignored in
  normal `cxy build` / `cxy run` compilations.
- Calling a `@testonly` function, type, or variable from production code is a
  compile error.
- `@setup` (alias `@testSetup`) runs before the file's `test "..."` blocks, and
  `@cleanup` (alias `@testCleanup`) runs after them.

### Running tests (`cxy test` and `cxy package test`)

Run tests in one or more files directly with `cxy test`:

```bash
# Run all tests in a single file
cxy test src/parser.cxy

# Run multiple test files in parallel (0 uses half of available CPU cores)
cxy test -j 4 src/parser.cxy src/lexer.cxy

# Pass compile-time defines (e.g. for threaded tests)
cxy test -D __CXY_THREADS_ENABLED__ stdlib/parallel.spec.cxy

# Keep the compiled test binary for debugging
cxy test --keep --build-dir .cxy/build src/parser.cxy

# Stream live TAP or NDJSON output, or emit aggregated JSON / JUnit XML
cxy test --reporter=tap src/parser.cxy
cxy test --reporter=ndjson src/parser.cxy
cxy test --reporter=junit src/parser.cxy

# Use a custom test runner module (defaults to stdlib/test-runner.cxy)
cxy test --runner=./tools/my-runner.cxy src/parser.cxy
```

#### Pluggable test runner & live reporters

By default, `cxy test` and `cxy package test` compile tests against
`stdlib/test-runner.cxy`, which supports five built-in reporters via
`--reporter=<name>`:

- `default` — human-readable colored output.
- `tap` — Test Anything Protocol (streamed live per test case).
- `ndjson` — newline-delimited JSON events (streamed live per test case).
- `json` — single aggregated JSON report at the end of the run.
- `junit` — JUnit XML report for CI dashboards.

Pass `--runner=<module>` to swap in your own Cxy runner module exporting
`pub func runTests` (or import `TestReporter` / `BaseTestReporter` from
`stdlib/test-runner.cxy` to build a custom reporter).

In a project with a `Cxyfile.yaml`, use `cxy package test` to run configured
test suites with filtering, parallelism, reporters, and incremental
affected-test selection:

```bash
# Run all tests declared under `tests:` in Cxyfile.yaml
cxy package test

# Run in parallel across 4 workers
cxy package test -j 4

# Run only test files whose path matches a substring
cxy package test --filter parser

# Re-run only the test files that failed in the previous run
cxy package test --rerun-failed

# Run only tests affected by your local edits (or since a Git ref)
cxy package test --affected
cxy package test --since main

# Preview which test files would run
cxy package test --affected --list
```

See [Packages & Workspaces](packages.md) for configuring `tests:` and per-suite
flags in `Cxyfile.yaml`.
