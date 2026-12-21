# Variables, Types & Values

Every Cxy program is built from values, the variables that hold them, and the
types that describe what operations are valid on them. Cxy is statically typed:
types are checked before your program runs, yet type inference keeps everyday
code concise and readable.

## Style Conventions at a Glance

Idiomatic Cxy keeps syntax clean and noise-free (and matches `cxy fmt` and `cxy lint`):

- **No trailing semicolons:** Semicolons at the end of a line are optional and omitted in idiomatic code.
- **No parentheses on control flow:** Omit parentheses around `if`, `while`, `for`, `switch`, and `match` headers (`if ready { ... }`, `while count > 0 { ... }`, `for x in items { ... }`, `switch code { ... }`). Parentheses are still accepted by the parser (and required for braceless single-statement bodies), but paren-free braced headers are the standard Cxy style enforced by `cxy lint`.
- **Naming:** `camelCase` for functions, variables, and fields; `PascalCase` for types and enum variants; `SCREAMING_SNAKE_CASE` for module constants.

## Variables, Constants, and Type Inference

Use `var` to declare a mutable binding and `const` to declare an immutable one:

```cxy
var count = 0
count += 1

const MAX_RETRIES = 3
// MAX_RETRIES = 4  // compile error: cannot assign to a const binding
```

When you provide an initializer, Cxy infers the variable's type automatically.
You can add an explicit `: Type` annotation whenever you want a specific width
or want to make the type obvious to readers:

```cxy
var score = 100              // inferred as i32
var total: i64 = 100         // explicit type annotation
var limit = 1024.u64         // inferred as u64 from literal suffix
const greeting = "hello".s   // inferred as strview from .s suffix
```

### Shadowing and Scope

Variables live until the end of the `{ ... }` block in which they are declared.
An inner block may declare a new variable with the same name as an outer
variable, shadowing the outer binding (even with a different type) until the
inner block ends:

```cxy
var value = "42".s
{
    var value = 42           // shadows the outer `value` inside this block
    println(value * 2)       // 84
}
println(value)               // "42"
```

### Discarding Unused Values

When you call a function for its side effects and do not need its return value,
bind it to `_`:

```cxy
var _ = writeHeader(&buf)
const _ = flushMetrics()
```

Discarding with `var _` or `const _` evaluates the expression and immediately
cleans up any owned value it returned.

### Reserved Keywords

Avoid naming variables, parameters, or fields after reserved Cxy keywords such
as `range`, `unsafe`, `from`, `delete`, `new`, `in`, `is`, `as`, `type`,
`match`, `yield`, `raise`, `catch`, `discard`, or `defer`. Common C words like
`long`, `short`, `double`, `register`, and `default` are valid identifiers in
Cxy.

## Comments and Doc Comments

Cxy supports three kinds of comments:

- **Line comments:** `// ...` runs to the end of the line.
- **Block comments:** `/* ... */` can span multiple lines and **nest** cleanly,
  so you can comment out a block that already contains block comments.
- **Doc comments:** `/// ...` documents the declaration immediately below it.

Place `///` doc comments directly above a declaration — and above any
`@attributes` on that declaration — with no blank lines in between:

```cxy
/// Clamps `x` to the closed interval `[lo, hi]`.
@inline
pub func clamp(x: i32, lo: i32, hi: i32): i32 =>
    x < lo ? lo : (x > hi ? hi : x)

/* Block comments can be /* nested safely */ without breaking. */
```

Documentation and code-intelligence tools (`cxy ai outline`, editor hover help)
automatically extract `///` blocks as each symbol's documentation.

## Primitive Numeric Types & Booleans

Cxy provides fixed-width integer and floating-point types with predictable
sizes across platforms:

| Category | Types | Notes |
| --- | --- | --- |
| Signed integers | `i8`, `i16`, `i32`, `i64`, `i128` | Two's complement; unsuffixed integer literals default to `i32` |
| Unsigned integers | `u8`, `u16`, `u32`, `u64`, `u128` | Non-negative integers; sizes and indices commonly use `u64` |
| Floating point | `f16`, `bf16`, `f32`, `f64` | IEEE half (`f16`), bfloat16 (`bf16`), single (`f32`), double (`f64`); unsuffixed decimals default to `f64` |
| Boolean | `bool` | `true` or `false` |

`f16` (IEEE 754 binary16) and `bf16` (brain floating point) are native 2-byte
floating-point types useful for compact storage, graphics, and machine learning
workloads.

### Numeric Literals and Suffixes

Numeric literals support decimal, hexadecimal (`0x`), binary (`0b`), and octal
(`0o`) bases, plus `_` digit separators for readability. Attach a type suffix
with `.type` (or backtick `` `type ``) to pick a specific width:

```cxy
var count = 1_000_000           // i32
var bytes = 4096.u64            // u64
var mask = 0x00FF_00FF.u32      // u32 (hexadecimal)
var bits = 0b1010_0110.u8       // u8  (binary)
var perms = 0o644               // i32 (octal)

var pi = 3.141592653589793      // f64
var ratio = 3.14.f32            // f32
var weight = 0.5.f16            // f16
var bias = 1.25.bf16            // bf16
var ready = true                // bool
```

### Safe Casts (`<T>x`, `x as T`) vs Unsafe Casts (`x !: T`)

Cxy does not silently narrow integers or mix signedness across widths. Convert
explicitly between numeric types with `<T>expr` (or `expr as T`):

```cxy
var size = 4096.u64
var blocks = <i32>(size / 512.u64)
var mb = <f64>size / (1024.0 * 1024.0)
var half = <f16>mb
var back = half as f32
```

For low-level pointer or bit-pattern reinterpretation — such as converting a
raw pointer to `^u8` or interfacing with C APIs — use the explicit unsafe cast
operator `!:`:

```cxy
var raw: ^void = ptrof size !: ^void
var bytes: ^const u8 = raw !: ^const u8
```

Reserve `!:` for genuine pointer/C-interop reinterpretation; use `<T>x` /
`x as T` for everyday numeric conversions.

## Characters (`char` & `wchar`)

Cxy distinguishes between single-byte characters and full Unicode scalar
values:

- `char` is an 8-bit ASCII / UTF-8 byte character (`'a'`, `'\n'`, `'\0'`,
  `'\x1b'`).
- `wchar` is a 32-bit Unicode scalar value for multi-byte character literals
  (such as `'λ'` or `'🚀'`).

Single quotes always denote a character literal, while double quotes denote a
string literal.

Common escape sequences include `\n` (newline), `\r` (carriage return), `\t`
(tab), `\\` (backslash), `\'` (single quote), `\"` (double quote), `\0` (NUL
byte), and `\xNN` (hex byte).

Convert between `char` and `u8` with explicit casts, and inspect individual
bytes of a string using `.[i]` indexing:

```cxy
func toLowerAscii(c: char): char {
    if c >= 'A' && c <= 'Z' {
        return <char>(<u8>c + 32.u8)
    }
    return c
}

var word = "Hello".s
var first: char = word.[0]      // 'H'
var lower = toLowerAscii(first) // 'h'
```

## Strings

Cxy gives you three distinct string types so you never pay for a heap
allocation or a `strlen` scan you did not ask for:

| Type | Ownership | Representation | Best used for |
| --- | --- | --- | --- |
| `string` | Static / C-compatible | NUL-terminated C string | String literals and C FFI boundaries |
| `strview` | Non-owning view | Pointer + byte length | Read-only function parameters, slices, substrings |
| `String` | Heap-owned, mutable | Growable buffer (streamable via `<<`) | Building, mutating, and storing strings |

### Literals, Coercion, and `.s` / `.S` Suffixes

A plain string literal like `"hello"` has type `string`. Whenever a `strview`
is expected (function arguments, `return` values, typed `var`/`const`, default
parameters, struct fields, or `??` fallbacks), Cxy coerces the literal to a
`strview` at zero cost using its compile-time length.

When there is no expected type, append `.s` for a `strview` or `.S` for an
owned `String`:

```cxy
var lit = "hello"           // string
var view = "hello".s        // strview
var owned = "hello".S       // String (shorthand for String("hello"))

func greet(name: strview): void {
    println("Hello, ", name, "!")
}

greet("Ada")                // zero-cost coercion from literal to strview
greet(owned.view())         // borrow a strview from String
```

Use `s.view()` to borrow a `strview` from a `String`, and `s.str()` to borrow a
NUL-terminated `string`.

### Common String Operations

String methods in Cxy are lowercase: `startswith`, `endswith`, `substr`,
`trim`, `contains`, `indexOf`, `size`, and `empty` (plus ASCII case-insensitive
`iequals`, `istartswith`, `iendswith`, and `icontains`). For splitting a string into
parts, import `split` from `"stdlib/utils.cxy"`:

```cxy
import { split } from "stdlib/utils.cxy"

var buf = "  hello,world  ".S
var trimmed = buf.view().trim()
if trimmed.startswith("hello") && trimmed.endswith("world") {
    var parts = split(trimmed, ",")
    println(parts.size())   // 2
}
```

> **Lifetime rules for views:** Because `strview` borrows memory without owning
> it, never call `.view()` or `.str()` on a temporary `String` — bind the
> `String` to a `var` first so the backing buffer stays alive:
>
> ```cxy
> var s = makeName()
> var v = s.view()          // safe: `s` outlives `v`
> ```
>
> Likewise, do not overwrite a `String` directly from a view into itself
> (`a = String(v)`); build into a separate variable first and move it in
> (`var next = String(v); a = &&next`).

### Format Strings (`f"..."` and `f"""..."""`)

Prefix a string with `f` to interpolate expressions inside `{ ... }`. Format
strings produce an owned `String`. Escape a literal brace by doubling it
(`{{` or `}}`).

```cxy
var user = "Ada".s
var score = 98
var msg = f"Player {user} scored {score}/100 ({{rank #1}})"
```

Any user-defined type that implements `const func `str`(os: &OutputStream)`
interpolates cleanly in `f"..."` and prints directly with `println`.

### Raw Strings and Multi-Line Strings

Prefix a string with `r` to disable escape processing — ideal for regular
expressions, file paths, and text containing backslashes. If the text itself
contains double quotes, wrap the literal in matching `#` delimiters (`r#"..."#`,
`r##"..."##`):

```cxy
const DATE_RE = r"^\d{4}-\d{2}-\d{2}$"
const QUOTED = r#"He said "hello\nworld""#
const NESTED = r##"Contains "# inside"##
```

For multi-line text, use triple quotes (`"""..."""` or interpolated
`f"""..."""`). Cxy automatically strips the leading newline right after the
opening `"""` and dedents every line by the indentation of the closing `"""`:

```cxy
var cls = "card".s
var title = "Welcome".s

var html = f"""
    <div class="{cls}">
        <h1>{title}</h1>
    </div>
    """
```

Note that adjacent string literals (`"a" "b"`) are **not** implicitly joined in
Cxy; use a single literal, `"""..."""`, or `<<` instead.

### Stream Sinks with `<<`

`String`, `stdout`, `stderr`, and any `OutputStream` support chaining with `<<`:

```cxy
var out = "".S
out << "status=" << 200 << " ok=" << true
println(out)
```

When writing directly to a stream, stream each piece with `<<` instead of
building an intermediate `f"..."` string (`os << "id=" << id` rather than
`os << f"id={id}"`). Even better, any function whose first parameter is
`os: &OutputStream` (or `&String`) can be streamed directly inside `os <<` or
`f"{...}"` with zero temporary allocations:

```cxy
func writeBadge(os: &OutputStream, label: strview): void {
    os << "[" << label << "]"
}

var line = "".S
line << "build " << writeBadge("PASS")
var summary = f"result: {writeBadge("PASS")}"
```

## Arrays and Slices

### Fixed-Size Arrays (`[T, N]`)

A fixed-size array `[T, N]` stores `N` elements of type `T` inline on the stack
(or inside a struct), where `N` is a compile-time constant:

```cxy
var primes: [i32, 4] = [2, 3, 5, 7]
primes.[2] = 11
println("count=", len!(primes), " third=", primes.[2])
```

Notice that indexing in Cxy uses a dot before the bracket: **`arr.[i]`**, not
`arr[i]`. Square brackets without a dot (`Vector[i32]`) are reserved for
generic type arguments.

### Slices (`[T]` and `const [T]`)

A slice `[T]` (or read-only `const [T]`) is a lightweight, non-owning view of a
contiguous sequence of elements (a pointer plus a length). Slices work across
arrays of any length:

```cxy
func sum(xs: const [i32]): i32 {
    var total = 0
    for x in xs {
        total += x
    }
    return total
}

var nums: [i32, 5] = [10, 20, 30, 40, 50]
var mid: [i32] = nums.[1..4]     // [20, 30, 40]
var tail: [i32] = nums.[2..]     // [30, 40, 50]
var head: [i32] = nums.[..3]     // [10, 20, 30]
var all: [i32] = nums.[..]       // [10, 20, 30, 40, 50]

println(sum(mid))                // 90
```

You can also construct a slice explicitly from an array or raw pointer with
`slice!(ptrOrArr, count)` and query the length of any array or slice with
`len!(xs)`.

### Optional Indexing (`?.[]`)

When you hold an optional slice or container (`[T]?`, `Vector[T]?`,
`HashMap[K, V]?`), use `?.[]` to index safely. If the container is `null`, the
expression short-circuits to `null` without evaluating the index:

```cxy
var optSlice: [i32]? = nums.[..]
var first = optSlice?.[0] ?? 0
```

For dynamically sized, heap-allocated arrays, use `Vector[T]` from
`"stdlib/vector.cxy"`.

## Tuples

Tuples group a fixed number of values of potentially different types as
`(A, B, ...)`. They are ideal for returning multiple values from a function
without defining a one-off struct.

Access tuple elements positionally with `.0`, `.1`, `.2`, or destructure them
directly into named bindings:

```cxy
func divmod(a: i32, b: i32): (i32, i32) => (a / b, a % b)

var pair = divmod(17, 5)
println(pair.0, " rem ", pair.1)     // 3 rem 2

var (q, r) = divmod(17, 5)           // parenthesized destructuring
const (onlyQ, _) = divmod(17, 5)     // `_` discards unused slots
var q2, r2 = divmod(17, 5)           // shorthand without parentheses
```

When destructuring an existing tuple that owns non-copyable resources, use
`var (a, _) = &&pair` to move elements out, or `const (a, b) = pair` to borrow
them read-only.

## References vs. Raw Pointers

Cxy separates safe, non-null **references** from C-compatible **raw pointers**:

| Feature | Reference (`&T`, `&const T`) | Raw Pointer (`^T`, `^const T`, `^void`) |
| --- | --- | --- |
| Can be `null`? | No | Yes |
| Created with | `&x` at call sites | `ptrof x` or C/allocator APIs |
| Dereferencing | **Automatic** (never write `*r`) | Explicit `*p` |
| Pointer arithmetic | No | Yes (`p + i`, `p.[i]`) |
| Primary use | Borrowing values in Cxy functions | C interop, low-level buffers, allocators |

### References (`&T` and `&const T`)

Use `&const T` when a function only reads a value (avoiding copies) and `&T`
when it needs to mutate the caller's variable. Inside the function, references
auto-dereference everywhere — never apply `*` to a `&T` reference:

```cxy
func increment(target: &i64, delta: i64): void {
    target += delta                  // mutates caller's variable directly
}

func showLength(s: &const String): void {
    println(s.size())                // call methods directly without `*`
}

var n: i64 = 10
increment(&n, 5)                     // n is now 15
```

### Raw Pointers (`^T`, `^const T`, `^void`)

Use `ptrof` to take a raw pointer to a variable, `*p` to dereference it, and
`!:` to reinterpret pointer types when talking to C or low-level memory APIs:

```cxy
var count: i64 = 42
var ptr: ^i64 = ptrof count
*ptr = 99                            // count is now 99

var erased: ^void = ptr !: ^void
var back: ^const i64 = erased !: ^const i64
println(*back)                       // 99
```

## Type Aliases, `@distinct` Newtypes, and Opaque Types

### Transparent Type Aliases (`type`)

`type Name = Target` creates a transparent synonym for another type. Aliases
can be generic and exported with `pub`:

```cxy
pub type FileId = u32
pub type Handler = func(code: i32) -> !void
pub type StringMap[V] = HashMap[String, V]
```

Because plain aliases are transparent, a `FileId` and a `u32` are completely
interchangeable.

### Nominal Newtypes (`@distinct type`)

When two identifiers share the same underlying representation (like a user ID
and an organization ID, both `u64`) and mixing them up would be a bug, mark the
alias `@distinct`:

```cxy
@distinct pub type UserId = u64
@distinct pub type OrgId = u64

func loadAccount(uid: UserId, oid: OrgId): String =>
    f"user={<u64>uid} org={oid as u64}"

var uid = UserId(42)
var oid = OrgId(7)
println(loadAccount(uid, oid))
// loadAccount(oid, uid)             // compile error: OrgId is not UserId
```

`@distinct` newtypes have zero runtime overhead:

- Construct them with `TypeName(rawValue)` and unwrap explicitly with
  `<Underlying>val` or `val as Underlying`.
- Comparisons (`==`, `!=`, `<`) work between values of the same `@distinct`
  type, and they support owned types too (e.g. `@distinct type Email = String`).
- You can attach methods to a `@distinct` type with `extend UserId { ... }`.

### Opaque Types for FFI Handles

When wrapping an external C library whose internal struct layout is hidden,
declare an incomplete/opaque handle type and pass it only behind a pointer:

```cxy
extern struct SqliteDb {}            // opaque C struct (passed as ^SqliteDb)
pub type RawSession                  // opaque forward type (passed as ^RawSession)
```

For a strongly typed wrapper around a `^void` handle returned by C, combine
`@distinct` with `^void`:

```cxy
@distinct pub type DbHandle = ^void
```

## Next Steps

- Learn how to branch, loop, match patterns, and schedule cleanup in
  [Control Flow & Pattern Matching](./control-flow.md).
- Explore functions, closures, operator overloading, and custom iterators in
  [Functions, Closures, Operators & Iterators](./functions-and-closures.md).
- Dive into ownership, moves (`&&`), borrows (`&`), and destructors in
  [Memory Management & Ownership](./memory.md).
