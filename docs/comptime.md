# Cxy Comptime Reflection & Compile-Time Functions (`cxy-cxy`)

> **Status**: Phases 9A–9C implemented and verified; Phase 9D designed. Builds on `cxy-cxy`'s existing `ComptimeEvaluator` (`src/sema/comptime.cxy`) and Wave 1–2 language features (`docs/sugar.md`).
> **Scope**: `cxy-cxy` + `@cxy-core` symbol table. **Not** backported to Stage 0.

---

## 1. Goals & Guiding Principles

1. **Zero runtime overhead**: All reflection, type queries, and `@comptime func` evaluations resolve completely during semantic analysis / IR lowering and emit zero runtime metadata tables or dead code.
2. **Backwards compatible with existing Cxy reflection**: Existing `#if (T.isEnum)`, `#if (T.isStruct)`, `#for (const M: T.members)`, `has_member!`, `base_of!`, and `sizeof!` code keeps identical behavior.
3. **Orthogonal type predicates**: New type categories (`@distinct`, tagged `enum`) have dedicated predicates (`T.isDistinct`, `T.isTaggedEnum`) rather than masquerading as plain `isStruct` / `isEnum` / `isInteger` and tripping generic code.
4. **Composable with generics & modules**: Every reflection property substitutes instantiated generic parameters, respects module scoping (e.g., `extend` visibility), and works inside reusable `@comptime func` helpers.

---

## 2. Type Reflection Reference (Phase 9A)

### 2.1 `@distinct` Newtypes

Given `@distinct @json("id") pub type UserId = u64` and `@distinct type WrappedPt = Point`:

| Expression | Result | Notes |
|---|---|---|
| `T.isDistinct` | `true` | Orthogonal: `isStruct`, `isClass`, `isInteger`, `isPrimitive` are all `false`. |
| `T.targetType` | `#u64` / `#Point` | Underlying type (mirrors `Optional`, `Pointer`, `Slice`, `Array`). |
| `base_of!(#T)` | `#u64` / `#Point` | Same underlying type (mirrors `base_of!` on plain enums and classes). |
| `sizeof!(#T)` | `8` / `sizeof!(#Point)` | Delegates to the underlying type's size (and `alignof!(#T)` to its alignment). |
| `T.isDestructible` | delegates to underlying | `true` if underlying type requires destruction. |
| `T.isCopyable` | delegates to underlying | `false` if underlying type is `@nocopy` or non-copyable. |
| `T.attributes` | `AttrMap` | Reads attributes attached to `TypeDecl` (e.g. `T.attributes.["json"]`). |
| `has_member!(#T, "m")` | checks in-scope `extend T` | Supports extension methods and `@property` extensions on `UserId`. |

---

### 2.2 Named Payload `enum` ADTs (Tagged Enums)

Given:
```cxy
enum Event : u8 {
    Ping,
    Click(i32, i32),
    Error(msg: String, code: i32),

    const func isPing(): bool => match this {
        .Ping => true
        ... => false
    }
}
```

#### Type-level properties

| Expression | Plain `enum Color : u8` | Tagged `enum Event : u8` |
|---|---|---|
| `T.isEnum` | `true` | **`false`** (keeps existing `#if (T.isEnum)` integer-cast code safe) |
| `T.isTaggedEnum` | `false` | **`true`** |
| `base_of!(#T)` | `#u8` | `#u8` (tag integer backing type; defaults to `#u32`) |
| `sizeof!(#T)` | `1` | `tag size + padding + max(variant payload sizes)` |
| `T.variants` | `[VariantMeta...]` | `[VariantMeta...]` |
| `T.variantsCount` | `3` | `3` |
| `T.methods` | `[MemberMeta...]` | `[MemberMeta...]` (e.g. `isPing`) |
| `has_member!(#T, "isPing")` | checks `EnumSig.methods` + `extend` | `true` |
| `T.isDestructible` | `false` | `true` if any variant payload is destructible |
| `T.isCopyable` | `true` | `false` if any variant payload is non-copyable |

#### Variant metadata (`V` in `T.variants`)

| Property | Type | Meaning |
|---|---|---|
| `V.name` | `string` | Variant identifier (`"Ping"`, `"Click"`, `"Error"`) |
| `V.value` | `i64` | Discriminant value (explicit value for plain enums; `0, 1, 2, ...` tag for tagged enums) |
| `V.isVariant` | `bool` | `true` |
| `V.isUnit` | `bool` | `true` for unit variants (`Ping`) and all plain enum options |
| `V.hasPayload` | `bool` | `!V.isUnit` |
| `V.isNamed` | `bool` | `true` if payload fields are named (`Error(msg: String, code: i32)`), `false` for unit/positional |
| `V.T` | `Type` | `#void` for unit; `T0` for single-field (`Int(i64)` → `#i64`); tuple `#(i32, i32)` for positional multi-field; anonymous struct `{ msg: String, code: i32 }` for named payloads (generic args substituted) |
| `V.fields` | `[MemberMeta]` | Empty for unit; one `MemberMeta` per payload field (`F.name`, `F.T`, `F.isField`, `F.index`) |
| `V.attributes` | `AttrMap` | Attributes on the variant declaration |

#### Runtime Dispatch & Dynamic Construction

1. **`#for` inside `match`** (compiles to a single O(1) `switch (val.tag)` and reuses `match`'s borrow/move RAII rules):
   ```cxy
   match val {
       #for (const V: T.variants) {
           #if (V.isUnit) {
               .#{V.name} => os << V.name
           } else #if (V.isNamed) {
               .#{V.name}(p) => {
                   // `p` has anonymous-struct view of named fields: `p.#{F.name}`
                   #for (const F: V.fields) { ... }
               }
           } else {
               .#{V.name}(p) => {
                   // `p` has type `V.T` (scalar for 1-field, tuple for N-field)
                   serialize(os, &p)
               }
           }
       }
   }
   ```
2. **Variant predicate (`val is .Variant` and `val is .#{V.name}`)**:
   - Works in both ordinary code (`if event is .Ping { ... }`) and comptime loops (`if val is .#{V.name} { ... }`).
   - Lowers directly to `val.tag == TAG`.
3. **Dynamic construction (`T.#{V.name}` and `T.#{V.name}(args...)`)**:
   - `T.#{V.name}` constructs a plain enum constant or a tagged-enum unit variant.
   - `T.#{V.name}(args...)` constructs a tagged-enum payload variant.

---

### 2.3 `@property` Reflection

On a struct, class, or interface:
- Getter + setter pairs with the same name are **deduplicated** into a single `MemberMeta` entry in `T.members`:
  - `M.isProperty == true`, `M.isField == false`, `M.isFunction == false`
  - `M.hasGetter` (`bool`), `M.hasSetter` (`bool`)
  - `M.T` = the property's value type (e.g. `#i32`)
  - `M.attributes` = merged attributes from getter/setter
- **`has_member!(#T, "area", #i32)`**: matches readable `@property` against value type `#i32` (interchangeable with fields; does **not** falsely match `#func() -> i32`).
- **`obj.#{M.name}`**: dispatches to the `@property` getter on read and setter on write when `M.name` resolves to a property.

---

### 2.4 `extend` Extension Methods

- **`has_member!(#T, name [, sig])`** checks inherent members first, then falls back to **in-scope** `_scope.extensions` (supporting primitives, slices, `@distinct`, enums, generic targets like `extend[T] Vector[T]`, and `@property` extensions).
- **`T.members`, `T.fields`, `T.methods` remain intrinsic-only**: importing a helper extension never alters `T.membersCount` or perturbs structural serialization.

---

### 2.5 Expanded Structural, Modifier & Signature Reflection

#### Member slices & modifiers (`Struct`, `Class`, `Interface`, `Enum`)
- `T.fields` / `T.fieldsCount` — field-only slice of `MemberMeta` (structs, classes, anon structs).
- `T.methods` / `T.methodsCount` — method-only slice of `MemberMeta` (structs, classes, interfaces, enums).
- `T.interfaces` — array of `#InterfaceType` implemented directly by `T` (via `::`).
- On every `MemberMeta` `M`:
  - `M.isPublic` / `M.isPrivate` (`bool`) — respects `-`, `@private`, and `_name` conventions so serializers can skip private backing fields (`#if (M.isField && M.isPublic)`).
  - `M.isStatic` (`bool`) — `@static` methods/fields.
  - `M.isConst` (`bool`) — `const` methods/fields.
  - `M.T` — populated for fields, properties, **and methods** (`FuncType` with generic args substituted).

#### Function type reflection (`F` where `F.isFunc`)
- `F.returnType` → return `Type` (unwrapped ok type when `F.isThrows` is true, or `Result` via `F.rawReturnType`? Let's keep `F.returnType` = declared return type and `F.isThrows` = `bool`).
- `F.params` / `F.paramsCount` → array of parameter `Type`s (and for `MemberMeta` on a method, parameter metadata with `P.name`, `P.T`, `P.hasDefault`).
- `F.isThrows` → `bool` (`!T` throwing function).

#### Generic instantiation introspection
- `T.isGeneric` → `true` when `T` is an instantiated generic nominal type (e.g. `Vector[i32]`, `HashMap[String, i32]`, `Outcome[i32, String]`).
- `T.typeArgs` / `T.typeArgsCount` → array of instantiated type arguments (`(#HashMap[String, i32]).typeArgs.[0] == #String`).

#### Interface & copyability checks
- **`implements!(#T, #I)`**:
  - Returns `true` if `T` (or an ancestor class) explicitly implements interface `I` (`:: I`), **or** structurally satisfies every required method/property of `I` (including via in-scope `extend T`).
  - `is_base_of!(#Base, #Derived)` also recognizes explicit `:: Interface` relationships cleanly.
- **`T.isCopyable`**:
  - Recursive check mirroring `T.isDestructible`: `false` if `T` is `@nocopy` or contains any non-copyable field, tuple/array element, or tagged-enum variant payload.

#### Layout macros in comptime
- **`alignof!(#T)`** and **`offsetof!(#T, "field")`** evaluated directly in `ComptimeEvaluator` (matching target C ABI alignment/padding), usable inside `#if`, `#const`, `require!`, and array lengths.

---

### 2.6 Comptime Sugar Parity

- **Inclusive ranges (`..=`)**: `0..=5` in `evalBinary`, `len!(0..=5) == 6`, and `#for (const i: 0..=5)`.
- **Membership (`in` / `!in`)**: `#if (#T in (#i32, #i64, #u32, #u64))`, `#if (N in 0..=10)`, `#if (K !in (1, 2, 3))`.
- **`T.isNever`**: `true` for `Never` (`todo!()`, `unreachable!()`).
- **Expression `if`**: `#const X = if COND { 1 } else { 2 }`.
- **Comptime `f"..."`**: `#const GETTER = f"get_{M.name}"` when all interpolated expressions evaluate at comptime.

---

## 3. Reusable Custom Comptime Functions (`@comptime func`, Phase 9B)

### 3.1 Motivation

Single-expression `macro` definitions cannot hold local variables, loop over `T.fields`/`T.variants`, recurse cleanly over nested types (`@distinct` → struct → field), or return early. `@comptime func` provides full reusable compile-time functions with zero new grammar rules.

### 3.2 Syntax & Examples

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
pub func isSerializable(T: auto): bool {
    if T.isDistinct { return isSerializable(T.targetType) }
    if T.isPrimitive || T.isString || T.isEnum { return true }
    if T.isStruct {
        for const F: T.fields {
            if F.isPublic && !isSerializable(F.T) { return false }
        }
        return true
    }
    if T.isTaggedEnum {
        for const V: T.variants {
            if !V.isUnit && !isSerializable(V.T) { return false }
        }
        return true
    }
    return false
}

@comptime
pub func jsonFieldName(M: auto): string {
    var renamed = M.attributes.["json"].["name"]
    if renamed { return renamed }
    return M.name
}

@comptime
pub func nextPow2(n: i64): i64 {
    var p = 1.i64
    while p < n { p <<= 1 }
    return p
}
```

Usage across modules:
```cxy
import { unwrapDistinct, isSerializable, jsonFieldName, nextPow2 } from "./meta.cxy"

#if (isSerializable(#User)) { ... }
#const Raw = unwrapDistinct(#UserId)
var id: #{Raw} = 42
var buf: [u8, nextPow2(sizeof!(#Header))] = []
```

### 3.3 Rules & Guardrails

1. **Pure compile-time (`consteval`)**:
   - `@comptime func` is never lowered to C and has zero runtime binary footprint.
   - Can be called from `#if`, `#const`, `#for`, `require!`, type positions (`#{fn(#T)}`), array lengths, and runtime expressions (where it constant-folds to a literal value).
   - Passing a runtime (non-comptime) argument produces a compile error: `argument N to @comptime function 'foo' must be known at compile time`.
2. **Regular Cxy control flow inside the body**:
   - Supports `var` / `const`, assignment & compound assignment, `if` / `else`, `for` (over ranges `..`/`..=`, arrays, tuples, `T.fields`, `T.variants`, `T.members`), `while`, `switch`, `break`, `continue`, `return`, and recursion — without needing `#` prefixes on statements inside an already-comptime body.
3. **Value & type polymorphism**:
   - Parameters and return values can be concrete comptime types (`bool`, `i64`, `f64`, `char`, `string`) or `auto` (accepting/returning any `ComptimeVal`, including `#Type`, `MemberMeta`, `AttrMap`, arrays, and tuples).
4. **Module scoping & imports**:
   - Exported with `pub` and imported just like ordinary functions (`import { nextPow2 } from "./meta.cxy"`).
   - Inside a `@comptime func`, name/type lookups use the **defining** module's scope, while scope-sensitive extension checks (`has_member!`, `implements!`) respect the caller's scope when evaluating passed types.
5. **Determinism & safety limits**:
   - Disallows reading/mutating runtime globals, calling extern/non-`@comptime` functions, or performing I/O.
   - Enforces a step budget (default `100_000` statement/iteration steps) and max call recursion depth (`64`) with a clear diagnostic on overflow so compile-time bugs never hang the compiler.

---

## 4. Generic Contracts & `where` Clauses (Phase 9C)

### 4.1 Motivation

Generic functions, structs, classes, and `extend` blocks today rely on duck-typing or body-level `require!(...)` assertions — leaving requirements hidden from signatures, `cxy ai scan`, and call-site diagnostics. Generic contracts unify interfaces, base classes, allowed type sets, built-in type predicates, and reusable `@comptime func` concepts under one unambiguous syntax.

### 4.2 Unified Contract Syntax (`+` = AND, `|` = OR)

Using **`+`** for conjunction and **`|`** for disjunction (matching Cxy's union syntax) avoids all ambiguity with tuple types `(A, B)`, anonymous structs `{ ... }`, and reference types `&T`:

```cxy
// 1. Interfaces / base classes (`+` = must satisfy ALL)
func describe[T: Named + Measurable](x: &const T): String {
    return f"{x.name()}:{x.size()}"
}
func render[T: BaseEntity + Named](x: T) { ... }

// 2. Allowed type set (`|` = must be ONE OF)
func formatVal[T: string | i32 | f64](v: T): String { ... }

// 3. Built-in comptime type predicates (composed with `+`, `|`, `!`, `(...)`)
func dumpFields[T: isStruct](x: &const T) { ... }
func cloneVal[T: isStruct + isCopyable](x: &const T): T => @copy x
func toKey[T: isInteger | isString | isEnum](k: T): u64 { ... }
func nonPtr[T: !isPointer](x: T) { ... }

// 4. Reusable `@contract` function (implies `@comptime`, enforced 1 param + `bool` return)
@contract
pub func Serializable(T: auto): bool {
    if T.isDistinct { return Serializable(T.targetType) }
    return T.isPrimitive || T.isString || T.isEnum || (T.isStruct && has_member!(T, "toJson"))
}

func sendJson[T: Serializable + Named](x: &const T) { ... }

// 5. Generic structs, classes, and conditional `extend` blocks
struct Store[T: isStruct + isCopyable] { ... }
pub extend[T: Named + Measurable] Vector[T] { ... }

// 6. Optional contextual `where` clause for multi-parameter / arbitrary comptime predicates
func copyInto[Src, Dst](src: &const Src, dst: &Dst)
    where sizeof!(#Src) == sizeof!(#Dst) && Dst.isCopyable
{ ... }
```

### 4.3 Contract Atom Resolution Rules

Each atom in `T: Bound` is resolved in order:

| Atom | Meaning | Enforcement |
|---|---|---|
| Interface `I` (or generic `Mapper[i32, i64]`) | `T` implements interface `I` | `implements!(#T, #I)` (nominal `::` or structural including in-scope `extend`); inside the generic body, `T` is assumed to provide `I`'s methods. |
| Class `Base` | `T` derives from `Base` | `is_base_of!(#Base, #T)`. |
| Concrete / primitive type `i32`, `string`, `Point` | `T` is that type | `#T == #i32` (most useful with `|`: `T: i32 | i64 | string`). |
| Built-in type predicate `isStruct`, `isInteger`, `isNumber`, `isCopyable`, `isTaggedEnum`, `isDistinct`, … | Type property holds | `(#T).<prop> == true`. |
| `@contract` function `C` (1 param, returns `bool`, implies `@comptime`) | User-defined concept | `C(#T) == true` (non-`@contract` functions rejected as bounds). |
| Compound `A + B`, `A | B`, `!A`, `(A)` | Boolean combination | Conjunction (`&&`), disjunction (`||`), negation (`!`), grouping. |

### 4.4 Diagnostics & Semantics

1. **Call-site / instantiation-site validation**: Contracts are checked as soon as generic type arguments are known (explicit `describe[Bad](...)`, inferred `describe(&bad)`, or generic type instantiation `Store[Bad]`).
   - Example error: `type 'i32' does not satisfy constraint 'Named + Measurable' for type parameter 'T' of 'describe'`.
2. **Pre-instantiation body checking**: Interface and base-class bounds inform member lookup on uninstantiated `TypeVar` `T`, so calling `x.name()` inside `describe[T: Named]` resolves cleanly even before instantiation.
3. **Default type arguments**: `T: Bound = Default` validates that `Default` itself satisfies `Bound`.
4. **Contextual `where` clause**: `where <comptime-bool-expr>` (contextual keyword, remains valid as an identifier elsewhere) appears after the parameter list / return type (or after generic params on `struct`/`class`/`extend`) and is evaluated in `ComptimeEvaluator` with instantiated generic params in scope.
5. **Formatter & tooling**: `cxy fmt` preserves `+`/`|`/`where` spacing idempotently and `cxy ai scan` surfaces generic contracts in exported signatures.

---

## 5. Code-Building `@comptime func` (`Ast` & `quote`, Phase 9D)

### 5.1 Motivation

Value-returning `@comptime func`s (Phase 9B) compute types, strings, booleans, and numbers, while code generation still requires `#for` loops or untyped `macro`s at each call site. Returning a builtin comptime `Ast` type from a `@comptime func` lets ordinary compile-time control flow emit reusable, type-checked runtime code fragments with zero `SyntaxTree` mutation.

### 5.2 Model & Examples

Everything inside `@comptime func` stays ordinary compile-time Cxy (`for`, `if`, `var`, `while`, `switch`, `return` — no `#` prefixes). When a `@comptime func` returns `Ast`, the evaluator maintains an implicit fragment bag; each `quote` statement appends a quoted CST fragment plus a snapshot of the active `ComptimeEnv`:

```cxy
@comptime
pub func dump(n: i32): Ast {
    for const i: 0..n {
        quote! { println("i = ", #{i}) }
        // (or contextual `quote println("i = ", #{i})` / `quote { ... }`)
    }
}

@comptime
pub func findFieldIndex(T: auto, target: Ast): Ast {
    for const F: T.fields {
        quote! {
            if #{target} == #{F.name} {
                return #{F.index}
            }
        }
    }
    quote! { return -1 }
}
```

Usage at a call site:
```cxy
#{ dump(5) }
// or as a statement when callee returns `Ast`
```

### 5.3 Semantics & Implementation Fit

1. **Zero `SyntaxTree` mutation**: Each quoted item is stored as `(file: FileId, nodeIdx: u32, ctSnapshot: Vector[(Name, ComptimeVal)])` — reusing the immutable-CST replay model already used by `mk_field_expr!` / `AstList` and `#for` unrolling. Diagnostics and `-g` debug info retain exact source locations inside the `quote` body.
2. **Clear meta/emitted boundary**: `return` outside `quote` exits the `@comptime func` early and returns the accumulated `Ast` bag; `return` inside `quote` is emitted as a runtime return statement.
3. **Unevaluated `Ast` parameters**: A parameter typed `Ast` captures the caller's unevaluated argument expression + caller context so runtime expressions (like `target` above) can be spliced via `#{target}` inside quoted fragments.
4. **Composition**: Calling another `Ast`-returning `@comptime func` inside an `Ast` builder appends its fragments into the outer bag; `quote` in expression position yields an `Ast` value directly.
5. **Hygiene**: Free identifiers inside a quoted fragment resolve in the defining module's scope first (falling back to caller scope, matching Cxy's macro hygiene), while `#{...}` splices evaluate against the captured `ctSnapshot`.
6. **Syntax option**: `quote! { ... }` / `quote!(...)` works with zero grammar changes (`MacroCallExpr` already parses both forms); contextual `quote <stmt>` / `quote { ... }` is an optional grammar polish in `cxy-core`.

---

## 6. Planned Implementation Order

1. **Phase 9A** *(Done)* — Type reflection (`@distinct`, `isTaggedEnum`, `T.variants`, `@property`, `extend` in `has_member!`, `T.fields`/`T.methods`/visibility, func sigs, `T.typeArgs`, `implements!`, `T.isCopyable`, `alignof!`/`offsetof!`, `#for` inside `match`, `is .Variant`, comptime `..=`/`in`/`isNever`/`f"..."`/expr `if`).
2. **Phase 9B** *(Done)* — `@comptime func` (signature flag, statement interpreter in `ComptimeEvaluator`, cross-module resolution, constant folding in sema/IR, step/depth guardrails, diagnostics).
3. **Phase 9C** *(Done)* — Generic contracts (`T: A + B`, `T: i32 | string`, `T: isStruct`, `T: MyComptimeConcept`, `!Bound`, `(Bound)`, contextual `where` clauses, call-site enforcement, and pre-instantiation interface member lookup).
4. **Phase 9D** — Code-building `@comptime func` (`Ast` builtin comptime type, implicit fragment bag, `quote!` / `quote` statement & expression forms, unevaluated `Ast` parameters, hygienic splicing in sema & IR).
