# Functions, Closures, Operators & Iterators

Functions are the primary building blocks of Cxy programs. Alongside regular
functions and methods, Cxy supports first-class closures with contextual type
inference and explicit capture lists, operator overloading via backtick
methods, and a lightweight protocol for custom iterators.

## Declaring Functions

Declare a function with `func`, followed by its name, parameter list, optional
return type, and body. Top-level functions are private to their module by
default; prefix with `pub` to export them to other modules.

```cxy
pub func clamp(x: i32, lo: i32, hi: i32): i32 {
    if x < lo { return lo }
    if x > hi { return hi }
    return x
}
```

### Expression Bodies (`=>`) and Return Type Inference

For single-expression functions, replace `{ return ... }` with `=> expr`:

```cxy
pub func add(a: i32, b: i32): i32 => a + b
```

You may omit the return type annotation on ordinary functions and let Cxy infer
it from the body, though explicit return types are recommended on `pub` APIs
(and required on `@task`, `extern`, `virtual`, and `interface` methods).

### Default Parameters and Named Call Arguments

Parameters may declare default values. At the call site, you can pass arguments
by name to skip middle defaults, reorder arguments for clarity, or disambiguate
overloads that share the same parameter types:

```cxy
pub func makeClient(
    url: strview,
    timeoutMs: i32 = 3000,
    retries: i32 = 1,
    followRedirects: bool = false
): String => f"{url}|t={timeoutMs}|r={retries}|redir={followRedirects}"

var a = makeClient("https://api.example.com")
var b = makeClient("https://api.example.com", followRedirects: true)
var c = makeClient(retries: 3, url: "https://api.example.com")
```

Rules for named arguments:

- Positional arguments must come before named arguments.
- Named arguments may appear in any order and are evaluated **strictly left to
  right** in call-site source order.
- Named arguments work on free functions, methods, constructors, virtual
  methods, and exceptions (not on indirect `func(...)` values or `extern` C
  functions).
- Two overloads with identical arity and types (for example,
  `Shape(width: i32, height: i32)` and `Shape(x: i32, y: i32)`) are
  disambiguated automatically when called with named arguments.

### Methods (`this`, `const func`, `-`, and `@static`)

Inside a `struct` or `class`, members are public by default. Mark private
fields or helper methods with `-` (or `@private`, or a leading `_`):

- **`func`** methods may mutate fields on `this`.
- **`const func`** methods promise not to mutate `this`, so they can be called
  on `const` bindings and `&const T` references.
- **`This`** refers to the enclosing type itself.
- **`@static func`** defines a type-level function called as `Type.method(...)`
  with no `this` receiver.

```cxy
pub struct Counter {
    - _value: i32 = 0

    const func value(): i32 => _value
    func inc(step: i32 = 1): void { _value += step }
    - func reset(): void { _value = 0 }

    @static
    func startingAt(v: i32): This => This{ _value: v }
}

var c = Counter.startingAt(10)
c.inc(5)
println(c.value())           // 15
```

### Stream-Sink Functions (`&OutputStream`)

Any function or method whose first parameter is `os: &OutputStream` (or
`&String`) participates in Cxy's stream-sink shorthand. You can write
`os << helper(args...)` or `f"{helper(args...)}"` directly — Cxy passes `&os`
as the first argument automatically, avoiding temporary `String` allocations:

```cxy
func writeTag(os: &OutputStream, tag: strview, level: i32 = 1): void {
    os << "[" << tag << ":" << level << "]"
}

var out = "".S
out << "event=" << writeTag("auth", 2)      // calls writeTag(&out, "auth", 2)
var msg = f"status {writeTag("ready")}"     // writes straight into f-string buffer
```

### Variadic Parameters (`...args: auto`)

Functions can accept a variable number of arguments of mixed types with
`...args: auto`. Forward the pack to another variadic function with `...args`,
or iterate over it at compile time with `#for`:

```cxy
pub func logInfo(...args: auto): void {
    print("[INFO] ")
    println(...args)
}

logInfo("started on port ", 8080, " tls=", true)
```

## Closures and Function Types

### Function Types (`func(...) -> R`)

A function or closure type is written `func(ParamTypes...) -> ReturnType`. Use
`!ReturnType` for callbacks that may raise an exception:

```cxy
pub type Predicate = func(i32) -> bool
pub type OnRequest = func(code: i32) -> !void
```

Throwing (`func(...) -> !R`) and non-throwing (`func(...) -> R`) function types
have distinct ABIs and are **strictly non-interchangeable**: assigning or
passing a throwing function/closure where a non-throwing `func(...) -> R` is
expected — or passing a non-throwing function/closure where a throwing
`func(...) -> !R` is expected — is rejected at compile time (`E0501`).

### Closure Syntax and Contextual Type Inference

Closures use `(params) => expr` for single expressions or
`(params) => { ... }` for multi-statement bodies.

Whenever the expected `func(...) -> R` type is known from context — a
higher-order function call (including generic functions), a typed `var`, a
struct field, or a function `return` — you can omit parameter and return types:

```cxy
func applyTwice(x: i32, f: func(i32) -> i32): i32 => f(f(x))
func mapVal[T, R](x: T, f: func(T) -> R): R => f(x)

var isEven: func(i32) -> bool = (n) => n % 2 == 0
var res = applyTwice(3, (x) => x * 2)              // 12
var doubled = mapVal(21.i32, (x) => x * 2)         // 42
```

When no expected type is in scope (for instance, `var f = ...` without a type
annotation), annotate parameters and return type explicitly:

```cxy
var clampPositive = (x: i32): i32 => {
    if x < 0 { return 0 }
    return x
}
```

### Capture Lists (`|...|`)

Closures automatically capture outer variables referenced in their body. To
control *how* each variable is captured — by value, by move, by reference, or
via an alias expression — add a `|...|` capture list before the parameters:

| Capture form | Behavior |
| --- | --- |
| `\|x\|` | Capture `x` by value (copies value types; retains class instances) |
| `\|&&x\|` | Move `x` into the closure (transfers ownership; `x` is consumed) |
| `\|&x\|` | Borrow `x` by reference (no copy; mutations affect the outer variable) |
| `\|&this\|` | Borrow the enclosing class instance without incrementing its reference count |
| `\|&\|` | Default to borrowing outer variables referenced in the body |
| `\|alias: expr\|` | Evaluate `expr` once in the enclosing scope and bind it as `alias` inside |

```cxy
var a = 10.i64
var b = 32.i64
var snapshot = |total: a + b|(): i64 => total       // captures 42 by value
a = 999                                              // snapshot() still returns 42

var label = "worker-1".S
var owned = |name: &&label|(): u64 => name.size()    // moves `label` into `name`

var bias = 100
var total = applyTwice(5, |&bias|(x) => {
    bias += 1
    return x + bias
})
```

Borrowed captures (`|&x|`, `|&this|`, `|self: &pool|`) avoid extra copies and
prevent reference cycles in classes. The compiler enforces capture safety at
compile time:

- **`E0710`**: An escaping closure (for example, one returned from a function or
  stored out of scope), `async` block, or `launch` block cannot capture a
  `&local` reference, locally-borrowed `strview`, or struct `&this` pointer that
  could dangle after the enclosing scope exits. Capture an owned copy or move
  (`|&&x|`) instead.
- **`E0711`**: Storing a closure on a field of `this` (`this.cb = () => this.onTick()`)
  when that closure strongly captures `this` is rejected because it forms an
  uncollectible reference cycle. Capture a `@weak` alias of `this` (upgraded
  inside the closure) or `|&this|` when `this` strictly outlives the closure.

## Operator Overloading

Structs and classes overload operators by declaring methods whose names are
enclosed in backticks (`` `op` ``):

| Operator | Method signature | Purpose |
| --- | --- | --- |
| Constructor | `` func `init`(...) `` | Initializes a `struct` or `class` (`Type(...)`) |
| Destructor | `` func `deinit`() `` | Deterministic cleanup when a value goes out of scope |
| Index read | `` func `[]`(i: Idx): Ret `` | Element lookup (`c.[i]`); add a `const func` overload for read-only access |
| Index write | `` func `[]=`(i: Idx, v: Val) `` | Element assignment (`c.[i] = v`) |
| Slicing | `` const func `[..]`(start: i32 = 0, end: i32? = null) `` | Range slicing (`c.[lo..hi]`, `c.[lo..]`, `c.[..hi]`, `c.[..]`) |
| Arithmetic | `` `+` ``, `` `-` ``, `` `*` ``, `` `/` `` | Binary arithmetic (`a + b`, `a * s`, etc.) |
| Equality | `` const func `==`(o: &const This): bool `` | Value equality (`a == b`, `a != b`); structs have no default `==` |
| Ordering | `` const func `<`(o: &const This): bool `` | Ordering comparison (`a < b`) for sorting and comparisons |
| Streaming | `` func `<<`[T](val: &const T): &This `` | Stream chaining (`sink << a << b`) |
| Membership | `` const func `in`(v: Elem): bool `` | Enables both `x in c` and `x !in c` |
| Formatting | `` const func `str`(os: &OutputStream): void `` | Printing with `println`, `os << x`, and `f"{x}"` |
| Hashing | `` const func `hash`(): u64 `` | Hash key support for `HashMap` and `HashSet` |
| Call | `` func `()`(...) `` | Makes instances callable (`obj(args...)`) and powers iterators |
| Truthiness | `` const func `!!`(): bool `` | Enables `if x`, `while x`, `!x`, and powers iterators |
| Deref / borrow | `` `deref` ``, `` `&.` `` | Smart-pointer / wrapper dereference (`*x`) and in-place borrow (`x&.m()`) |

### Example: A Value Type with Operators

```cxy
import { HashMap } from "stdlib/hash.cxy"

pub struct Vec2 {
    x: f64 = 0.0
    y: f64 = 0.0

    const func `+`(o: &const This): This => This{ x: x + o.x, y: y + o.y }
    const func `-`(o: &const This): This => This{ x: x - o.x, y: y - o.y }
    const func `*`(s: f64): This => This{ x: x * s, y: y * s }
    const func `/`(s: f64): This => This{ x: x / s, y: y / s }

    const func `==`(o: &const This): bool => x == o.x && y == o.y
    const func `<`(o: &const This): bool => (x * x + y * y) < (o.x * o.x + o.y * o.y)
    const func `!!`(): bool => x != 0.0 || y != 0.0

    const func `hash`(): u64 => (<u64>x * 31) ^ <u64>y
    const func `str`(os: &OutputStream): void {
        os << "(" << x << ", " << y << ")"
    }
}

var a = Vec2{ x: 1.0, y: 2.0 }
var b = Vec2{ x: 3.0, y: 4.0 }
var c = (a + b) * 0.5
if c && a < b {
    println("midpoint = ", c)        // midpoint = (2, 3)
}

var labels = HashMap[Vec2, strview]()
labels.insert(a, "start".s)
```

### Example: Indexing, Slicing, Membership, Streaming, and Call

```cxy
pub struct IntRing {
    _buf: [i32, 4] = [0, 0, 0, 0]
    _len: i32 = 0

    func `init`() {}
    func `deinit`() {}

    func `<<`(v: i32): &This {
        if _len < 4 {
            _buf.[_len] = v
            _len += 1
        }
        return &this
    }

    const func `[]`(i: i32): i32 => _buf.[i]
    func `[]=`(i: i32, v: i32): void { _buf.[i] = v }

    const func `[..]`(start: i32 = 0, end: i32? = null): [i32] {
        var hi = end ?? _len
        return _buf.[start..hi]
    }

    const func `in`(v: i32): bool {
        for i in 0.._len {
            if _buf.[i] == v { return true }
        }
        return false
    }

    const func `()`(): i32 => _len
}

var ring = IntRing()
ring << 10 << 20 << 30
ring.[1] = 25
var middle = ring.[0..2]             // [10, 25]
if 25 in ring {
    println("len=", ring(), " first=", middle.[0])
}
```

## Custom Iterators

Cxy's `for` loop works with any type that follows the **iterator protocol**:

- `` func `()`(): Elem? `` returns the next element, or `null` when exhausted.
- `` const func `!!`(): bool `` reports whether more elements remain.

Return a tuple `(A, B)?` from `` `()` `` to support multi-variable loops like
`for item, idx in collection`.

### Standalone `iterator` Types

You can declare a standalone iterator using the `iterator` keyword (or an
ordinary `struct` implementing `` `()` `` and `` `!!` ``):

```cxy
pub iterator StepRange {
    cur: i32 = 0
    limit: i32 = 0
    step: i32 = 1

    const func `!!`(): bool => cur < limit

    func `()`(): i32? {
        if cur >= limit { return null }
        var out = cur
        cur += step
        return out
    }
}

var steps = StepRange{ cur: 0, limit: 10, step: 2 }
for n in steps {
    println(n)                       // 0, 2, 4, 6, 8
}
```

### Making a Container Iterable with `` `..` ``

To make a custom collection usable directly in `for x in collection`, define a
`` `..` `` method (and a `` const func `..`() `` overload for `const`
receivers). It can either return a named `iterator` type or an inline
`iterator[Elem](captures...)` expression:

```cxy
pub struct WordChars {
    text: strview

    const func `..`() {
        return iterator[(char, u64)](text, 0.u64: i) {
            `()` => {
                if i < text.size() {
                    var idx = i
                    i += 1
                    return (text.[idx], idx)
                }
                return null
            }
            `!!` => i < text.size()
        }
    }
}

var word = WordChars{ text: "cxy".s }
for ch, idx in word {
    println(idx, ": ", ch)           // 0: c, 1: x, 2: y
}
```

In the inline form `iterator[Elem](field, initExpr: localName) { ... }`, the
parenthesized list captures fields and introduces per-iterator state (like
`0.u64: i`), while the body supplies the `` `()` `` and `` `!!` ``
implementations.

## Next Steps

- Revisit variables, strings, slices, references, and newtypes in
  [Variables, Types & Values](./basics.md).
- Explore branching, `switch`, `match`, and `defer` in
  [Control Flow & Pattern Matching](./control-flow.md).
- Learn how ownership, moves (`&&`), borrows (`&`), and destructors work in
  [Memory Management & Ownership](./memory.md).
