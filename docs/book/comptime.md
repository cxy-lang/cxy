# Compile-Time Programming and Reflection

Cxy lets you evaluate expressions, inspect types, enforce generic contracts,
and generate specialized code **at compile time** — with zero runtime
reflection tables and zero binary overhead. Compile-time evaluation runs
alongside type checking, so full type information is available on every
expression and generic parameter.

## Comptime Basics

- **Comptime statements and declarations** are prefixed with `#` (`#const`,
  `#if`, `#for`).
- **Comptime expressions** interpolated into runtime code or types are enclosed
  in `#{ ... }`.
- **Type values** are written with a `#` prefix: `#i32`, `#String`, `#User`,
  `#(bool, i32, string)`.
- **Generic type parameters** (`func foo[T](...)`) are inherently comptime
  values inside the generic body.

### Comptime variables (`#const`)

Declare compile-time bindings with `#const` (`var` is not used for top-level
`#` declarations). Bindings can hold numbers, booleans, characters, strings,
ranges, tuples, type values, or reflection metadata, and can be updated inside
`#{ ... }`:

```cxy
#const LIMIT = 64
#const T = typeof!(true)          // #bool
#const PAIR = #(i32, string)

#const count = 0
#{ count = count + 1 }
```

Standard operators work at compile time on literals and comptime values:

- Arithmetic, bitwise, comparison, and boolean operators (`+`, `-`, `*`, `/`,
  `<<`, `==`, `!=`, `&&`, `||`, `!`)
- Ranges: half-open (`0..5`) and inclusive (`0..=5`)
- Membership checks: `#if (#T in (#i32, #i64, #u32, #u64))`, `#if (N in 0..=10)`,
  `#if (K !in (1, 2, 3))`
- Expression `if`: `#const SIZE = if IS_WIDE { 64 } else { 32 }`
- Comptime string formatting: `#const GETTER = f"get_{M.name}"` (when all
  interpolated values are known at compile time)

### Conditional compilation (`#if` / `else #if` / `else`)

`#if` evaluates a compile-time boolean condition and compiles only the active
branch. Unselected branches are discarded completely and emit no code:

```cxy
#const T = #i32

#if (T == #i32) {
    info!("type is {t}", #T)
}

#if (sizeof!(T) == 2) {
    println("16-bit")
} else #if (sizeof!(T) == 4) {
    println("32-bit")
} else {
    println("other size: ", #{sizeof!(T)})
}
```

Use `defined NAME` to test platform defines or flags passed via `-D NAME`:

```cxy
#if (defined MACOS) {
    // macOS-specific implementation
} else #if (defined LINUX) {
    // Linux-specific implementation
}
```

Notice that `else` attached to `#if` does not need a `#` prefix (while chained
conditions use `else #if`).

### Compile-time loops (`#for`)

`#for (const item: collection) { ... }` iterates over any compile-time
enumerable collection — literal ranges (`0..3`, `1..=3`), string literals,
array literals, type members, enum variants, or comptime lists — and **unrolls**
its body directly into the surrounding code:

```cxy
#for (const i: 0..3) {
    println(#{i})
}
// Unrolls to:
// println(0)
// println(1)
// println(2)
```

`#for` loops can be nested and may contain `#if` checks or pure compile-time
work that emits no runtime code at all:

```cxy
#const T = #(bool, i32, string)
#for (const i: 0..T.membersCount) {
    #const M = typeat!(T, i)
    info!("member {u64} is {t}", i, #M)
}
```

### Tuple type transformations

Transform or filter a tuple type into a new tuple type with backtick syntax:

```text
#`T as M, i => transform(M, i), condition(M, i)?`
```

For each element `M` at index `i` in tuple `T`, if the optional `condition`
holds, `transform(M, i)` is added to the resulting tuple type:

```cxy
#const T = #(bool, string, String)

// Wrap every member as a reference: #(&bool, &string, &String)
#const Refs = #`T as M, i => &M`

// Keep only string types: #(string, String)
#const Strs = #`T as M, i => M, M.isString`

// Reverse the tuple: #(String, string, bool)
#const Rev = #`T as M, i => typeat!(T, T.membersCount - i - 1)`
```

## Builtin Comptime Macros

Cxy provides built-in macros evaluated during type checking and compile-time
evaluation.

### Layout and size

| Macro | Description |
| --- | --- |
| `sizeof!(X)` | Byte size of type `X` (e.g. `sizeof!(#i64)`) or of the type of expression `X` |
| `alignof!(#T)` | Target ABI alignment in bytes of type `T` |
| `offsetof!(#T, "field")` | Byte offset of `"field"` inside struct/class `T` |
| `len!(x)` | Length of a string literal, fixed array, range (`len!(0..=5) == 6`), slice, or struct with a `len` field |

### Type inspection and relations

| Macro | Description |
| --- | --- |
| `typeof!(expr)` | Compile-time type of `expr` |
| `base_of!(#T)` | Base class of a class, underlying type of a `@distinct` type, or tag backing integer type of an `enum` |
| `is_base_of!(#Base, #T)` | `true` if `Base` is a base class or explicit interface of `T` |
| `implements!(#T, #I)` | `true` if `T` implements interface `I` (explicitly via `:: I` or structurally, including in-scope `extend` methods) |
| `has_member!(#T, "name" [, #Sig])` | `true` if `T` has member `"name"` (optionally matching type `#Sig`), including properties and in-scope `extend` methods |
| `has_type!(#T, :Alias)` | `true` if `T` (or module `T`) defines type alias `Alias` |
| `typeat!(#Tuple, i)` | Type at index `i` of a tuple type |
| `indexof!(#Tuple, #M)` | Integer index of type `M` inside a tuple type |
| `lambda_of!(#F)` | Closure/lambda representation type for function type `F` |

```cxy
struct Cat {
    type Id = i64
    func sound(): string => "meow"
}

#const canSound = has_member!(#Cat, "sound", #func() -> string)   // true
#const hasId = has_type!(#Cat, :Id)                               // true
```

### Compile-time diagnostics and assertions

| Macro | Description |
| --- | --- |
| `require!(cond [, fmt, ...args])` | Fails compilation with a diagnostic if compile-time `cond` is `false` |
| `error!(fmt, ...args)` | Emits a compile-time error and stops compilation |
| `warn!(fmt, ...args)` | Emits a compile-time warning |
| `info!(fmt, ...args)` | Prints a compile-time informational message |
| `assert!(cond)` | Emits a **runtime** assertion that prints the source location and aborts if `cond` is `false` |

Diagnostic format strings accept static placeholders such as `{t}` (type),
`{s}` (string), `{i64}`, and `{u64}`:

```cxy
func checkLayout[T]() {
    require!(sizeof!(#T) <= 64, "type {t} is too large ({u64} bytes)", #T, sizeof!(#T))
}
```

### Source location and code construction

| Macro | Description |
| --- | --- |
| `file!`, `line!`, `column!`, `func!` | Current source file path, line number, column number, and enclosing function name |
| `mk_ident!(a, ...parts)` | Builds an identifier by concatenating parts |
| `mk_str!(a, ...parts)` | Builds a compile-time string literal by concatenating parts |
| `mk_integer!(n)` | Builds an integer literal |
| `cstr!(s)` | Converts a `string` literal to C-style `^const char` |
| `mk_ast_list!()`, `ast_list_add!(list, node)` | Builds an expandable list of expressions or fields |
| `mk_field!(name, T [, def])` | Builds a struct/class field declaration at compile time |
| `mk_field_expr!(name, val)` | Builds a struct literal field initializer |
| `mk_struct_expr!(fields)`, `mk_tuple_expr!(items)` | Builds a struct or tuple literal expression from an AST list |

```cxy
#const list = mk_ast_list!()
ast_list_add!(list, mk_field_expr!(:name, "Turtle"))
ast_list_add!(list, mk_field_expr!(:age, 105.i32))
var pet = mk_struct_expr!(list)
// Equivalent to: var pet = { name: "Turtle", age: 105.i32 }
```

## Compile-Time Functions (`@comptime func`)

When compile-time logic needs local variables, loops, recursion, or reuse
across modules, mark a function with `@comptime`:

```cxy
module meta

@comptime
pub func unwrapDistinct(T: auto): auto {
    if T.isDistinct {
        return unwrapDistinct(T.targetType)
    }
    return T
}

@comptime
pub func nextPow2(n: i64): i64 {
    var p = 1.i64
    while p < n {
        p <<= 1
    }
    return p
}

@comptime
pub func jsonFieldName(M: auto): string {
    var renamed = M.attributes.["json"].["name"]
    if renamed {
        return renamed
    }
    return M.name
}
```

Import and call `@comptime func`s anywhere a compile-time value is expected —
`#if`, `#const`, `#for`, `require!`, type positions (`#{fn(#T)}`), array
lengths, or ordinary expressions (where the call folds directly to a constant):

```cxy
import { unwrapDistinct, nextPow2, jsonFieldName } from "./meta.cxy"

@distinct type UserId = u64

#const RawId = unwrapDistinct(#UserId)
var raw: #{RawId} = 42
var scratch: [u8, nextPow2(sizeof!(#Header))] = []
```

Key rules for `@comptime func`:

- **Ordinary control flow:** Inside a `@comptime func`, write normal `var`,
  `const`, `if`/`else`, `for`, `while`, `switch`, `break`, `continue`,
  `return`, and recursion — no `#` prefixes are needed.
- **Value and type polymorphism:** Parameters and return types can be concrete
  comptime types (`bool`, `i64`, `f64`, `char`, `string`) or `auto` (accepting
  or returning `#Type`, member metadata, attributes, tuples, and arrays).
- **Pure compile-time execution:** `@comptime func`s are never emitted into the
  final binary. All arguments must be known at compile time (passing a runtime
  variable is a compile error), and runtime globals or I/O cannot be accessed.
- **Safety limits:** Execution enforces step and recursion depth limits so a
  buggy compile-time loop reports a clear diagnostic instead of hanging the
  compiler.

## Code-Building `@comptime func` (`Ast` and `quote!`)

A `@comptime func` whose return type is `Ast` can emit reusable, type-checked
runtime code fragments using `quote! { ... }`. Each `quote!` appends a code
fragment while capturing the current compile-time variables for any `#{ ... }`
splices inside it:

```cxy
@comptime
pub func unrollPrint(n: i32): Ast {
    for i in 0..n {
        quote! { println("step ", #{i}) }
    }
}

@comptime
pub func findFieldIndex(T: auto, target: Ast): Ast {
    for F in T.fields {
        quote! {
            if #{target} == #{F.name} {
                return #{F.index}
            }
        }
    }
    quote! { return -1 }
}
```

Splice an `Ast`-returning function into runtime code with `#{ ... }`:

```cxy
func fieldIndex[T](name: string): i64 {
    #{ findFieldIndex(#T, name) }
}

func main() {
    #{ unrollPrint(3) }
}
```

Notice the clean separation between compile-time and emitted code:

- `return` **outside** `quote!` exits the `@comptime func` early and returns
  the fragments collected so far.
- `return` **inside** `quote!` is emitted as a runtime `return` statement.
- Parameters typed `Ast` (such as `target: Ast` above) capture the caller's
  unevaluated expression so runtime values can be spliced safely via
  `#{target}`.
- Quoted fragments are hygienic: free names resolve in the defining module
  first, while `#{...}` splices evaluate against the comptime variables in
  scope at the `quote!` site.

## Type Reflection

Every compile-time type value (`#T` or a generic parameter `T`) exposes
built-in reflection properties.

### Type category and capability predicates

| Property | `true` when `T` is... |
| --- | --- |
| `T.isPrimitive` | A built-in primitive type |
| `T.isInteger`, `T.isSigned`, `T.isUnsigned` | An integer / signed integer / unsigned integer |
| `T.isFloat`, `T.isNumber` | A floating-point type / any integer or float |
| `T.isBoolean`, `T.isChar`, `T.isString` | `bool` / `char` or `wchar` / `string`, `String`, or `strview` |
| `T.isVoid`, `T.isNever` | `void` / `Never` |
| `T.isPointer`, `T.isReference` | Raw pointer `^T` / reference `&T` |
| `T.isOptional`, `T.isResultType` | Optional `T?` / fallible `!T` |
| `T.isArray`, `T.isSlice`, `T.isTuple`, `T.isUnion` | Fixed array / slice / tuple / untagged union |
| `T.isStruct`, `T.isAnonymousStruct` | Named `struct` / anonymous struct |
| `T.isClass`, `T.isInterface` | `class` / `interface` |
| `T.isEnum` | Plain integer-backed `enum` (`false` for tagged payload enums) |
| `T.isTaggedEnum` | Tagged payload `enum` (ADT) |
| `T.isDistinct` | `@distinct` newtype (orthogonal: `isStruct`/`isInteger`/etc. are `false`) |
| `T.isFunction`, `T.isClosure` | Function type / closure |
| `T.isGeneric` | Instantiated generic nominal type (e.g. `Vector[i32]`) |
| `T.isDestructible`, `T.hasDeinit` | Needs destruction / defines `` `deinit` `` |
| `T.isCopyable` | Safe to copy (recursively checks `@nocopy`, fields, elements, and variant payloads) |
| `T.hasBase` | A class with a base class |

### Related types and signatures

| Property | Meaning |
| --- | --- |
| `T.name` | Type name as a `string` |
| `T.targetType` | Underlying type for `@distinct`, optional `T?`, or result `!T` |
| `T.elementType` | Element type of an array or slice |
| `T.pointedType` | Pointee type of a pointer `^T` |
| `T.strippedType` | Inner type after stripping pointer/reference |
| `T.baseType` | Base class type of a `class` |
| `T.interfaces` | List of interfaces directly implemented by `T` (`:: I`) |
| `T.typeArgs`, `T.typeArgsCount` | Type arguments of an instantiated generic type (e.g. `(#HashMap[String, i32]).typeArgs.[0] == #String`) |
| `F.returnType`, `F.params`, `F.paramsCount`, `F.isThrows` | Return type, parameter types, count, and whether function type `F` throws (`!T`) |
| `F.callable` | Underlying callable function type of a lambda/closure |

### Structs, classes, interfaces, and `@property`

Composite types expose their intrinsic members via:

- `T.members` / `T.membersCount` — all fields, properties, and methods
- `T.fields` / `T.fieldsCount` — fields only
- `T.methods` / `T.methodsCount` — methods only

Each member `M` provides:

| Property | Meaning |
| --- | --- |
| `M.name` | Member name (`string`) |
| `M.T` (or `M.Tinfo`) | Member type (field type, property value type, or method function type with generic arguments substituted) |
| `M.isField`, `M.isProperty`, `M.isFunction` | Member kind |
| `M.hasGetter`, `M.hasSetter` | For `@property` members, whether getter/setter exist |
| `M.isPublic`, `M.isPrivate` | Visibility (respecting `-`, `@private`, and `_name` conventions) |
| `M.isStatic`, `M.isConst` | Whether the member is `@static` or `const` |
| `M.index` | Zero-based field index |
| `M.attributes` | Attributes attached to this member |

#### `@property` reflection

A getter/setter `@property` pair with the same name is represented as a single
entry in `T.members` with `M.isProperty == true`, `M.hasGetter`, `M.hasSetter`,
and `M.T` equal to the property's value type:

- `has_member!(#Rect, "area", #f64)` matches a readable `@property` by its value
  type (just like a field).
- Accessing `obj.#{M.name}` inside a `#for` loop automatically invokes the
  getter on read and the setter on write.

#### `extend` blocks and reflection

`has_member!(#T, "method")` and `implements!(#T, #I)` see both intrinsic
members and in-scope `extend T` methods/properties. Meanwhile, `T.members`,
`T.fields`, and `T.methods` always remain **intrinsic-only**, so importing a
helper extension never alters structural serialization or field counts.

### Attributes and annotations (`T.attributes` and `T.annotations`)

Inspect attributes on types, fields, properties, or enum variants with the
comptime index operator `.[key]`. Missing keys evaluate to `null` (falsy in
`#if` / `if`):

```cxy
@json(name: "user_id")
@tag(10, "primary")
struct Record {
    @skip
    secret: String
    id: i64
}

#const jsonAttr = (#Record).attributes.["json"]
#if (jsonAttr) {
    #const wireName = jsonAttr.["name"]     // "user_id"
}

#const tagAttr = (#Record).attributes.["tag"]
#const tagCode = tagAttr.[0]                // 10 (positional parameter)
#const tagKind = tagAttr.[1]                // "primary"
```

Struct/class annotations (`` `key = value ``) work the same way via
`T.annotations.["key"]`.

### `@distinct` newtypes

`@distinct` creates a strongly typed wrapper with zero runtime cost. Its
reflection properties stay orthogonal so generic code can handle newtypes
explicitly without confusing them with raw primitives or structs:

```cxy
@distinct @json("user_id") pub type UserId = u64
```

| Expression | Result |
| --- | --- |
| `(#UserId).isDistinct` | `true` (`isInteger` and `isStruct` are `false`) |
| `(#UserId).targetType` | `#u64` |
| `base_of!(#UserId)` | `#u64` |
| `sizeof!(#UserId)` / `alignof!(#UserId)` | `8` / `8` (delegates to underlying type) |
| `(#UserId).isDestructible` / `isCopyable` | Delegates to underlying type |
| `(#UserId).attributes.["json"]` | Reads attributes attached to `UserId` |

### Plain enums and tagged `enum` ADTs

Cxy distinguishes plain integer-backed enums (`T.isEnum == true`) from payload-
carrying tagged enums (`T.isTaggedEnum == true`). Keeping these predicates
separate ensures generic code that casts plain enums to integers never breaks
on tagged ADTs.

Given a tagged enum:

```cxy
enum Event : u8 {
    Ping,
    Click(i32, i32),
    Error(msg: String, code: i32),

    const func isPing(): bool => this is .Ping
}
```

#### Type-level enum properties

| Expression | Plain `enum Color : u8` | Tagged `enum Event : u8` |
| --- | --- | --- |
| `T.isEnum` | `true` | `false` |
| `T.isTaggedEnum` | `false` | `true` |
| `base_of!(#T)` | `#u8` | `#u8` (tag backing type; defaults to `#u32`) |
| `T.variants` / `T.variantsCount` | list of variants / count | list of variants / count |
| `T.methods` | methods on enum | methods on enum (e.g. `isPing`) |
| `T.isDestructible` / `T.isCopyable` | `false` / `true` | Reflects whether any variant payload is destructible / non-copyable |

#### Variant metadata (`V` in `T.variants`)

| Property | Type | Meaning |
| --- | --- | --- |
| `V.name` | `string` | Variant name (`"Ping"`, `"Click"`, `"Error"`) |
| `V.value` | `i64` | Discriminant value (`0, 1, 2, ...` or explicit value) |
| `V.isVariant` | `bool` | `true` |
| `V.isUnit` / `V.hasPayload` | `bool` | Whether the variant has no payload / has a payload |
| `V.isNamed` | `bool` | `true` for named-field payloads (`Error(msg: String, code: i32)`) |
| `V.T` | `Type` | `#void` for unit; scalar `T0` for single-field; tuple `#(i32, i32)` for positional multi-field; anonymous struct `{ msg: String, code: i32 }` for named payloads |
| `V.fields` | list | Payload fields (`F.name`, `F.T`, `F.isField`, `F.index`) |
| `V.attributes` | attr map | Attributes attached to the variant |

#### Matching, testing, and constructing variants dynamically

1. **`#for` inside `match`** compiles to a single O(1) tag switch while keeping
   normal borrow/move ownership rules:

   ```cxy
   func variantName[T](val: &const T): string {
       match *val {
           #for (const V: T.variants) {
               #if (V.isUnit) {
                   .#{V.name} => return V.name
               } else {
                   .#{V.name}(_) => return V.name
               }
           }
       }
   }
   ```

2. **Variant predicate (`is .Variant` / `is .#{V.name}`)** tests the active tag
   directly in both regular and comptime-unrolled code:

   ```cxy
   if event is .Ping {
       handlePing()
   }
   ```

3. **Dynamic construction (`T.#{V.name}` / `T.#{V.name}(args...)`)** builds a
   plain enum constant, a unit variant, or a payload variant from comptime
   metadata:

   ```cxy
   func parseUnitVariant[T](name: strview): T? {
       #for (const V: T.variants) {
           #if (V.isUnit) {
               if name == #{V.name}.s {
                   return T.#{V.name}
               }
           }
       }
       return null
   }
   ```

## Generic Contracts

Constrain generic type parameters directly in function, `struct`, `class`, and
`extend` signatures using `+` (AND), `|` (OR), `!` (NOT), and parentheses:

```cxy
// 1. Interfaces and base classes (`+` requires all)
func describe[T: Named + Measurable](x: &const T): String {
    return f"{x.name()}:{x.size()}"
}

// 2. Allowed type sets (`|` matches any)
func formatScalar[T: string | i32 | f64](v: T): String { ... }

// 3. Built-in type predicates
func dumpStruct[T: isStruct](x: &const T) { ... }
func cloneStruct[T: isStruct + isCopyable](x: &const T): T => @copy *x
func toHashKey[T: isInteger | isString | isEnum](k: T): u64 { ... }
func nonPointer[T: !isPointer](x: T) { ... }

// 4. Reusable `@contract` predicates (1 parameter, returns `bool`)
@contract
pub func Serializable(T: auto): bool {
    if T.isDistinct {
        return Serializable(T.targetType)
    }
    return T.isPrimitive || T.isString || T.isEnum || T.isStruct || T.isTaggedEnum
}

func encode[T: Serializable](value: &const T): String { ... }

// 5. Generic types and conditional extensions
struct Cache[T: isStruct + isCopyable] { ... }
pub extend[T: Named + Measurable] Vector[T] { ... }
```

For constraints that relate multiple type parameters or benefit from a custom
compile-time error message, use `require!` inside the function body:

```cxy
func bitCopy[Src, Dst: isCopyable](src: &const Src, dst: &Dst) {
    require!(sizeof!(#Src) == sizeof!(#Dst), "Src and Dst must have the same size")
    ...
}
```

Contracts are verified immediately at call or instantiation sites, producing
clear diagnostics instead of deep template errors.

## Putting It All Together: A Zero-Overhead Generic Serializer

The example below combines `@comptime func`, `@contract`, `@distinct`
unwrapping, attribute inspection (`@skip`, `@json`), public field filtering,
`@property` access, and `#for` inside `match` on tagged `enum`s into a single
generic JSON serializer. Every branch and loop is resolved at compile time —
each concrete `toJson(&x)` instantiation compiles down to straight-line writes:

```cxy
@comptime
func wireName(M: auto): string {
    var custom = M.attributes.["json"].["name"]
    if custom {
        return custom
    }
    return M.name
}

@comptime
func shouldSerializeMember(M: auto): bool {
    if M.attributes.["skip"] {
        return false
    }
    if M.isField {
        return M.isPublic
    }
    // Include readable properties explicitly marked `@json`
    if M.isProperty && M.hasGetter && M.attributes.["json"] {
        return true
    }
    return false
}

@contract
pub func JsonSerializable(T: auto): bool {
    if T.isDistinct {
        return JsonSerializable(T.targetType)
    }
    if T.isBoolean || T.isNumber || T.isString || T.isEnum {
        return true
    }
    if T.isStruct {
        for M in T.members {
            if shouldSerializeMember(M) && !JsonSerializable(M.T) {
                return false
            }
        }
        return true
    }
    if T.isTaggedEnum {
        for V in T.variants {
            if V.hasPayload {
                for F in V.fields {
                    if !JsonSerializable(F.T) {
                        return false
                    }
                }
            }
        }
        return true
    }
    return false
}

pub func writeJson[T: JsonSerializable](os: &String, val: &const T) {
    #if (T.isDistinct) {
        #const Raw = T.targetType
        var inner: #{Raw} = <#{Raw}>(*val)
        writeJson(os, &inner)
    } else #if (T.isBoolean) {
        os << (*val ? "true" : "false")
    } else #if (T.isNumber) {
        os << *val
    } else #if (T.isString) {
        os << "\"" << *val << "\""
    } else #if (T.isEnum) {
        match *val {
            #for (const V: T.variants) {
                .#{V.name} => os << "\"" << #{V.name} << "\""
            }
        }
    } else #if (T.isStruct) {
        os << "{"
        #const emitted = 0
        #for (const M: T.members) {
            #if (shouldSerializeMember(M)) {
                #if (emitted > 0) {
                    os << ","
                }
                #{ emitted = emitted + 1 }
                os << "\"" << #{wireName(M)} << "\":"
                #if (M.isField) {
                    writeJson(os, &(*val).#{M.name})
                } else {
                    var propVal = (*val).#{M.name}
                    writeJson(os, &propVal)
                }
            }
        }
        os << "}"
    } else #if (T.isTaggedEnum) {
        match *val {
            #for (const V: T.variants) {
                #if (V.isUnit) {
                    .#{V.name} => os << "{\"type\":\"" << #{V.name} << "\"}"
                } else #if (V.isNamed) {
                    .#{V.name}(p) => {
                        os << "{\"type\":\"" << #{V.name} << "\""
                        #for (const F: V.fields) {
                            os << ",\"" << #{F.name} << "\":"
                            writeJson(os, &p.#{F.name})
                        }
                        os << "}"
                    }
                } else {
                    .#{V.name}(p) => {
                        os << "{\"type\":\"" << #{V.name} << "\",\"value\":"
                        #if (V.fieldsCount == 1) {
                            writeJson(os, &p)
                        } else {
                            os << "["
                            #for (const F: V.fields) {
                                #if (F.index > 0) { os << "," }
                                writeJson(os, &p.#{F.index})
                            }
                            os << "]"
                        }
                        os << "}"
                    }
                }
            }
        }
    }
}

pub func toJson[T: JsonSerializable](val: &const T): String {
    var out = String()
    writeJson(&out, val)
    return out
}
```

Now any matching domain types serialize cleanly with zero boilerplate:

```cxy
@distinct pub type UserId = u64

enum Role : u8 { Admin, Member }

struct Account {
    @json(name: "user_id")
    id: UserId
    name: String
    role: Role
    @skip
    passwordHash: String
    - _internalRev: i32 = 1

    @property @json(name: "is_admin")
    const func isAdmin(): bool => role == .Admin
}

enum AuditEvent {
    Login(id: UserId, ok: bool),
    Logout,
}

func main() {
    var acct = Account{
        id: UserId(42),
        name: "Ada".S,
        role: .Admin,
        passwordHash: "secret".S,
    }
    println(toJson(&acct))
    // {"user_id":42,"name":"Ada","role":"Admin","is_admin":true}

    var ev = AuditEvent.Login(UserId(42), true)
    println(toJson(&ev))
    // {"type":"Login","id":42,"ok":true}
}
```
