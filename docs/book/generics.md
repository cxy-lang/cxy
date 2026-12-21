# Generics & Contracts

Generics let you write reusable functions, data structures, interfaces, and
extensions once and specialize them for any concrete type with **zero runtime
overhead**. Generic contracts (`T: Bound` and `@contract`) and `require!` let you
state exactly what a generic expects from its type parameters so mistakes are
caught clearly at the call site.

---

## Generic Declarations

Generic type parameters always appear in **square brackets** `[T, U]` (which is
why element indexing in Cxy uses `arr.[i]`). You can parameterize functions,
structs, classes, payload enums, interfaces, type aliases, and `extend` blocks.

### Generic functions

```cxy
pub func swap[T](a: &T, b: &T): void {
    var tmp = &&a
    a = &&b
    b = &&tmp
}

pub func clampVal[T](val: T, lo: T, hi: T): T {
    if val < lo { return lo }
    if val > hi { return hi }
    return val
}
```

### Generic structs and classes

```cxy
pub struct Pair[K, V] {
    key: K
    value: V

    const func swapped(): Pair[V, K] => Pair[V, K]{ key: value, value: key }
}

pub class Node[T] {
    value: T
    next: Node[T] = null

    func `init`(value: T, next: Node[T] = null) {
        this.value = &&value
        this.next = next
    }
}
```

### Generic payload enums

Payload enums pair naturally with generics to model typed results, states, or
ASTs:

```cxy
pub enum Outcome[T, E] {
    Ok(T),
    Err(E),

    @property
    const func isOk(): bool => this is .Ok

    const func unwrapOr(fallback: T): T => match this {
        .Ok(v) => v
        .Err(_) => fallback
    }
}

var good = Outcome[i32, String].Ok(42)
var bad: Outcome[i32, String] = .Err("not found".S)
println(good.unwrapOr(0), ", ", bad.unwrapOr(0)) // 42, 0
```

### Generic interfaces and type aliases

```cxy
pub interface Mapper[In, Out] {
    const func apply(v: In): Out
}

pub struct Scale :: Mapper[i32, i64] {
    factor: i64 = 2
    const func apply(v: i32): i64 => <i64>v * factor
}

pub struct Identity[T] :: Mapper[T, T] {
    const func apply(v: T): T => v
}

pub type StringMap[V] = HashMap[String, V]
```

### Generic `extend[T]` blocks

Attach helper methods to every instantiation of a generic type, or restrict
them to types matching a contract:

```cxy
import { Vector } from "stdlib/vector.cxy"

pub extend[T] Vector[T] {
    const func isEmpty(): bool => this.size() == 0

    const func last(): T? {
        if this.size() == 0 { return null }
        return this.[this.size() - 1]
    }
}
```

---

## Type Inference, Explicit Arguments & Defaults

### Type inference at call sites

For generic functions, the compiler infers type parameters from the call
arguments whenever possible:

```cxy
var a = 10
var b = 20
swap(&a, &b)                  // infers T = i32
var c = clampVal(15.5, 0.0, 10.0) // infers T = f64
```

### Explicit type arguments (`foo[f32](...)`)

Supply explicit type arguments in `[...]` whenever a type parameter cannot be
deduced from the arguments (for instance, when it only appears in the return
type) or when you want to pick a specific type explicitly:

```cxy
func zeroOf[T](): T => <T>0

var f = zeroOf[f32]()
var d = clampVal[f64](3, 0, 10)
```

Generic types always receive their type arguments at construction time:

```cxy
var items = Vector[String]()
var pair = Pair[i32, String]{ key: 1, value: "one".S }
```

### Default type parameters

Any trailing generic parameter on a type or function may specify a default type
with `= DefaultType`:

```cxy
pub struct Entry[K, V = String] {
    key: K
    val: V
}

// V defaults to String
var e1 = Entry[i32]{ key: 1, val: "one".S }
// Override the default explicitly
var e2 = Entry[i32, f64]{ key: 2, val: 3.14 }
```

Defaults also work on generic functions and are checked against any contract
bound attached to the parameter:

```cxy
func formatScalar[T: string | i32 | f64 = i32](v: T): String {
    #if (#T == #string) {
        return f"str:{v}"
    } else #if (#T == #i32) {
        return f"i32:{v}"
    } else {
        return f"f64:{v}"
    }
}

var a = formatScalar("hi")    // T = string
var b = formatScalar[](42)    // uses default T = i32
```

---

## Variadic Generics & Compile-Time Value Parameters

### Variadic parameters (`...T` and `...args`)

Cxy supports variadic type packs (`...T`) on generic declarations as well as
variadic function arguments (`...args: auto`) that expand cleanly at compile
time:

```cxy
pub func printJoined(sep: strview, ...args: auto): void {
    #const N = len!(args)
    #for (const i: 0..#{N}) {
        #if (#{i} > 0) { stdout << sep }
        stdout << args.#{i}
    }
    stdout << "\n"
}

printJoined(", ", "alpha", 42, true) // prints: alpha, 42, true
```

You can also forward a variadic pack directly into another call with `...args`:

```cxy
pub func logInfo(...args: auto): void {
    stdout << "[INFO] "
    println(...args)
}
```

### Compile-time value parameters (`#{N}`)

Generic parameters are not limited to types — you can pass compile-time
literal constants (integers, strings, booleans, or floats — just like the lane
count in `Simd[f32, 4]`) and splice them into fixed-size array types or
expressions with `#{N}` or `#{N.value}`. Value parameters can also carry
defaults (`N = 8`), and instantiations with different values (such as
`FixedStack[i32, 8]` vs. `FixedStack[i32, 16]`) are distinct, type-safe types:

```cxy
pub struct FixedStack[T, N = 8] {
    - _items: [T, #{N}]
    - _len: u64 = 0

    const func capacity(): u64 => #{N}
    const func size(): u64 => _len
    const func isEmpty(): bool => _len == 0

    func push(val: T): bool {
        if _len >= #{N} { return false }
        _items.[_len] = &&val
        _len += 1
        return true
    }

    func pop(): T? {
        if _len == 0 { return null }
        _len -= 1
        return &&_items.[_len]
    }
}

var stk = FixedStack[i32]{}       // uses default capacity N = 8
var big = FixedStack[i32, 32]{}   // capacity N = 32
stk.push(10)
stk.push(20)
println(stk.pop() ?? -1)          // 20
```

Inside any generic body, `#T` evaluates to the compile-time type value of `T`,
so you can query `sizeof!(#T)`, `alignof!(#T)`, `T.isCopyable`, `T.fields`,
and branch with `#if` (see [Compile-Time Programming & Reflection](comptime.md)).

---

## Generic Contracts & Bounds

Unconstrained generics only catch missing methods or unsupported operations
after substitution inside the body. **Generic contracts** let you express type
requirements directly in the declaration signature using `T: Bound`.

Contracts are checked at every call site and type instantiation, giving clear
error messages that point directly to the caller's argument.

### Interface and base-class bounds

Constrain a type parameter to an interface or a base class:

```cxy
pub interface Printable {
    const func display(): String
}

pub interface Measurable {
    const func size(): u64
}

pub func show[T: Printable](x: &const T): void {
    println(x.display())
}
```

Interface bounds give you two important guarantees:

1. **Nominal and structural matching**: a type satisfies `T: Printable` if it
   explicitly declares `:: Printable`, **or** if it provides every required
   method/property (including methods added via an in-scope `extend` block).
2. **Checked inside the generic body**: calling `x.display()` inside `show` is
   verified against `Printable` immediately, even before `show` is called.

Class bounds (`T: BaseEntity`) accept `BaseEntity` and any subclass derived
from it.

### Combining bounds: `+`, `|`, `!`, and `(...)`

Generic bounds form a small boolean algebra that works uniformly across
interfaces, classes, concrete types, built-in predicates, and `@contract`
functions:

| Operator | Meaning | Example |
| --- | --- | --- |
| `A + B` | Must satisfy **both** `A` and `B` | `T: Printable + Measurable` |
| `A \| B` | Must satisfy **either** `A` or `B` | `T: i32 \| f32 \| string` |
| `!A` | Must **not** satisfy `A` | `T: !String`, `T: !isPointer` |
| `( ... )` | Grouping for precedence | `T: !isPointer + (isStruct \| isEnum)` |

#### Combined interface & class bounds

```cxy
pub func summarize[T: Printable + Measurable](x: &const T): String =>
    f"{x.display()} ({x.size()} bytes)"

pub func describeEntity[T: BaseEntity + Printable](e: &const T): String =>
    f"#{e.entityId()} {e.display()}"
```

#### Union (allowed type set) bounds

Restrict a generic function to a closed set of concrete types:

```cxy
pub func toLabel[T: i32 | f32 | string](v: T): String {
    #if (#T == #string) {
        return f"text:{v}"
    } else #if (#T == #i32) {
        return f"int:{v}"
    } else {
        return f"float:{v}"
    }
}
```

#### Negated bounds

Exclude types that should not be accepted by a generic:

```cxy
pub func passValue[T: !isPointer](x: T): T => x
pub func formatNonString[T: !String + Printable](x: &const T): String => x.display()
```

### Built-in type predicate bounds

Any boolean compile-time type property can be used directly as a bound without
prefixing `#T`:

```cxy
pub func addNums[T: isInteger | isFloat](a: T, b: T): T => a + b

pub func cloneStruct[T: isStruct + isCopyable](x: &const T): T => @copy x

pub func hashKeyKind[T: isInteger | isString | isEnum](k: T): strview {
    #if (T.isInteger) { return "int" }
    else #if (T.isString) { return "string" }
    else { return "enum" }
}
```

Common built-in predicates available in bounds:

| Category | Predicates |
| --- | --- |
| Primitives & numbers | `isPrimitive`, `isNumber`, `isInteger`, `isSigned`, `isUnsigned`, `isFloat`, `isBoolean`, `isChar`, `isVoid`, `isNever` |
| Strings | `isString` (`string`, `strview`, and `String`) |
| Nominal types | `isStruct`, `isClass`, `isInterface`, `isEnum` (plain integer enums), `isTaggedEnum` (payload enums), `isDistinct` |
| Compound types | `isPointer`, `isReference`, `isOptional`, `isResult`, `isArray`, `isSlice`, `isTuple`, `isUnion`, `isFunction` |
| Ownership & generics | `isCopyable`, `isDestructible`, `isGeneric` |

### Reusable `@contract` definitions

When a constraint combines several checks — or recurses through wrappers like
`@distinct` — define a reusable concept with `@contract`.

A `@contract` function runs strictly at compile time (it implies `@comptime`),
takes **one** parameter (`T: auto`), and returns `bool`. Ordinary functions
without `@contract` cannot be used as generic bounds.

```cxy
@contract
pub func Serializable(T: auto): bool {
    if T.isDistinct {
        return Serializable(T.targetType)
    }
    return T.isPrimitive || T.isString || T.isEnum ||
           (T.isStruct && has_member!(#T, "toJson"))
}

@contract
pub func Numeric(T: auto): bool => T.isInteger || T.isFloat
```

Use `@contract` functions anywhere a bound is accepted — including combined
with `+`, `|`, `!`, and qualified across module imports (`codec.Serializable`):

```cxy
pub func sendPayload[T: Serializable](item: &const T): String {
    #if (T.isStruct && has_member!(#T, "toJson")) {
        return item.toJson()
    } else {
        return f"{item}"
    }
}

pub func dot2[T: Numeric](ax: T, ay: T, bx: T, by: T): T => ax * bx + ay * by
```

### Multi-parameter & Layout Constraints (`@contract` and `require!`)

Keep per-type constraints right on the parameter — extract compound or layout
checks into a `@contract`:

```cxy
@contract
pub func SmallPod(T: auto): bool =>
    T.isStruct && T.isCopyable && sizeof!(#T) <= 16

pub struct SmallBox[T: SmallPod] {
    item: T
}

// Conditional extension with per-parameter bounds
pub extend[T: Printable + Measurable + isCopyable] Vector[T] {
    const func totalSize(): u64 {
        var total = 0.u64
        for item in this { total += item.size() }
        return total
    }
}
```

When a check relates **multiple** type parameters or needs a custom diagnostic
message, use `require!` inside the function or constructor body:

```cxy
pub func bitCopySize[Src, Dst: isCopyable](src: &const Src, dst: &Dst): u64 {
    require!(sizeof!(#Src) == sizeof!(#Dst), "Src and Dst must have equal size")
    return sizeof!(#Src)
}
```

---

## Practical End-to-End Examples

### Example 1: Generic fixed-capacity `RingBuffer[T, N]`

This example brings together compile-time value parameters (`#{N}`), `@contract`
validation, `@nocopy`, deterministic RAII, `@property`, optionals (`T?`), and
conditional `extend[T: isCopyable]`:

```cxy
import { Vector } from "stdlib/vector.cxy"

@contract
pub func PositiveCap(N: auto): bool => N.isLiteral && N.value > 0

@nocopy
pub struct RingBuffer[T, N: PositiveCap] {
    - _slots: [T?, #{N}]
    - _head: u64 = 0
    - _count: u64 = 0

    @property
    const func len(): u64 => _count

    @property
    const func capacity(): u64 => #{N}

    @property
    const func isEmpty(): bool => _count == 0

    @property
    const func isFull(): bool => _count == #{N}

    func push(value: T): bool {
        if _count == #{N} { return false }
        var tail = (_head + _count) % #{N}
        _slots.[tail] = &&value
        _count += 1
        return true
    }

    func pop(): T? {
        if _count == 0 { return null }
        var out = &&_slots.[_head]
        _slots.[_head] = null
        _head = (_head + 1) % #{N}
        _count -= 1
        return &&out
    }

    const func peek(): (&const T)? {
        if _count == 0 { return null }
        if _slots.[_head] {
            return &(*_slots.[_head])
        }
        return null
    }
}

// Only copyable RingBuffer[T, N] instances get `toVector()`
pub extend[T: isCopyable, N] RingBuffer[T, N] {
    const func toVector(): Vector[T] {
        var out = Vector[T]()
        var i = 0.u64
        while i < this.len {
            var idx = (this._head + i) % #{N}
            if this._slots.[idx] {
                out.push(*this._slots.[idx])
            }
            i += 1
        }
        return &&out
    }
}
```

### Example 2: Constrained generic algorithms

Using interfaces, `@contract`, and contextual closures together lets you write
expressive, type-safe algorithms that compile down to direct, monomorphized
loops:

```cxy
import { Vector } from "stdlib/vector.cxy"

pub interface Ordered {
    const func lessThan(other: &const This): bool
}

@contract
pub func Comparable(T: auto): bool =>
    T.isNumber || T.isChar || T.isString || implements!(#T, #Ordered)

pub func isLess[T: Comparable](a: &const T, b: &const T): bool {
    #if (T.isNumber || T.isChar || T.isString) {
        return a < b
    } else {
        return a.lessThan(b)
    }
}

/// Returns the smallest element in a non-empty slice, or `null` if empty.
pub func minElement[T: Comparable + isCopyable](items: [T]): T? {
    var n = len!(items)
    if n == 0 { return null }
    var best = items.[0]
    for i in 1..n {
        if isLess(&items.[i], &best) {
            best = items.[i]
        }
    }
    return best
}

/// Filters `items` with `pred` and transforms matching elements with `f`.
pub func filterMap[T, U](
    items: &const Vector[T],
    pred: func(&const T) -> bool,
    f: func(&const T) -> U
): Vector[U] {
    var out = Vector[U]()
    for i in 0..items.size() {
        if pred(&items.[i]) {
            out.push(f(&items.[i]))
        }
    }
    return &&out
}

pub struct Score :: Ordered {
    points: i32
    const func lessThan(other: &const This): bool => points < other.points
}

func demo(): void {
    var nums: [i32, 4] = [12, 5, 19, 8]
    println("min int = ", minElement(slice!(nums, 4)) ?? -1)

    var scores: [Score, 3] = [Score{ points: 30 }, Score{ points: 10 }, Score{ points: 25 }]
    var lowest = minElement(slice!(scores, 3))
    if lowest {
        println("lowest score = ", lowest&.points)
    }

    var values = Vector[i32]()
    values.push(1)
    values.push(4)
    values.push(7)
    values.push(10)

    var doubledEvens = filterMap(
        &values,
        (x) => x % 2 == 0,
        (x) => x * 2
    )
    println("count = ", doubledEvens.size()) // 2 (8, 20)
}
```

---

## Where to Go Next

- [Structs, Classes, Enums, Unions & Optionals](types.md) — full guide to Cxy's
  user-defined and algebraic types.
- [Compile-Time Programming & Reflection](comptime.md) — `#if`, `#for`,
  `@comptime func`, type reflection, and `quote!` code generation.
- [Memory Management & Ownership](memory.md) — writing leak-free generic
  containers with RAII, moves, and `@nocopy`.
