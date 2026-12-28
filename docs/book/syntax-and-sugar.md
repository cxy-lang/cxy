# Syntax and Ergonomics

Cxy is designed to read cleanly without hiding allocations or ownership rules.
This chapter is a practical tour of modern Cxy syntax and everyday ergonomic
features, along with `cxy fmt` and `cxy lint` for keeping code consistent.

## Ranges and loops

Cxy has two range operators:

- `a..b` is **half-open** (`a <= x < b`), matching zero-based indexing.
- `a..=b` is **inclusive** (`a <= x <= b`).

`for` loops iterate over ranges and collections without needing parentheses
around the header:

```cxy
// Half-open: 0, 1, 2, 3, 4
for i in 0..5 {
    println(i)
}

// Inclusive: 1, 2, 3, 4, 5
for i in 1..=5 {
    println(i)
}

// Collection iteration with index
for item, idx in items {
    println(idx, ": ", item)
}

// Discard unused loop variables with `_`
for _ in 0..3 {
    ping()
}
for item, _ in items {
    process(item)
}
```

### Labeled `break` and `continue`

Label an outer loop with `'name:` to exit or advance it directly from a nested
loop without boolean flags:

```cxy
'outer: for row in grid {
    for cell in row {
        if cell == target { break 'outer }
        if cell < 0 { continue 'outer }
    }
}
```

## Safe optional binding (`if var`, `if const`, `while var`)

Bind an optional or nullable expression directly in an `if` or `while` header.
The body runs only when the value is non-null, and the binding goes out of scope
as soon as the statement finishes:

```cxy
if var cfg = loadConfig(path) {
    println("port: ", cfg&.port)
}

if const n = parsePort(text) {
    println("parsed: ", *n)
}
```

- For an optional `T?`, `if var`, `if const`, and `while var` **keep the binding
  as `T?`** — they do **not** auto-unwrap it. Use `*x` to read the unwrapped
  value and `x&.field` / `x&.method()` to borrow a member in place without
  copying.
- For nullable class handles or references, use `x` directly inside the branch.

`while var` repeats as long as the expression produces a non-null value, which
fits queues, iterators, and channels cleanly:

```cxy
while var msg = ch.receive(1000) {
    handle(*msg)
}
```

`if` can also be used as an expression when an `else` branch is present. The
final non-assignment expression in a block arm is an **implicit tail
expression**, while explicit `yield` remains optional (for example, for early
exits from a block):

```cxy
var grade = if score >= 90 {
    "A"
} else if score >= 80 {
    "B"
} else {
    "C"
}
```

## Membership checks (`in` and `!in`)

Use `in` and `!in` to test against a tuple of values, a range, or a custom
container instead of writing long `||` / `&&` chains:

```cxy
// Enum shorthand in a tuple
if kind in (.LParen, .RParen, .LBrace, .RBrace) {
    handleBracket(kind)
}

if kind !in (.Eof, .Unknown) {
    advance()
}

// Ranges and mixed tuples
if x in 0..10 { ... }
if ch in ('0'..='9', 'a'..='f', 'A'..='F') { ... }
if c !in 'a'..='z' { ... }
```

The left-hand side is evaluated **once** and checks short-circuit left to right.

### Custom containers

Any struct or class can support `x in container` and `x !in container` by
defining the `` `in` `` operator:

```cxy
struct IntBag {
    items: [i32, 4]
    count: i32

    const func `in`(v: i32): bool {
        for i in 0..count {
            if items.[i] == v { return true }
        }
        return false
    }
}

var bag = IntBag{ items: [10, 20, 30, 0], count: 3 }
if 20 in bag && 99 !in bag {
    println("found 20")
}
```

## Slice syntax and `[..]` operator overloading

Arrays, slices, and containers that implement slicing support all four range
forms with `.[...]`:

```cxy
var arr = [10.i32, 20, 30, 40, 50]
var mid: [i32] = arr.[1..4]     // [20, 30, 40]
var tail: [i32] = arr.[2..]     // [30, 40, 50]
var head: [i32] = arr.[..3]     // [10, 20, 30]
var all: [i32] = arr.[..]       // [10, 20, 30, 40, 50]
```

Define `` `[..]` `` on your own struct or class to give it the same slicing
syntax. Give the start parameter a default of `0` and the end parameter an
optional default of `null` so open-ended forms (`buf.[a..]`, `buf.[..b]`,
`buf.[..]`) work seamlessly:

```cxy
struct Buffer {
    _data: ^i32
    _len: u64

    func `init`(data: ^i32, len: u64) {
        this._data = data
        this._len = len
    }

    const func `[..]`(start: i32 = 0, end: i32? = null): [i32] {
        var hi = end ?? <i32>_len
        return slice!(ptroff!(_data + start), <u64>(hi - start))
    }
}

var sub = buf.[1..4]
var rest = buf.[2..]
var prefix = buf.[..3]
```

## Properties (`@property`)

Mark a 0-argument getter or 1-argument setter with `@property` to expose
computed or validated values with field-like syntax:

```cxy
class Rect {
    - _w: f64
    - _h: f64

    func `init`(w: f64, h: f64) {
        _w = w
        _h = h
    }

    @property
    const func width(): f64 => _w

    @property
    func width(v: f64) {
        _w = v > 0.0 ? v : 0.0
    }

    @property
    const func area(): f64 => _w * _h
}

var r = Rect(10.0, 20.0)
var a = r.area       // reads getter -> 200.0
r.width = 15.0       // calls setter
r.width += 5.0       // evaluates `r` once, reads getter, writes setter
```

Rules to know:

- A getter takes 0 parameters and returns a non-`void` value; a setter takes 1
  parameter and returns `void`.
- A property with only a getter is read-only (assigning to it is a compile
  error).
- Properties work with `const` receivers, optional chaining (`maybeR?.area`),
  compound assignment (`+=`, `??=`), struct destructuring (`const { area } = r`),
  interfaces, and `virtual` / `@override`.
- Always access a property without `()` (`r.area`, not `r.area()`), unless the
  property itself returns a callable function or functor.

## Null-coalescing (`??`), optional chaining (`?.`), and `defer`

### Null-coalescing (`??` and `??=`)

`a ?? b` evaluates to the unwrapped value of `a` if non-null, or `b` otherwise
(`b` is only evaluated when `a` is `null`):

```cxy
var port = cfg.port ?? 8080
```

The right-hand side of `??` (and `catch`) can also be a control-flow exit
(`return`, `break`, `continue`, or `raise`), turning repetitive guard blocks
into one line:

```cxy
var entry = table.[key] ?? return false
var tok = lexer.next() ?? break
var cfg = loadConfig(path) ?? raise ConfigError("missing config".S)
var raw = readAll(path) catch return false
```

Use `??=` to assign a fallback only when an optional is currently `null`:

```cxy
cfg.output ??= defaultOutput()    // defaultOutput() is skipped if cfg.output is set
```

### Optional chaining (`?.`), optional indexing (`?.[i]`), and optional borrow (`&.`)

Chain property/method reads or index lookups across optionals without nested
`if` checks:

```cxy
var city = user?.address?.city         // String?
var first = maybeList?.[0]             // Elem?
var port = maybeMap?.["port"]          // i32?
```

When you already know an optional holds a value (or inside an `if` guard),
`opt&.field` and `opt&.method()` borrow the inner value in place without making
an extra copy.

### Cleanup with `defer` and `defer!`

`defer` schedules cleanup to run when the current scope exits — whether by
falling off the end, `return`, `break`, or `raise` — in reverse order of
declaration:

```cxy
func process(mtx: &Mutex) {
    mtx.lock()
    defer mtx.unlock()
    // ...
}
```

Inside a throwing (`!T`) function or a `catch` block, `defer!` schedules cleanup
that runs **only on an error exit** (not on normal `return`):

```cxy
func openHeader(path: strview): !File {
    var fd = openFile(path)
    defer! close(fd)              // closes fd only if readHeader raises
    var hdr = readHeader(fd)
    return File{ fd, hdr }
}
```

## Closures: type inference and capture lists

### Contextual parameter type inference

When the expected function type is known from context (a higher-order function
call, struct field, typed variable, or return type), you can omit parameter and
return types:

```cxy
var isPos: func(i32) -> bool = (x) => x > 0
var sum = combine(4, 9, (a, b) => a + b)
var matches = countMatching(&nums, (x) => x > 3)
```

### Capture lists (`|...|`)

Place a capture list before a closure (or `launch` block) to control exactly
how surrounding variables are captured:

| Capture form | Meaning |
| --- | --- |
| `\|x\|` | capture `x` by value (copies value types; adds an owner for classes) |
| `\|&&val\|` | move `val` into the closure (no count change; `val` is consumed) |
| `\|&x\|` | borrow `x` by reference (mutations are visible outside; no extra owner) |
| `\|&this\|` | borrow the enclosing `class` instance without adding an owner |
| `\|&\|` | borrow any outer variables referenced in the body by default |
| `\|alias: expr\|` | evaluate `expr` once in the outer scope and bind it as `alias` inside |

```cxy
var a = 10.i64
var b = 32.i64
var snapshot = |total: a + b|(): i64 => total       // captures 42 by value
a = 999                                              // snapshot() still returns 42

var s = "hello".S
var owned = |msg: &&s|(): u64 => msg.size()          // moves `s` into `msg`

var bias = 100.i32
var shifted = apply1(5, |&bias|(x) => x * 2 + bias)  // borrows `bias`
```

Borrowed captures (`|&x|`, `|&this|`, `|self: &pool|`) avoid reference cycles
and unnecessary owner-count changes, especially when spawning worker threads or
short-lived callbacks. Ensure the closure does not outlive any borrowed target.

## Other everyday conveniences

A few more shorthand forms you will see throughout idiomatic Cxy code:

- **Struct field punning, inferred `const` defaults & update:** `Point{ x, y }`,
  `Diag{ file, &&msg }`, inferred types on `const` field defaults, and
  `FmtConfig{ ...defaultCfg, maxWidth: 80 }`.
- **Destructuring:** `const { line, col } = pos`, `const { area } = rect`
  (works with `@property` getters), and `var (a, b) = pair`, with `auto` types
  inferred automatically from the right-hand side.
- **Named call arguments:** `makeClient(url, followRedirects: true)` (positional
  arguments come first; named arguments can appear in any order and skip
  defaulted parameters).
- **Expression `switch` and `match`:** exhaustive `var label = switch sev { .Off => "off", ... => "on" }`
  (multi-statement block arms use the final non-assignment expression as an
  implicit tail expression, with optional `yield` for early exits).
- **Block `catch` and typed `catch match`:** wrap multiple throwing calls in one
  `{ ... } catch { ... }` block, or dispatch by exception type with
  `catch match { IoError as ex => ... }`.
- **Raw and multiline strings:** `r"^\d+\.\d+$"` (no escape processing) and
  dedented `"""..."""` / `f"""..."""` text blocks.
- **Payload `enum`s and `extend`:** algebraic data types directly on `enum`
  (`enum Token { Eof, Int(i64), Error(msg: String, line: i32) }`) and scoped
  extension methods (`extend strview { const func isBlank(): bool => ... }`).

## Formatting and linting (`cxy fmt` and `cxy lint`)

Cxy ships with a built-in formatter and linter configured through `.cxy.yaml`
at your project root.

### Formatting with `cxy fmt`

```
cxy fmt src/                     # format files in place
cxy fmt --check src/             # CI check (exits 1 if changes are needed)
cxy fmt --diff src/              # preview unified diff without writing
cxy fmt --stdin < app.cxy        # format from stdin to stdout
```

Use `// cxy-fmt: off` and `// cxy-fmt: on` around regions you want left
untouched.

### Linting and auto-modernization with `cxy lint`

```
cxy lint src/                           # run the default `recommended` preset
cxy lint --preset sugar src/            # flag opportunities for modern Cxy sugar
cxy lint --preset sugar --fix src/      # automatically apply safe fixes in place
cxy lint --preset strict --deny-warnings src/
```

Built-in presets:

- `recommended` (default): bug and hygiene rules (`unused-import`,
  `empty-block`, `self-comparison`) plus low-noise style hints.
- `sugar`: enables all syntactic-sugar modernization rules — including
  `prefer-in-operator`, `prefer-field-punning`, `prefer-optional-borrow`,
  `prefer-optional-index`, `prefer-coalesce-assign`, `prefer-if-let`,
  `prefer-enum-shorthand`, and `prefer-string-suffix`. Running
  `cxy lint --preset sugar --fix` is the fastest way to modernize an existing
  codebase.
- `strict`: enables all hygiene, documentation, metric, and sugar rules.

Silence a single rule inline when needed:

```cxy
// cxy-lint: ignore unused-import
import { DebugHelper } from "./debug.cxy"

var x = expr() // cxy-lint: ignore prefer-if-let
```

Both tools share a `.cxy.yaml` file:

```yaml
lint:
  extends:
    - recommended
  exclude:
    - ".cxy/**"

fmt:
  indent_width: 4
  max_width: 100
  semicolons: omit
```
