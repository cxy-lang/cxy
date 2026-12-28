# Control Flow & Pattern Matching

Cxy's control flow is designed to be concise, expression-oriented where it
helps, and strict about edge cases like missing branches or leaked resources.
Parentheses around conditions and loop headers are optional whenever the body
uses `{ ... }` braces.

## Conditionals (`if`, `else if`, `else`)

Standard `if` / `else if` / `else` statements evaluate boolean (or truthy)
conditions:

```cxy
if temp > 30 {
    println("hot")
} else if temp >= 15 {
    println("mild")
} else {
    println("cold")
}
```

When you omit parentheses around the condition, braces `{ ... }` are required.
Parentheses are accepted for C familiarity (and required for braceless
single-statement branches like `if (ok) return 1`), but paren-free braced
headers (`if ok { return 1 }`) are the idiomatic Cxy style preferred by
`cxy lint`.

### Expression `if`

`if` can produce a value directly when every path provides one and an `else`
branch is present. Inside block branches, the final non-assignment expression is
an **implicit tail expression** (explicit `yield` remains optional, e.g. for
early exits within a block), or a branch may diverge with `return`, `raise`,
`todo!()`, or `unreachable!()`:

```cxy
var grade = if score >= 90 {
    "A"
} else if score >= 80 {
    "B"
} else if score < 0 {
    unreachable!("negative score")
} else {
    "C"
}
```

### Ternary (`?:`) and Elvis Shorthand

For short inline choices, use the ternary operator `cond ? thenExpr : elseExpr`:

```cxy
var label = count == 1 ? "item" : "items"
```

The Elvis shorthand `a ?: b` evaluates to `a` when `a` is truthy, or `b`
otherwise (without evaluating `a` twice).

### Optional Truthiness, `if var`, and `if const`

Optionals (`T?`) and nullable classes are truthy when present and falsy when
`null`. Test them directly in conditions — there is no need for `opt != null`
or `!!opt`:

```cxy
if opt {
    println("present: ", *opt)
}
```

Even cleaner, bind the value right in the `if` header with `if var` or
`if const`. The body runs only when the value is non-null, and the binding is
scoped to the `then` branch:

```cxy
if var cfg = loadConfig(path) {
    println("port=", cfg&.port)
}

if const port = parsePort(text) {
    println("using port ", *port)
}
```

- For an optional `T?`, `if var` and `if const` **keep the binding as `T?`**
  (they do **not** auto-unwrap). Read the value with `*x` or borrow a
  field/method in place with `x&.field` / `x&.method()` (avoiding copies).
- For a nullable class handle, use `x` directly inside the branch.

`if var` works in expression `if` too:

```cxy
var timeout = if const ms = parseTimeout(arg) {
    *ms
} else {
    3000
}
```

### Membership Checks (`in` and `!in`)

Use `in` and `!in` to test whether a value matches any item in a tuple, falls
within a range, or belongs to a custom container:

```cxy
// Tuple of enum variants (using shorthand .Variant)
if tok in (.LParen, .RParen, .LBrace, .RBrace) {
    handleBracket(tok)
}

if tok !in (.Eof, .Unknown) {
    consume(tok)
}

// Half-open (..) and inclusive (..=) ranges — even mixed inside a tuple
if idx in 0..10 {
    println("in first ten")
}
if ch in ('0'..='9', 'a'..='f', 'A'..='F') {
    println("hex digit")
}
```

The left-hand side is evaluated **once**, and tuple checks short-circuit from
left to right. Any struct or class that defines `` const func `in`(v: T): bool ``
supports `x in container` and `x !in container` automatically.

## Loops (`while`, `while var`, `for`)

### `while` and `while var`

Use `while cond { ... }` for condition-controlled loops, or `while { ... }`
for an infinite loop exited via `break` or `return`:

```cxy
var n = 5
while n > 0 {
    println(n)
    n -= 1
}

while {
    var line = readLine()
    if line.empty() { break }
    process(line)
}
```

`while var` (and `while const`) repeats as long as an optional or nullable
expression produces a non-null value — a natural fit for queues, channels, and
custom pull functions. As with `if var`, an optional `T?` stays wrapped as `T?`
(not auto-unwrapped), so access it via `*msg` or `msg&.member`:

```cxy
while var msg = ch.receive(1000) {
    handle(*msg)
}
```

### `for` Loops and Ranges (`..` and `..=`)

Cxy has two range operators:

- `a..b` is **half-open** (`a <= x < b`), matching zero-based indexing.
- `a..=b` is **inclusive** (`a <= x <= b`).

Iterate over ranges, arrays, slices, and collections with `for`:

```cxy
// Half-open: 0, 1, 2, 3, 4
for i in 0..5 {
    println(i)
}

// Inclusive: 1, 2, 3, 4, 5
for i in 1..=5 {
    println(i)
}

// Repeat without needing the counter
for _ in 0..3 {
    retry()
}
```

When iterating over collections such as `Vector[T]`, `HashMap[K, V]`, or
slices, you can bind the element and index (or key and value) together, and
discard unused bindings with `_`:

```cxy
var items = loadItems()
for item, idx in items {
    if idx == 0 { continue }
    println(idx, ": ", item)
}

for const item, _ in items {
    inspect(item)
}

// Destructure tuple elements directly
for const (key, val) in pairs {
    println(key, "=", val)
}
```

> **Tip:** Always bind a returned collection to a local `var` before iterating
> (`var items = loadItems(); for x in items { ... }`) rather than looping
> directly over a temporary call expression.

### Labeled `break` and `continue`

Prefix any `for` or `while` loop with a `'label:` to break out of or continue
an outer loop from arbitrarily nested inner loops — no boolean flags required:

```cxy
'outer: for row in grid {
    for cell in row {
        if cell == target { break 'outer }
        if cell < 0 { continue 'outer }
    }
}
```

Labeled `break` and `continue` cleanly unwind every exited scope, running all
local destructors and `defer` statements in reverse order.

## `switch` Statements and Expressions

`switch` branches on discrete values: integers, `char`, `bool`, plain `enum`s,
and strings. There is **no implicit fallthrough** between arms, and the `case`
keyword is optional in modern Cxy.

- Combine multiple values in one arm with commas (`200, 201 =>`).
- Match contiguous ranges with `..=` (`400..=499 =>`) or `'a'..'z' =>`.
- For enums, use `.Variant` shorthand without repeating the enum name.
- Handle everything else with `... =>` (or `default =>`).

```cxy
switch code {
    200, 201 => println("ok")
    400..=499 => println("client error")
    500..=599 => println("server error")
    ... => println("unexpected status: ", code)
}
```

### `switch` as an Expression

Use `switch` in any expression position to compute a value cleanly. An
expression `switch` **must be exhaustive** (covering every enum variant, both
`true` and `false` for `bool`, or ending with `... =>`). Single-expression arms
return their value directly; in multi-statement block arms, the final
non-assignment expression is an **implicit tail expression** (explicit `yield`
remains optional, e.g. for early exits), or the arm may diverge (`return`,
`raise`, `todo!()`, `unreachable!()`):

```cxy
enum Severity { Off, Info, Warn, Err }

func severityName(sev: Severity): strview => switch sev {
    .Off => "off"
    .Info => "info"
    .Warn => "warn"
    .Err => "error"
}

func scoreName(name: string): i32 => switch name {
    "a" => 1
    "b" => {
        println("matched b")
        2
    }
    ... => 0
}
```

## `match` Statements and Expressions

While `switch` tests concrete values, `match` discriminates **tagged types**:
anonymous tagged unions (`A | B`) and named payload `enum` algebraic data types
(ADTs). Like `switch`, `match` works as both a statement and an exhaustive
expression, uses `=>` arms with optional `case`, and treats the final
non-assignment expression in multi-statement block arms as an implicit tail
expression (with optional `yield` for early exits, or diverging expressions).

### Matching Anonymous Tagged Unions (`A | B`)

An anonymous tagged union combines distinct types with `|`. In a `match`, each
arm names a member type and optionally binds the narrowed value with `as name`:

```cxy
pub type JsonScalar = i64 | f64 | string | bool

func describe(v: JsonScalar): String => match v {
    i64 as n => f"int:{n}"
    f64 as f => f"float:{f}"
    string as s => f"str:{s}"
    bool as b => f"bool:{b}"
}
```

Omit `as name` if an arm does not need the inner value, and use `... =>` as a
catch-all when you only care about a subset of members:

```cxy
func isNumeric(v: JsonScalar): bool => match v {
    i64 => true
    f64 => true
    ... => false
}
```

The compiler rejects arms whose type is not part of the union, and expression
`match` guarantees every member is handled.

### Matching Named Payload `enum` ADTs

Adding parentheses to one or more variants of an `enum` turns it into a
first-class tagged union ADT. Variants can carry no payload (unit), positional
fields, or named fields with defaults:

```cxy
pub enum Token : u8 {
    Eof,
    Int(i64),
    Ident(strview),
    Error(msg: String, line: i32, col: i32 = 1),

    @property
    const func isEof(): bool => this is .Eof
}
```

Construct variants with `Token.Int(42)` or shorthand `.Error(line: 12, msg: "bad char".S)`
when the target type is known. Destructure them exhaustively with `match`:

```cxy
func describeToken(t: &const Token): String => match t {
    .Eof => "eof".S
    .Int(n) => f"int:{n}"
    .Ident(s) => f"id:{s}"
    .Error(msg, line, col) => f"err@{line}:{col}:{msg}"
}
```

Payload `enum` patterns support several ergonomic forms:

- **Wildcards (`_`)** ignore fields you do not need: `.Error(msg, _, _) => ...`.
- **Named field bindings** match in any order:
  `Token.Error(col: c, msg: m, line: l) => ...`.
- **Multi-variant unit arms** share a body: `.North, .South => 1`.
- **Single-variant check (`is .Variant`)** tests a tag without writing a full
  `match`:

  ```cxy
  if tok is .Eof {
      return
  }
  ```

#### Borrowing vs. Moving in `match`

Ownership in `match` is explicit and zero-cost:

- `match tok { ... }` **borrows** non-copyable payloads (like `String`) as
  `&const`, leaving `tok` intact with zero hidden clones.
- `match &&tok { ... }` **moves** the payload out of `tok` into the arm
  bindings (and cleans up any `_`-ignored fields automatically):

```cxy
var tok: Token = .Error(line: 4, msg: "unexpected token".S)
var message = match &&tok {
    .Error(msg, _, _) => &&msg
    ... => "ok".S
}
```

### Handling Optionals (`T?`)

Optionals in Cxy (`T?`) are handled with dedicated, lightweight constructs
rather than `match` (which is reserved for tagged unions and payload `enum`s):

| Need | Idiomatic Cxy |
| --- | --- |
| Branch on presence and bind | `if var x = opt { ... } else { ... }` |
| Loop while present | `while var x = next() { ... }` |
| Fallback value | `var v = opt ?? fallback` |
| Fill if empty | `opt ??= computeDefault()` |
| Guard / early exit | `var v = opt ?? return false` (also `?? break`, `?? continue`, `?? raise Err(...)`) |
| Safe member or index access | `opt?.field`, `opt?.method()`, `opt?.[i]` |
| Borrow inner value in place | `opt&.field`, `opt&.method()` |

If you want `match`-style exhaustive branching with explicit named states
(such as success vs. error), define a generic payload `enum` like
`enum Outcome[T, E] { Ok(T), Err(E) }`.

## Deferred Cleanup (`defer` and `defer!`)

`defer` registers a statement or block to run automatically when the enclosing
block exits — whether normally, via `return`, `break`, `continue`, or a raised
exception. Multiple `defer` statements in the same block execute in **reverse
(LIFO)** order, interleaved cleanly with local variable destructors:

```cxy
func processFile(path: strview): !void {
    var mtx = acquireLock()
    defer mtx.unlock()

    var fd = openFile(path)
    defer {
        flush(fd)
        closeFile(fd)
    }

    // Both defers run on every exit path: fd closes first, then mtx unlocks.
    parseContents(fd)
}
```

### Error-Only Rollback with `defer!`

When initializing or transferring ownership of a resource inside a throwing
(`!T`) function or a block `catch`, you often want to roll back **only if a
later step fails**, and keep the resource alive on a normal `return`. Use
`defer!` instead of maintaining a manual `committed` boolean:

```cxy
func openTracked(path: strview): !File {
    var fd = openFile(path)
    defer! closeFile(fd)             // skipped if we reach `return File{ ... }`

    var header = readHeader(fd)      // if this raises, `closeFile(fd)` runs!
    return File{ fd, header }
}
```

`defer!` also accepts a `{ ... }` block for multi-step rollbacks.

## Next Steps

- Learn about functions, closures, operator overloading, and custom iterators
  in [Functions, Closures, Operators & Iterators](./functions-and-closures.md).
- See full exception handling (`!T`, `raise`, `catch`, `catch match`) in
  [Error Handling & Exceptions](./exceptions.md).
- Explore more everyday conveniences in
  [Syntax & Ergonomics](./syntax-and-sugar.md).
