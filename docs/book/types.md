# Structs, Classes, Enums, Unions & Optionals

Cxy gives you a clear set of building blocks for modeling data, each with
predictable memory layout and ownership semantics:

- **`struct`** — stack-allocated value types with deterministic RAII cleanup.
- **`class`** — heap-allocated, reference-counted objects with single
  inheritance and `virtual` dispatch.
- **`interface` & `extend`** — behavioral contracts and scoped extension
  methods for any type, including primitives and standard library types.
- **`enum`** — both compact integer enums and named algebraic data types
  (payload enums) with exhaustive `match`.
- **`A | B`** — anonymous tagged unions when a value can be one of several
  distinct types.
- **`T?`** — first-class optionals with truthiness, in-place borrowing,
  chaining, and null-coalescing operators.

---

## Structs

A `struct` is a **value type**. Instances live directly on the stack (or inline
inside another struct, array, or container), have no hidden heap allocation,
and run their destructor automatically when they leave scope.

```cxy
pub struct Rect {
    w: i32 = 0
    h: i32 = 0

    const func area(): i32 => w * h

    func scale(factor: i32): void {
        w *= factor
        h *= factor
    }

    @static
    func square(side: i32): This => This{ w: side, h: side }
}
```

Key rules for structs:

- **Default field values** let callers omit fields when constructing a literal:
  `Rect{ w: 10 }` sets `h` to `0`, and `Rect{}` uses all defaults. `const`
  field defaults infer their types automatically from their initializer
  (including local or imported `const` identifiers, e.g. `const maxSize = DEFAULT_MAX`).
- **Member visibility**: fields and methods inside a `struct` are public by
  default. Mark module-private members with `- `, `@private`, or a leading
  underscore (`_count`).
- **`const func`**: mark read-only methods `const` so they can be called on
  `const` bindings and `&const T` references.
- **`this` and `This`**: `this` refers to the current instance (implicit when
  unambiguous); `This` refers to the enclosing type itself.
- **`@static func`**: defines a type-level function called as `Rect.square(8)`.

### Constructors (`init`) and destructors (`deinit`)

A struct **without** an `init` method is constructed with struct-literal syntax
(`Rect{ w: 10, h: 20 }`). Once you define a constructor ``func `init`(...)``,
callers construct the struct with function-call syntax (`ScratchBuffer(1024)`),
which enforces invariants and runs setup logic.

Define ``func `deinit`()`` for deterministic cleanup (closing file descriptors,
freeing raw buffers, releasing locks) when the struct goes out of scope:

```cxy
import { alloc, free } from "stdlib/mem.cxy"

@nocopy
pub struct ScratchBuffer {
    - _ptr: ^u8 = null
    - _len: u64 = 0

    func `init`(size: u64) {
        _ptr = alloc[u8](size)
        _len = size
    }

    func `deinit`() {
        if _ptr != null {
            free(_ptr)
            _ptr = null
        }
    }

    const func size(): u64 => _len
}

func useScratch(): void {
    var buf = ScratchBuffer(1024)
    println("allocated ", buf.size(), " bytes")
} // `deinit` runs automatically here
```

> **Note:** Structs have no implicit `==` operator or string formatter. Define
> ``const func `==`(other: &const This): bool`` for equality and
> ``const func `str`(os: &OutputStream)`` for `println` and `f"..."`
> interpolation.

### Ownership: `@nocopy` and `@copy`

Plain structs whose fields are all copyable can be copied by value. When a
struct owns a unique resource (a file handle, socket, or raw memory block),
annotate it with `@nocopy` so the compiler forbids accidental copies:

```cxy
@nocopy
pub struct FileHandle {
    - _fd: i32

    func `init`(fd: i32) { _fd = fd }
    func `deinit`() { /* close _fd */ }
}

func takeOwnership(h: FileHandle): void { /* ... */ }
func inspect(h: &const FileHandle): void { /* ... */ }

var fh = FileHandle(3)
inspect(&fh)        // borrow without copying
takeOwnership(&&fh) // move ownership explicitly
// var bad = fh     // compile error: FileHandle is @nocopy
```

For copyable owning types (such as `String` or structs that allow copying), use
`@copy x` whenever you want to make an explicit clone — for example, to obtain
an owned value from a `&T` or `&const T` reference:

```cxy
func duplicate(src: &const String): String => @copy src
```

If a struct needs custom deep-copy behavior when cloned, define
``const func `copy`(): This`` on the struct.

See [Memory Management & Ownership](memory.md) for a full guide to borrowing
(`&`), moving (`&&`), and RAII.

### Memory layout: `@align` and `@packed`

By default, Cxy lays out struct fields with natural C alignment so CPU loads
stay fast and C interop works out of the box. Two attributes let you control
layout explicitly:

- **`@align(N)`** raises a struct's (or variable's) alignment to a power of two
  `N` — useful for SIMD buffers, DMA descriptors, or preventing false sharing
  across cache lines.
- **`@packed`** removes padding bytes between fields — useful for binary file
  headers and network wire protocols.

```cxy
@align(64)
pub struct CacheAlignedCounter {
    value: u64 = 0
}

@packed
pub struct PacketHeader {
    magic: u16
    flags: u8
    length: u32
}

// Inspect exact layout at compile time:
// sizeof!(#PacketHeader)  -> 7
// alignof!(#CacheAlignedCounter) -> 64
// offsetof!(#PacketHeader, "length") -> 3
```

### Field punning (`Point{ x, y }`)

When a local variable has the same name as a struct field, omit the repeated
`field: field` boilerplate. Prefix a punned field with `&&` to move ownership
without copying:

```cxy
struct Record {
    code: i32
    label: String
}

var code = 200
var label = "ok".S

var rec = Record{ code, &&label }
// Equivalent to: Record{ code: code, label: &&label }
```

### Spread update (`Point{ ...base, x: 10 }`)

Build a new struct by copying fields from an existing value and overriding just
the ones that changed. The `...base` spread can appear either first or last:

```cxy
struct FmtConfig {
    maxWidth: i32 = 100
    indent: i32 = 4
    useTabs: bool = false
}

var base = FmtConfig{}
var narrow = FmtConfig{ ...base, maxWidth: 80 }
var compact = FmtConfig{ indent: 2, ...base }
```

For `@nocopy` structs (or when you want to avoid cloning owned fields like
`String`), use **move-spread** `...(&&base)`. Any explicit field expressions are
evaluated *before* `&&base` is moved, so you can safely read from `base` while
updating it:

```cxy
@nocopy
struct Session {
    retries: i32
    token: String
}

var s1 = Session{ retries: 0, token: "abc".S }
var s2 = Session{ retries: s1.retries + 1, ...(&&s1) }
```

Overridden owned fields from a moved or temporary source are dropped cleanly.

### Struct destructuring

Extract fields directly into local bindings with `{ ... }`. You can rename
bindings with `field: localName` and discard fields with `_`:

```cxy
struct Pos {
    line: i32
    col: i32
}

var pos = Pos{ line: 12, col: 4 }
const { line, col } = pos            // line == 12, col == 4
var { line: row, col: _ } = pos      // mutable `row`, discard `col`
```

Destructuring also respects ownership rules and works seamlessly with type
inference and properties:

- `const { a, b } = val` borrows `@nocopy` fields as `&const` without moving or
  copying them.
- `var { name } = makeRecord()` (from a temporary) or `var { name } = &&rec`
  (explicit move) moves the selected fields out and runs destructors on any
  unselected owned fields automatically.
- **`auto` type inference** works in both tuple (`var (a, b) = pair`) and struct
  (`const { line, col } = getPos()`) destructuring, including when the
  right-hand side's type is inferred from generic context.
- **`@property` getters** work in struct destructuring just like stored fields
  (`const { area } = rect`).
- Destructuring works on `class` instances as well (`const { tag, weight } = node`).

---

## Properties (`@property`)

`@property` exposes zero-argument getters and single-argument setters using
field-like syntax (`obj.prop` and `obj.prop = value`), giving you validation,
lazy computation, or encapsulation without changing call sites.

```cxy
pub struct Rect {
    - _w: f64 = 1.0
    - _h: f64 = 1.0

    @property
    const func width(): f64 => _w

    @property
    func width(v: f64): void {
        _w = v > 0.0 ? v : 0.0
    }

    @property
    const func height(): f64 => _h

    @property
    func height(v: f64): void {
        _h = v > 0.0 ? v : 0.0
    }

    // Read-only computed property (getter only)
    @property
    const func area(): f64 => _w * _h
}

var r = Rect{ _w: 10.0, _h: 20.0 }
println(r.area)     // 200.0 (no parentheses!)
r.width = 15.0      // calls the setter
// r.area = 100.0   // compile error: `area` is read-only
```

Rules for `@property`:

- A **getter** takes `0` parameters and returns a non-`void` type. Mark it
  `const func` so it works on `const` and `&const` receivers.
- A **setter** takes `1` parameter (compatible with the getter's return type)
  and returns `void`.
- A property name cannot collide with a stored field on the same type — pair
  the property with a module-private backing field such as `- _w`.
- Always access properties **without `()`** (`r.area`, not `r.area()`), unless
  the getter itself returns a callable function or functor.
- `@property` getters also work in struct destructuring (`const { area } = r`).

### Compound assignment and optional chaining

When a property defines both a getter and a setter, compound assignments
(`+=`, `-=`, `*=`, `??=`, and so on) work automatically. The receiver is
evaluated **once**, the getter supplies the current value, and the setter
writes the result:

```cxy
r.width += 5.0           // reads r.width, adds 5.0, calls setter
cfg.label ??= "default".S
var maybeArea = optRect?.area
```

### Interface and virtual properties

Properties can be declared in `interface` definitions, marked `virtual` /
`@override` on classes, and added to existing types via `extend`:

```cxy
pub interface HasScore {
    @property const func score(): i32
    @property func score(v: i32): void
}

pub struct Player :: HasScore {
    - _points: i32 = 0

    @property const func score(): i32 => _points
    @property func score(v: i32): void { _points = v < 0 ? 0 : v }
}
```

---

## Classes

A `class` is a **heap-allocated, reference-counted object**. Assigning or
passing a class handle shares ownership of the same heap instance; when the
last strong reference goes out of scope, its `deinit` runs and its memory is
freed.

Unlike structs, classes are always constructed with constructor-call syntax
`ClassName(...)` (never `ClassName{}`), and class handles may be `null`:

```cxy
pub class Account {
    - _owner: String
    - _balance: i64

    func `init`(owner: String, opening: i64 = 0) {
        _owner = &&owner
        _balance = opening
    }

    func `deinit`() {
        println("closing account for ", _owner)
    }

    const func balance(): i64 => _balance
    func deposit(amount: i64): void { _balance += amount }
}

var a = Account("Ada".S, 100)
var alias = a         // both refer to the same heap object
alias.deposit(50)
println(a.balance())  // 150
```

> **Tip:** To avoid reference cycles in parent/child graphs (like trees or DOM
> nodes), store back-pointers as `Weak[Parent]` or `@weak Parent`. See
> [Memory Management & Ownership](memory.md) for details.

### Inheritance, `super`, and `virtual` dispatch

Classes support single inheritance with `: BaseClass`. Call the base class
constructor with `super(...)` inside `init`, and call a base class method
implementation with `super.method(...)`.

Methods are non-virtual (statically dispatched) by default. Mark methods that
subclasses may override with `virtual`, and annotate overriding methods with
`@override`. Mark a class or method `@final` to forbid further subclassing or
overriding:

```cxy
pub class Animal {
    name: String

    func `init`(name: String) {
        this.name = &&name
    }

    virtual const func speak(): String => f"{name} makes a sound"
}

pub class Dog : Animal {
    breed: String

    func `init`(name: String, breed: String) {
        super(&&name)
        this.breed = &&breed
    }

    @override
    const func speak(): String => f"{super.speak()} (woof!)"
}

@final
pub class Cat : Animal {
    func `init`(name: String) {
        super(&&name)
    }

    @override
    const func speak(): String => f"{name}: meow"
}

func greet(a: &const Animal): void {
    println(a.speak()) // dynamically dispatches to Dog.speak or Cat.speak
}
```

### Runtime type checks (`is`) and downcasting (`as`)

When holding a base-class handle or reference, check its concrete runtime type
with `is` and downcast safely with `as`:

```cxy
func inspectAnimal(a: Animal): void {
    if a is Dog {
        println("it's a dog!")
    }

    // `a as Dog` returns a nullable `Dog` handle (`null` if not a Dog)
    if var dog = a as Dog {
        println("breed: ", dog.breed)
    }

    // `a as &Cat` borrows without touching the reference count; returns `(&Cat)?`
    if const catRef = a as &Cat {
        println("cat name: ", catRef&.name)
    }
}
```

---

## Interfaces & Extensions

### Interfaces (`interface` and `::`)

An `interface` defines a behavioral contract — a set of methods and `@property`
accessors that implementing types must provide. Both `struct` and `class` types
can implement one or more interfaces using `::` (separate multiple interfaces
with commas):

```cxy
pub interface Closeable {
    func close(): void
}

pub interface Named {
    const func name(): strview
}

pub struct FileStream :: Named, Closeable {
    path: String
    - _open: bool = true

    const func name(): strview => path.view()
    func close(): void { _open = false }
}
```

When a class both inherits from a base class **and** implements interfaces, use
`:` for the base class and `::` for the interfaces:

```cxy
pub class NamedAnimal : Animal :: Named {
    func `init`(name: String) {
        super(&&name)
    }

    const func name(): strview => this.name.view()
}
```

Every method and `@property` declared in the interface must be implemented with
a matching signature (including `const` and `!` throwing qualifiers) — otherwise
the compiler reports an error immediately on the implementing type.

> **Important:** Use `:` for class inheritance and `::` for implementing
> interfaces (`class C : Base :: I1, I2`). Inheriting an interface with `:` on
> a class is a compile error.

### Sharing default behavior across interface implementors

Interfaces declare pure contracts without stored fields. When you want shared
default behavior that builds on an interface's required methods, Cxy offers two
clean, zero-overhead patterns:

1. **Constrained extension blocks or generic helpers** — write a method once
   for every type satisfying the interface (covered in depth in
   [Generics & Contracts](generics.md)):

   ```cxy
   pub interface Printable {
       const func label(): strview
   }

   pub func printBanner[T: Printable](item: &const T): void {
       println("=== ", item.label(), " ===")
   }
   ```

2. **Base classes with `virtual` defaults** — when modeling a class hierarchy
   with shared state, put the default `virtual` implementation on the base class
   and override it only in subclasses that customize it.

Notice also that generic contracts (`[T: Named]`) accept **both** explicit
`:: Named` implementations **and** any type that structurally provides the
required methods (including methods added via `extend`).

### Extension methods (`extend Type { ... }`)

`extend` lets you attach new methods and `@property` accessors to **any**
existing type — your own types, standard library types, primitive numbers,
slices, and `@distinct` newtypes — without modifying the original type
definition and with zero runtime overhead.

```cxy
pub extend strview {
    const func isBlank(): bool => this.trim().empty()

    const func stripPrefix(pfx: strview): strview =>
        this.startswith(pfx) ? this.substr(pfx.size()) : this

    @property
    const func byteCount(): i32 => <i32>this.size()
}
```

Extensions are **module-scoped**: mark an extension `pub extend` to export it,
and callers gain those methods simply by importing the module. There is no
global pollution or orphan conflict across unrelated modules.

#### Extending primitives, slices, and `@distinct` newtypes

You can extend built-in primitives, slices, and zero-cost `@distinct` newtypes
just as easily as structs:

```cxy
@distinct pub type UserId = u64

pub extend i32 {
    const func clamped(lo: i32, hi: i32): i32 {
        if this < lo { return lo }
        if this > hi { return hi }
        return this
    }

    func incrementBy(delta: i32 = 1): void {
        this += delta
    }
}

pub extend [i32] {
    const func sumAll(): i32 {
        var total = 0
        for v in this { total += v }
        return total
    }
}

pub extend UserId {
    const func raw(): u64 => <u64>this
    const func next(): UserId => UserId(<u64>this + 1)
}
```

#### Generic extensions (`extend[T]`)

Attach methods to generic types — optionally restricted by generic contracts or
a `where` clause:

```cxy
import { Vector } from "stdlib/vector.cxy"

pub extend[T] Vector[T] {
    const func isEmpty(): bool => this.size() == 0
}

pub extend[T: Named] Vector[T] {
    const func names(): String {
        var out = "".S
        for item, i in this {
            if i > 0 { out << ", " }
            out << item.name()
        }
        return &&out
    }
}
```

Important `extend` rules:

- **Inherent methods always win**: if the type itself defines a method with the
  same name, the inherent method takes precedence over an extension method.
- **No silent ambiguity**: if two imported modules define conflicting extensions
  with the same name on the same type, the compiler reports an error.
- **Works with `?.`**: optional chaining resolves extension methods and
  properties seamlessly (`maybeStr?.isBlank() ?? false`).
- `extend` is a contextual keyword, so existing variable names like `var extend`
  continue to work.

---

## Enums

Cxy's `enum` keyword covers two related needs cleanly:

1. **Plain integer enums** — lightweight named integer constants with C-compatible
   ABI.
2. **Named payload enums (ADTs)** — algebraic data types where variants can
   carry positional or named data of arbitrary types, including RAII types.

### Plain integer enums

An `enum` whose variants have no payload parentheses is a plain integer enum.
Specify an explicit underlying integer type with `: u8`, `: u16`, `: i32`, and
so on, and annotate variants with `@str("...")` to customize how they format in
`println` and `f"..."`:

```cxy
pub enum Severity : u8 {
    @str("error") Error = 0,
    @str("warning") Warning = 1,
    @str("note") Note = 2
}

var sev = Severity.Warning
var raw: u8 = <u8>sev              // explicit cast to integer
println(f"level={sev}")            // prints: level=warning
```

Wherever the compiler already knows the expected enum type — `switch` arms,
assignments, function arguments, `in` checks, and `is` checks — you can use the
compact `.Variant` shorthand:

```cxy
func label(s: Severity): strview => switch s {
    .Error => "ERR"
    .Warning => "WARN"
    .Note => "NOTE"
}

if sev in (.Error, .Warning) {
    println("actionable")
}
if sev is .Warning {
    println("non-fatal")
}
```

### Named payload `enum` ADTs

Adding payload parentheses `(...)` to **any** variant turns an `enum` into a
tagged algebraic data type (ADT). Each variant can be:

- **Unit** (no payload): `Ping`
- **Positional** (1 or more unnamed fields): `Click(i32, i32)`
- **Named** (named fields, with optional default values):
  `Error(msg: String, code: i32 = 500)`

You can still specify `: u8`, `: u16`, or `: u32` to pick a compact tag width,
and you can define methods and `@property` accessors directly inside the `enum`:

```cxy
pub enum Event : u8 {
    Ping,
    Click(i32, i32),
    Error(msg: String, code: i32 = 500),

    const func isError(): bool => this is .Error

    @property
    const func isPing(): bool => this is .Ping
}
```

#### Constructing payload variants

Construct variants with the full type name or with `.Variant` shorthand when
the expected type is known. Named payload variants support named arguments and
default values just like functions:

```cxy
var e1 = Event.Ping
var e2 = Event.Click(120, 45)
var e3: Event = .Error(msg: "timeout".S)                // uses default code = 500
var e4: Event = .Error(code: 404, msg: "not found".S)   // named args in any order
```

Payload enums automatically manage the lifetime of owned payloads (`String`,
classes, `@nocopy` structs): reassigning a variable or leaving scope runs the
active variant's destructor and nothing else.

#### Pattern matching with `match`

Use `match` to inspect and destructure payload enums. As an expression, `match`
must be **exhaustive** (covering every variant or providing a `... =>`
catch-all):

```cxy
func describe(ev: &const Event): String => match ev {
    .Ping => "ping".S
    .Click(x, y) => f"click({x}, {y})"
    .Error(msg, code) => f"error {code}: {msg}"
}
```

Additional `match` features for payload enums:

- **Wildcard `_`** ignores fields you do not need: `.Click(x, _) => ...`.
- **Named field binding** binds named payloads in any order:
  `Event.Error(code: c, msg: m) => ...`.
- **Multiple unit variants** share one arm: `.North, .South => ...`.
- **Multi-statement arms** use the final non-assignment expression as an
  **implicit tail expression** (explicit `yield` remains optional, e.g. for
  early exits from a block).
- **Borrow vs. move ownership**:
  - `match ev { ... }` borrows `@nocopy` payloads as `&const` with zero hidden
    clones.
  - `match &&ev { ... }` moves payloads out of `ev` (and drops any ignored `_`
    owned fields cleanly without double-freeing).

#### Quick single-variant checks (`is .Variant`)

When you only care whether a value holds one particular variant, use
`is .Variant` instead of a full `match`:

```cxy
if ev is .Ping {
    replyPong()
}
```

> **Note:** Payload enums are tagged ADTs, not integers — integer casts such as
> `<i32>ev` and `= constInt` discriminants are compile errors.

Payload enums can also be generic (for example `enum Outcome[T, E] { Ok(T), Err(E) }`);
see [Generics & Contracts](generics.md) for generic enum patterns.

---

## Tagged Unions (`A | B`)

When a value can hold one of several **distinct types** and you do not need
separate variant names, write an anonymous tagged union directly with `|`:

```cxy
pub type JsonScalar = i64 | f64 | string | bool
```

### Construction and `is` checks

Any value of a member type converts directly into the union without wrapper
boilerplate. Reassigning a union runs the previous member's destructor if it
was an owned type:

```cxy
var val: JsonScalar = 42.i64
val = "hello"
val = true

if val is bool {
    println("currently holding a boolean")
}
```

### Matching tagged unions (`match`)

Discriminate a tagged union with `match`. Bind the narrowed value in each arm
using `Type as name => ...` (omit `as name` when you do not need the value):

```cxy
// Statement form
func logScalar(v: JsonScalar): void {
    match v {
        i64 as n => println("int: ", n)
        f64 as f => println("float: ", f)
        string as s => println("str: ", s)
        ... => println("other")
    }
}

// Exhaustive expression form
func describeScalar(v: JsonScalar): String => match v {
    i64 as n => f"int:{n}"
    f64 as f => {
        var rounded = <i64>f
        f"float:~{rounded}"
    }
    string as s => f"str:{s}"
    bool as b => f"bool:{b}"
}
```

Matching a type that is not a member of the union is a compile error, and
expression `match` requires every union member to be covered (or a `... =>`
fallback).

### Tagged union vs. payload `enum`

- Use **`A | B`** when the member types themselves distinguish the cases
  (`i64 | f64 | string | bool`).
- Use a **payload `enum`** when you want descriptive variant names, unit cases,
  default field values, methods on the sum type, or two distinct cases that
  carry the same payload type (such as `Ok(i32)` vs. `Err(i32)`).

---

## Optionals (`T?`)

An optional type `T?` holds either a value of type `T` or `null`. Optionals are
Cxy's standard way to represent absent values without sentinel numbers or
uninitialized state.

```cxy
func findIndex(items: [i32], target: i32): u64? {
    for val, idx in items {
        if val == target { return idx }
    }
    return null
}
```

### Truthiness

Optionals are **truthy** when present and **falsy** when `null`. Test them
directly in conditions — do not write `opt != null` or `!!opt`:

```cxy
var idx = findIndex(nums, 42)
if idx {
    println("found at ", *idx)
}
```

### Unwrapping (`*x`) vs. in-place borrow (`x&.member`)

Once you know an optional holds a value:

- **`*opt`** unwraps the value. For cheap copyable types (`i32`, `u64`, `bool`),
  `*opt` is concise and zero-cost.
- **`opt&.field` and `opt&.method()`** borrow the inner value **in place**
  without copying it — always prefer `&.` over `(*opt).method()` for `String`,
  structs, and `@nocopy` values:

```cxy
var name: String? = "cxy".S
if name && !name&.empty() {
    println("length = ", name&.size())
}
```

### Optional chaining (`?.` and `?.[]`)

Chain member reads, method calls, and index operations across optionals without
nested `if` blocks. Each `?.` or `?.[]` evaluates the receiver once and
short-circuits to `null` if it is empty:

```cxy
var city = user?.address?.city         // String?
var upper = maybeTag?.trim()           // strview?
var first = maybeVec?.[0]              // Elem?
var port = maybeMap?.["port".S]        // u16?
```

### Null coalescing (`??`, `??=`, and `?? return`)

Cxy provides three forms of null coalescing, all of which evaluate the
right-hand side **lazily** (only when the left-hand side is `null`):

1. **Fallback value (`??`)**: unwrap or substitute a default:

   ```cxy
   var port = cfg.port ?? 8080.u16
   var first = maybeVec?.[0] ?? 0
   ```

2. **Coalescing assignment (`??=`)**: populate an optional only if it is
   currently `null`:

   ```cxy
   var port: u16? = null
   port ??= 8080.u16   // assigns 8080
   port ??= 9090.u16   // skipped because `port` is already set
   ```

3. **Diverging coalesce (`?? return`, `?? break`, `?? continue`, `?? raise`)**:
   unwrap or exit the enclosing function or loop cleanly on one line (running
   all `defer` blocks and RAII destructors):

   ```cxy
   func lookupPort(ports: &const HashMap[String, u16], key: strview): u16 {
       var found = ports.[String(key)] ?? return 8080.u16
       return found
   }

   for raw in lines {
       var parsed = parseLine(raw) ?? continue
       process(&parsed)
   }
   ```

### Scoped optional bindings (`if var`, `if const`, `while var`)

Bind an optional directly in an `if` or `while` header so the binding exists
only when a value is present and goes out of scope immediately afterward. Note
that for an optional `T?`, `if var`, `if const`, and `while var` **keep the
binding as `T?`** — they do **not** auto-unwrap it — so read the inner value
with `*x` or borrow members in place with `x&.field` / `x&.method()`:

```cxy
if var cfg = loadConfig(path) {
    println("host=", cfg&.host, " port=", cfg&.port)
}

if const n = parsePort(raw) {
    println("port=", *n)
}

while var msg = queue.pop() {
    handle(*msg)        // or `msg&.process()` to borrow in place
}
```

---

## Where to Go Next

- [Generics & Contracts](generics.md) — parameterize structs, classes, enums,
  interfaces, and extensions with type bounds, `@contract`, and `where`.
- [Memory Management & Ownership](memory.md) — deep dive into RAII, moves,
  borrowing, and weak references.
- [Error Handling & Exceptions](exceptions.md) — checked `!T` errors, `catch`,
  `catch match`, and `defer!`.
- [Compile-Time Programming & Reflection](comptime.md) — inspect struct fields,
  enum variants, and types at compile time.
