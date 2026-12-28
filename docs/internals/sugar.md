# Cxy Syntactic Sugar & Ergonomics Design (`cxy-cxy` Only)

> **Status**: Wave 1 (Phases 1–5) implemented and verified in `cxy-cxy` + `@cxy-core`; Wave 2 (Phases 6–8) designed below.
> **Scope**: `cxy-cxy` (and `@cxy-core`'s lossless CST parser where new grammar forms are needed). **Not** backported to Stage 0.

---

## 1. Guiding Principles

1. **Zero hidden allocations or ownership surprises**: Every sugar must desugar cleanly into explicit, inspectable Cxy/IR semantics — preserving Cxy's RC/RAII rules (`@copy`, `&&`, `&` borrows, zero-copy views).
2. **Purely additive & backwards compatible**: Existing valid Cxy code must keep identical meaning and performance. Avoid adding new reserved keywords when an existing keyword or punctuation form is unambiguous.
3. **Bootstrap boundary**: While Stage 0 still compiles `cxy-cxy` in CI, these features are tested in `src/ir/lower.spec.cxy` / `tests/` and available to user code compiled by `cxy-cxy`, but **must not** be used inside `cxy-cxy`'s own compiler source until Stage 0 is retired.
4. **Composable with `cxy fmt` & `cxy lint`**: Every new CST shape must round-trip cleanly through `cxy fmt` and be matchable in `cxy lint` patterns.

### Already Supported (Baseline)

For reference, Cxy already has several ergonomic features we build on rather than duplicate:
- **`os << fn(args...)`** and **`f"{fn(args...)}"`** stream-sink desugaring (`fn(&os, args...)`, implemented in `cxy-cxy`).
- **`[..]` range slicing** via operator overload `` `[]` `` / `` `[..]` `` (e.g. `const func `[..]`(st: i32, e: i32? = null)`).
- **Tuple multi-binding**: `var a, b = tupleExpr` (`VarNameList` in `@cxy-core`).
- **Optional borrow `x&.m`**, **optional chaining `x?.field` & `x?.method()`**, **coalesce `a ?? b`**, **enum shorthand `.Variant`**, **braceless `switch`/`match` cases without `case`**, and **paren-free `if`/`while`/`for`/`switch`/`match` headers**.
- **`_` discard in `for` loops** (`for const x, _: items`).

---

## 2. Tier 1 — High Impact, Small Footprint

These have the best ergonomics-to-complexity ratio and touch minimal parser/sema surface.

### 2.1 Multi-Value Membership (`in` / `!in` with Enum Shorthand & Ranges)

**Motivation**: Compiler, parser, and state-machine code is full of 4–10-way disjunctions:
```cxy
// Before
if k == SyntaxKind.LParen || k == SyntaxKind.RParen || k == SyntaxKind.LBrace || k == SyntaxKind.RBrace {
    ...
}
if (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') || (ch >= 'A' && ch <= 'F') {
    ...
}
```
```cxy
// After
if k in (.LParen, .RParen, .LBrace, .RBrace) { ... }
if ch in ('0'..='9', 'a'..='f', 'A'..='F') { ... }
if x in 0..10 { ... }
if key in mySet { ... }
if k !in (.Eof, .Tombstone) { ... }
```

**Why `in` instead of `is`**:
- `KwIs` is already parsed as a type test (`x is Type` / `x is i32 | string` in `@cxy-core` `grammar.cxy`), so overloading `is` for values introduces an identifier ambiguity (`x is Foo` — type or constant?).
- `KwIn` is **already a keyword** (`for x in xs`, `xform`) and is currently unused as a binary operator, giving zero grammar ambiguity and supporting `!in` naturally (mirroring `!as`).

**Grammar (`@cxy-core`)**:
- Add `KwIn` (and `LNot` + `KwIn` as `!in`, same precedence as `==` / `!=` / `is`) to binary operators.
- Add `DotDotEqual` (`..=`) for inclusive ranges (`a..=b`), keeping `..` half-open (`[a, b)`) consistently in expressions and `for` loops (existing `switch` `case a..b =>` remains inclusive for backwards compatibility, and also accepts `a..=b`).
- RHS is either a tuple of expressions/ranges (`x in (a, b, lo..=hi)`), a single range (`x in 0..n`), or a container expression implementing operator `` `in` ``.

**Sema & Lowering (`cxy-cxy`)**:
- Evaluate LHS **once** into a temp (unless trivial `VarRef`).
- Each element of a tuple RHS is checked with `expected = lhsTy` (which automatically enables `.Variant` enum shorthand!).
- Range element `lo..hi` desugars to `tmp >= lo && tmp < hi`; inclusive `lo..=hi` desugars to `tmp >= lo && tmp <= hi`; scalar element `v` desugars to `tmp == v`.
- Short-circuits with `||` (and negates the result for `!in`).
- For a single non-range RHS whose type defines operator `` `in` `` (mangled `op__in`, e.g. `HashSet`, `HashMap`, `Vector`, `strview`), desugar `x in container` to `container.`in`(x)` (and `x !in container` to `!container.`in`(x)`).

---

### 2.2 Diverging Coalesce & Catch (`?? return`, `?? break`, `?? continue`, `?? raise`, `catch return`)

**Motivation**: Early-return guards on optionals and results are the single most repeated 3-line pattern in Cxy:
```cxy
// Before
var tdOpt = sigs.typeDefs.[curDef]
if !tdOpt { return false }
var td = *tdOpt

var raw = readAll(path) catch { return false }
```
```cxy
// After
var td = sigs.typeDefs.[curDef] ?? return false
var tok = p.peek() ?? break
var cfg = loadConfig(path) ?? raise ConfigError("missing config")
var raw = readAll(path) catch return false
```

**Grammar (`@cxy-core`)**:
- Right after `Coalesce` (`??`) and `KwCatch` (`catch`), allow control-flow exit statements (`ReturnStmt`, `BreakStmt`, `ContinueStmt`, `RaiseStmt`) as the RHS expression.

**Sema & Lowering (`cxy-cxy`)**:
- Type of a diverging RHS is `Never` (assignable to any expected type `unwrapped`).
- In `checkBinaryExpr` (`Coalesce`), validate `return` against enclosing function return type, `break`/`continue` against enclosing loop, and `raise` against throwing context.
- Lowering evaluates the unwrap branch: if `null`/error, execute the diverging statement (running scope destructors/defers as usual); otherwise yield the unwrapped value (moved/borrowed cleanly without extra copies).

---

### 2.3 Struct Literal Field Punning (`Struct{ x, y }`)

**Motivation**:
```cxy
// Before
return LintDiagnostic{
    file: file,
    start: start,
    end: end,
    line: line,
    col: col,
    message: &&msg
}
```
```cxy
// After
return LintDiagnostic{ file, start, end, line, col, &&msg }
```

**Grammar (`@cxy-core`)**:
- In `fieldInit`: allow optional leading `&&` (`LAnd`) for move-punning (`&&msg` → `msg: &&msg`) and make `: expr` optional (`if p.eat(SyntaxKind.Colon) { expression(p, true) }`).

**Sema & Lowering (`cxy-cxy`)**:
- When `FieldInit` has no `: expr`, synthesize identifier lookup for the field's own name (or `&&name` for move-punning). Ownership/copy rules stay identical to explicit `name: name` / `name: &&name` — referable values still require `&&name` or `name: @copy name`, preserving zero hidden copies.

---

### 2.4 Zero-Cost `StringLiteral` → `strview` & Wider Implicit Construction

**Motivation**: Calls and operator overloads already implicitly convert `string` → `strview` via `strview.init(s: string)` (`isImplicitlyConstructible`), but two gaps still force `.s` suffixes across the codebase:
1. `strview.init(s: string)` calls `strlen(s)` at runtime even on compile-time string literals.
2. Non-call positions (`return "warn"` in a `: strview` function, `var x: strview = "warn"`, `defVal: strview = ""`, `Foo{ name: "warn" }`) do not currently consult `isImplicitlyConstructible`.

```cxy
// Before
func severityLabel(sev: LintSeverity): strview {
    switch sev {
        .Off => return "off".s
        .Warn => return "warn".s
        ... => return "error".s
    }
}
```
```cxy
// After
func severityLabel(sev: LintSeverity): strview {
    switch sev {
        .Off => return "off"
        .Warn => return "warn"
        ... => return "error"
    }
}
```

**Grammar (`@cxy-core`)**: **None** (zero parser changes).

**Sema & Lowering (`cxy-cxy`)**:
- **Lowering optimization**: When `wrapForExpected` implicitly constructs `strview` from a compile-time `SyntaxKind.StringLiteral`, emit `strview{ data: literal, _size: literalByteLen }` directly (zero runtime `strlen`, identical codegen to `"foo".s`).
- **Sema extension**: Consult `isImplicitlyConstructible` consistently for `return`, typed `var`/`const` initializers, default parameter values, and struct field initializers (still honoring `@explicit` constructors and preferring exact overloads first).

---

### 2.5 Null-Coalescing Assignment (`??=`)

**Motivation**:
```cxy
// Before
if !cfg.output {
    cfg.output = defaultOutput()
}
```
```cxy
// After
cfg.output ??= defaultOutput()
```

**Grammar (`@cxy-core`)**: Add `CoalesceAssign` (`??=`) token and treat alongside compound assignments (`+=`, `-=`, etc.).

**Sema & Lowering (`cxy-cxy`)**:
- Requires LHS of type `T?` (assignable lvalue) and RHS assignable to `T` (or `T?`).
- Evaluates LHS address once; only evaluates RHS if LHS is `null` (short-circuiting!).

---

## 3. Tier 2 — High Value, Medium Scope

### 3.1 Expression-Oriented `switch` and `match`

**Motivation**: Eliminates mutable placeholder variables initialized before a `switch`/`match`:
```cxy
// Before
var label = "".s
switch sev {
    .Off => label = "off".s
    .Info => label = "info".s
    .Warn => label = "warn".s
    .Error => label = "error".s
}
```
```cxy
// After
var label = switch sev {
    .Off => "off"
    .Info => "info"
    .Warn => "warn"
    .Error => "error"
}

var msg = match result {
    i32 as n => f"code {n}"
    string as s => String(s)
}
```

**Semantics**:
- Allowed anywhere an expression is expected (`var x = switch ...`, `return match ...`, function arguments).
- **Must be exhaustive** (compile error, not warning, in expression position — every path must yield a value or diverge via `return`/`raise`/`break`/`continue`).
- Branch body: single expression `=> expr`, or block `=> { ...; expr }` using an implicit tail expression (`2d9b569`); explicit `yield expr` remains optional for backwards compatibility and consistency with `catch` blocks.
- Common result type inferred from `expected` or unified across non-diverging branches.

---

### 3.2 `defer!` (Error-Path Cleanup)

**Motivation**: In `!T` functions managing C handles, fds, locks, or transactions, rollback should happen *only* when raising an error, not on normal `return`:
```cxy
// Before
var fd = openFile(path)
var committed = false
defer { if !committed { close(fd) } }
var hdr = readHeader(fd)
committed = true
return File{ fd, hdr }
```
```cxy
// After
var fd = openFile(path)
defer! close(fd)
var hdr = readHeader(fd)
return File{ fd, hdr }
```

**Grammar (`@cxy-core`)**:
- Inside `deferStmt`, eat an optional `!` (`SyntaxKind.LNot`) immediately after `defer` (`defer! stmt` / `defer! { ... }`). Zero new keywords, mirrors `!T` throwing syntax cleanly.

**Sema & Lowering (`cxy-cxy`)**:
- `defer!` is only valid inside a throwing (`!T`) function or `catch` block (diagnostic if used in a non-throwing function).
- `ScopeFrame` already tracks `defers: Vector[Expr]`. Add a boolean `onlyOnError: bool` per deferred entry.
- `emitScopeExitsDownTo` runs normal `defer` on all exits and `defer!` **only** on the `raise` / `maybeUnwrapThrows` error-exit path (in reverse declaration order, interleaved with normal defers and RAII destructors).

---

### 3.3 Struct Destructuring (and `_` Discard Consistency in `var`)

**Motivation**: Cxy already has `var a, b = tuple` and already skips `_` in `for` loops (`for const x, _: items`), but:
1. `var a, _ = pair` currently binds a real local variable named `_` instead of discarding the slot (a small 2-line consistency fix in `checkVarDecl`/`lowerVarDecl`).
2. Struct field destructuring is not yet supported:
   ```cxy
   const { line, col } = li.lineCol(start)
   var { start: s, end: e } = range
   ```
3. Optional parenthesized tuple form `var (a, b) = pair` (familiar from Rust/Swift/Python, especially in `for const (k, v): map`).

**Ownership rule**:
- `const { a, b } = expr` binds copyable fields by value and referable fields by `&const` borrow (or requires `@copy` / `&&` on move) — zero hidden clones.

---

### 3.4 Struct Update Syntax (`Cfg{ ...base, maxWidth: 80 }`)

**Motivation**: Copying a config/options struct while tweaking 1–2 fields:
```cxy
var strict = FmtConfig{ ...defaultCfg, maxWidth: 80, semicolons: .Always }
```
- Must appear first (`...base` followed by overrides) or last (Rust style `..base` — `...base` fits Cxy's existing `...` spread token!).
- For non-trivial/referable fields on `base`, follows Cxy's normal ownership rules (`...base` copies trivially-copyable fields or requires `...(&&base)` / `...@copy base` for owned fields).

---

### 3.5 Contextual Closure Parameter Type Inference

**Motivation**: Passing short callbacks to higher-order functions is verbose today:
```cxy
// Before
items.filter((x: &const Item): bool => x.score > 10)
```
```cxy
// After
items.filter((x) => x.score > 10)
```

**Grammar (`@cxy-core`)**: Allow untyped parameters in `ClosureExpr`'s `ParamList` when inside an expression (`(x, y) => ...`).
**Sema (`cxy-cxy`)**: When `expected` is `TypeKind.Func`, bind omitted closure parameter types from `expected.elems` and expected return type from `expected.inner` before checking the body. (Error if parameter types cannot be inferred from context.)

---

### 3.6 Block `catch` & Typed `catch match`

**Motivation**: Two related exception-handling pain points:
1. Catching several sequential throwing calls with the same handler forces duplicating `catch { ... }` on every line:
   ```cxy
   // Before
   x() catch { println("failed: ", ex!.what()) }
   y() catch { println("failed: ", ex!.what()) }
   ```
2. Dispatching on specific exception types currently requires manual `ex! is IoError` chains inside `catch { ... }`.

**Proposed Syntax**:
```cxy
// 1) Block catch — one shared handler for multiple throwing calls (zero new keywords)
{
    var raw = readAll(path)
    var doc = parseYaml(raw)
    applyConfig(&doc)
} catch {
    println("failed: ", ex!.what())
}

// Block catch as an expression (uses `yield` just like single-expr catch blocks)
var port = {
    var raw = readAll(path)
    yield parsePort(raw)
} catch 8080

// 2) Typed `catch match` — keeps existing `catch { ... }` 100% unchanged
readAll(path) catch match {
    IoError as ex => { println("io: ", ex.what()) }
    PermissionError as ex => { println("denied: ", ex.what()) }
    ... => raise
}

// 3) Both compose naturally
{
    var raw = readAll(path)
    var doc = parseYaml(raw)
    validate(doc)
} catch match {
    IoError as ex => println("io: ", ex.what())
    YamlError as ex => println("yaml: ", ex.what())
}
```

**Grammar (`@cxy-core`)**:
- **Block `catch`**: In `statement()` (and `primary()`), if a `BlockStmt` is immediately followed by `KwCatch`, wrap it into a `CatchExpr` whose target is the `BlockStmt`. (Unambiguous: `catch` is already a reserved keyword and cannot legally follow `}` today.)
- **Typed `catch match`**: After `KwCatch`, if the next token is `KwMatch`, parse `{ CaseClause* }` using the existing `match` case grammar (`Type [as name] => body` and `... => body`). All existing `catch` forms (`catch { ... }`, `catch (e) { ... }`, `catch expr`, `catch discard`) remain untouched.

**Sema & Lowering (`cxy-cxy`)**:
- **Block `catch` lowering**:
  - Push a local catch frame (`catchErrVar`, `catchErrBB`, `catchScopeDepth`) on `LowerCtx`.
  - Throwing calls (`maybeUnwrapThrows`) and explicit `raise` inside the block unwind only scopes down to `catchScopeDepth` (running inner destructors, `defer`, and `defer!`) and branch to `catchErrBB` instead of exiting the enclosing function.
  - Works inside **both** throwing (`!T`) and non-throwing functions!
  - `return` inside the block still returns from the enclosing function (normal control flow, just like `if` blocks).
- **Typed `catch match` lowering**:
  - Zero runtime ABI change: Cxy exceptions are classes with full RTTI (`__tid` + `__base` chain from Phase 6.11).
  - Each `Type as ex => body` arm checks `caughtEx is Type`, casts via `caughtEx as Type`, and runs `body` (so catching a base exception type automatically catches derived exception types).
  - **Exhaustiveness / omitted `...`**:
    - Inside a throwing (`!T`) function: omitting `...` automatically re-raises unmatched exceptions (preserving original error origin).
    - Inside a non-throwing function: omitting `...` is a compile error (unmatched exceptions have nowhere to propagate).

---

### 3.7 Named Call Arguments (`fn(a, flag: true)`)

**Motivation**: Functions with several optional/default parameters or boolean flags become hard to read and force callers to repeat intermediate defaults:
```cxy
// Before
emitDiag(out, filePath, li, start, end, "rule", sev, msg, true, start, end, fix)
var opts = makeClient("https://api.example.com", 5000, 3, true, false)
```
```cxy
// After
emitDiag(out, filePath, li, start, end, "rule", sev, msg,
    hasFix: true,
    fixStart: start,
    fixEnd: end,
    fixText: fix
)
var opts = makeClient("https://api.example.com", followRedirects: true)
```

**Grammar (`@cxy-core`)**:
- In `callArg(p)` inside `ArgList`: if `p.at(SyntaxKind.Ident) && p.nthAt(1, SyntaxKind.Colon)`, parse a `NamedArg` node (`Ident`, `Colon`, `Expr`).
- Unambiguous in Cxy: `:` is not a binary/postfix operator inside argument expressions (ternary `:` only follows `?`; struct literals use `{ ... }`; closure params are inside nested `( ... )`).

**Rules & Semantics (`cxy-cxy`)**:
1. **Ordering**: Positional arguments must precede all named arguments (`fn(a: 1, 2)` is a compile error). Named arguments themselves may appear in any order.
2. **Binding & diagnostics**:
   - Every named argument must match a declared parameter name of the callee (error with did-you-mean suggestion on typo).
   - Binding a parameter both positionally and by name, or twice by name, is an error.
   - Any unbound parameter with a default value receives its default; any unbound required parameter is an error naming the missing parameter(s).
3. **Evaluation order**: Arguments are evaluated **strictly left-to-right in call-site order** into temporaries before being passed in parameter-declaration order — avoiding subtle side-effect reordering when callers write `fn(b: step1(), a: step2())`.
4. **Overload resolution**:
   - `matchOverload` checks candidate signatures against the `(positionalArgs, namedArgs)` binding map: an overload is viable only if all named args exist in its param list, no collisions occur, all required params are covered, and all bound arg types are assignable.
   - Named arguments naturally disambiguate overloads with the same arity/types (e.g. `Rect(width: 10, height: 20)` vs `Rect(x: 0, y: 0)`).
5. **Generics**: Generic parameter unification (`unifyTypeVar`) maps each argument to its resolved parameter slot rather than positional index.
6. **Variadics**: Named arguments bind non-variadic parameters only; variadic arguments remain positional.
7. **Methods, constructors, exceptions & virtuals**:
   - Works on free functions, methods, constructors (`Type(...)`), and exception constructors.
   - Virtual/interface calls match parameter names against the static receiver's declared signature (optional lint rule to warn if an override renames a parameter).
   - Indirect function pointers / closures (`func(i32, i32): i32`) carry no parameter names in their type, so named arguments are rejected with a clear diagnostic.
   - `extern` C functions: disallowed (or only allowed when parameter names are present in the header; disallowing by default keeps callers safe from unstable C header parameter names).
8. **Zero ABI / Codegen change**:
   - `BodyResult` records `callArgOrder: HashMap[u32, Vector[i32]]` on calls that use named args (mapping each declaration slot `pIdx` → call-site arg index, or `-1` for default).
   - `lowerCallArgList` evaluates explicit args left-to-right into temps, then assembles `outArgs` in parameter order (filling defaults for `-1` slots). Emitted C is identical to a normal positional call.

---

## 4. Tier 3 — Worth Considering Later

| Idea | Example | Notes / Trade-offs |
|---|---|---|
| **Flow-sensitive optional narrowing** | `if const x { x.len() }` (without `x&.`) | Purely semantic (zero syntax). Only sound for immutable bindings (`const`) or locals proven unmodified in the branch; `x&.` already makes borrowing explicit. |
| **UFCS (`.`) or `->` threading** | `text.trim().split(",")` or `text -> trim() -> split(",")` | Alternatives to `\|>`: UFCS reuses `.` (falling back to free functions when no method exists, like D/Nim); `->` is currently unused in Cxy's grammar (like Clojure threading) if visual distinction from methods is preferred. |
| **Switch & `match` guards (`if cond`)** | `i32 as n if n < 0 => "neg"`, `0..=100 if isVip => "vip"` | Deferred — adds grammar/exhaustiveness complexity (guarded arms can't satisfy exhaustiveness and must fall through to later arms). Revisit later if needed. |

---

## 7. Wave 2 — Properties, Control-Flow Polish & Payload Enums

### 7.1 `@property` Methods (Getters, Setters & Compound Assignment)

**Motivation**: Computed getters and validated setters currently force callers to write `vec.len()` or `rect.setWidth(10)` instead of clean field-like access `vec.len` / `rect.width = 10`:
```cxy
class Rect {
    - _w: i32
    - _h: i32

    @property
    const func width(): i32 => _w

    @property
    func width(v: i32): void {
        assert!(v >= 0)
        _w = v
    }

    @property
    const func area(): i32 => _w * _h
}

var r = Rect(10, 20)
var a = r.area       // calls r.area()
r.width = 15         // calls r.width(15)
r.width += 5         // evaluates r once -> r.width(r.width() + 5)
```

**Grammar (`@cxy-core`)**: **None** — reuses existing `@property` attribute on method declarations.

**Sema & Lowering (`cxy-cxy`)**:
1. **Signature rules**:
   - A `@property` method must be a struct/class/interface instance method with either **0 parameters** (getter, returning non-`void`) or **1 parameter** (setter, returning `void`). Any other arity or free function is a compile error.
   - If both getter and setter exist with the same name on a type, the setter's parameter type must match (be assignable from) the getter's return type.
   - A `@property` name cannot collide with a field name on the same type (use private `_name` backing field + public `@property func name`).
   - Supports `virtual` / `@override` / interfaces cleanly (property attribute is inherited/checked on overrides).
2. **Access & diagnostics**:
   - Reading `obj.prop` (or `obj?.prop`) resolves the 0-arg `@property` getter and checks `const` receiver compatibility. Reading a setter-only property is a compile error.
   - Assigning `obj.prop = val` resolves the 1-arg `@property` setter (mutable receiver required). Assigning to a getter-only property emits `property 'area' is read-only`.
   - Compound assignment `obj.prop += rhs` / `obj.prop ??= rhs` evaluates `obj` **once** into a temp, reads the getter, applies the operation, and calls the setter.
   - Calling `obj.prop()` emits `'prop' is a @property; access it as 'obj.prop' without '()'` — **unless** the getter's return type is itself callable (`func(...)` or `op__call`), in which case `obj.prop(args)` invokes the getter and calls the returned callable.
3. **Zero ABI / Codegen change**: lowers directly to normal method calls (`Call` / virtual dispatch) in `lowerMemberExpr` and `lowerAssignExpr`.

---

### 7.2 Labeled `break` / `continue` (`'outer: while ...`)

**Motivation**: Breaking or continuing an outer loop from inside a nested loop currently requires boolean flags:
```cxy
'outer: for const row: grid {
    for const cell: row {
        if cell == target { break 'outer }
        if cell < 0 { continue 'outer }
    }
}
```

**Grammar (`@cxy-core`)**:
- Lex/parse `'ident:` before `for` / `while` (disambiguated cleanly from char literals `'a'` by checking that after `'` + `Ident` there is NOT a closing `'`, and on loop headers a `:` follows).
- Allow optional `'ident` after `break` and `continue` (`break 'outer`, `continue 'outer`).

**Sema & Lowering (`cxy-cxy`)**:
- Track active loop labels on the loop stack; error on unknown label or duplicate label in nested scope.
- `break 'label` / `continue 'label` unwinds scopes (`emitScopeExitsDownTo`) down to the target `LoopFrame.scopeDepth` and branches to its `breakBlock` / `continueBlock`.

---

### 7.3 `todo!()` & `unreachable!()` Builtin Macros (`Never` Type)

**Motivation**: In expression-oriented `switch`/`match`/`if` arms or stubbed functions, panicking placeholders shouldn't force fake dummy return values:
```cxy
var label = switch kind {
    .Ok => "ok"
    .Pending => todo!("pending state")
    .Impossible => unreachable!()
}
```

**Sema & Lowering (`cxy-cxy`)**:
- Both are builtin macros taking 0 or 1 message argument, returning `Never` (assignable to any expected type and treated as diverging in `switch`/`match`/`if`/`??`/`catch`!).
- Lower to `__cxy_panic(file, line, col, msg)` followed by an unreachable terminator.

---

### 7.4 Raw Strings (`r"..."`) & Dedented Multi-Line Strings (`"""..."""`, `f"""..."""`)

**Motivation**: Regex patterns, SQL queries, Windows/POSIX paths, and HTML/template snippets suffer from double-escaping and awkward indentation:
```cxy
const RE = r"^\d{4}-\d{2}-\d{2}\s+\w+$"

var sql = """
    SELECT id, name
    FROM users
    WHERE org_id = $1
    """

var html = f"""
    <div class="{cls}">
        <h1>{title}</h1>
    </div>
    """
```

**Lexer (`@cxy-core`)**:
- `r"..."` (and `r#"..."#` if quotes appear inside): raw string literal with no escape-sequence processing.
- `"""..."""` and `f"""..."""`: multi-line string/f-string; strip the leading newline immediately after opening `"""` and dedent every line by the whitespace column of the closing `"""` (Swift/Kotlin/Java text-block rule).

---

### 7.5 Expression `if`, Optional Indexing (`?.[i]`), & `@distinct` Newtypes

1. **Expression `if`**:
   ```cxy
   var level = if score >= 90 {
       "A"
   } else if score >= 80 {
       "B"
   } else {
       "C"
   }
   ```
   - Single-statement/expression or `{ ...; expr }` blocks with implicit tail expressions (`2d9b569`; explicit `yield val` is optional), requires an `else` branch in expression position, unifies branch types identically to expression `switch`/`match`.
2. **Optional indexing (`arr?.[i]`, `map?.[key]`)**:
   - Grammar: `?.[` (`OptionalDotLBracket` or `OptionalDot` + `LBracket`) parallel to `?.` and `.[i]`.
   - Evaluates receiver once; if `null`, evaluates to `null` (of type `Elem?`); otherwise indexes and wraps result in `Optional`.
3. **`@distinct` Newtypes (`@distinct type UserId = u64`, `@distinct pub type OrgId = u64`)**:
   - Zero-cost compile-time nominal wrapper around any underlying type (no new keyword; uses standard `@distinct` attribute).
   - Not implicitly interchangeable with `u64` or `OrgId`, preventing swapped-ID bugs at compile time.
   - Explicit conversion via `<u64>uid` and `UserId(raw)`; optionally supports methods attached to the distinct type.

---

### 7.6 Named Payload Enums (Algebraic Data Types — Extending `enum`)

**Design Choice — Extend `enum` directly (Rust / Swift style) rather than adding a new `sumtype` keyword**:
- **Zero new keywords** and **100% backwards-compatible** with existing integer `enum`s.
- Plain `enum Color : u8 { Red, Green = 2, Blue }` (no variant has `(...)`) keeps its exact integer ABI, `switch` codegen, and integer casts.
- Payload `enum` (any variant declares `(...)`) becomes a tagged union struct reusing `cxy-cxy`'s existing `IrTypeCategory.Union` layout, RAII `__dtor`/`__copy` synthesis, `--memory-trace` visitors, and `switch (tag)` codegen.
- Keeps `A | B` anonymous unions untouched for ad-hoc unions where variant types are already distinct.

```cxy
// Payload enum (supports unit variants, single/multi-field positional or named payloads, generics, methods, compact tag size)
enum Token : u8 {
    Eof,
    Int(i64),
    Ident(strview),
    Error(msg: String, line: i32),

    const func isEof(): bool => match this {
        .Eof => true
        ... => false
    }
}

// Construction via Type.Variant(...) or shorthand .Variant(...)
var t1 = Token.Int(42)
var t2: Token = .Error("unexpected char".S, 12)
var t3: Token = .Eof

// Exhaustive pattern matching via `match` (reuses Phase 4 destructuring ownership rules!)
var desc = match t2 {
    .Eof => "eof".S
    .Int(n) => f"int:{n}"
    .Ident(s) => f"id:{s}"
    .Error(msg, line) => f"err@{line}:{msg}"
}
```

**Rules & Semantics**:
- **Grammar (`@cxy-core`)**:
  - `EnumOption` accepts optional `(Type, ...)` or `(name: Type, ...)` payload parameter list.
  - `enum` body allows methods alongside variants (just like structs/classes) and optional generic parameters `enum Outcome[T, E] { Ok(T), Err(E) }`.
  - `match` `CaseClause` accepts `.Variant[(b1, b2, ...)]` or `EnumType.Variant[(b1, b2, ...)]` patterns (unambiguous against `A | B` type arms because `.Variant` starts with `.` and `EnumType.Variant` resolves to an `EnumOption`).
- **Sema (`cxy-cxy`)**:
  - Plain integer casts (`<i32>tok`) and `= constInt` discriminants are rejected on payload enums with a clear diagnostic (`payload enum 'Token' is not an integer type`).
  - `: u8` / `: u16` / `: u32` on a payload enum selects the tag field's integer width (defaults to `u32`).
  - Named payload fields support Phase 5 named call arguments (`Token.Error(line: 12, msg: "bad".S)`).
  - `match` exhaustiveness checks that every variant is covered (unless `...` is present).
  - **Ownership**: `match tok` borrows `@nocopy` payloads as `&const` and retains RC payloads (zero hidden clones); `match &&tok` moves payloads out and zeroes the moved tag so `drop tok` will not double-drop.
- **IR Lowering (`cxy-cxy`)**:
  - Lowers directly to the existing tagged union representation `struct { <tagTy> tag; union { ... } val; }` (unit variants have no payload slot in the union, multi-field variants store a tuple/anon struct in their union slot).
  - Automatically inherits `__dtor_*`, `__copy_*`, `--memory-trace` visitors, and `switch (tmp.tag)` lowering!

---

### 7.7 Extension Methods (`extend Type { ... }`)

**Motivation**: Packages often want fluent helpers on stdlib or foreign types (`strview`, `String`, `Vector[T]`) without modifying stdlib or introducing unrestricted UFCS ambiguities:
```cxy
extend strview {
    const func isBlank(): bool => this.trim().empty()
    const func stripPrefix(pfx: strview): strview {
        return this.startsWith(pfx) ? this.substr(pfx.size()) : this
    }
}
```

**Rules**:
- Scoped by normal module imports (`pub extend ...` exported like functions; no orphan global pollution).
- Inherent methods on the target type **always** take precedence over extension methods (cannot silently shadow or break existing methods); ambiguous imports across two extensions emit a compile error.
- Zero runtime overhead: lowers to ordinary static functions taking `this: &const T` / `&T`.

---

### 7.8 Comptime Reflection, Sugar Parity & `@comptime func` (Phase 9)

> Full specification and examples: see [`docs/comptime.md`](./comptime.md).

Extends Cxy's comptime reflection (`#T`, `T.members`, `has_member!`, `base_of!`, `#for`, `#{...}`) for Wave 1–2 types and adds reusable pure compile-time functions:

- **Phase 9A — Type Reflection & Comptime Sugar Parity**:
  1. **`@distinct` newtypes**: `T.isDistinct` (orthogonal — `isStruct`/`isClass`/`isInteger`/`isPrimitive` return `false`), `T.targetType` & `base_of!(#T)` return the underlying type, `sizeof!(#T)` delegates to the underlying type, `T.attributes` reads `TypeDecl` attributes.
  2. **Tagged (payload) `enum` ADTs**: `T.isTaggedEnum` (`true`) with `T.isEnum` kept `false` (backwards-compatible with plain integer enum code), `base_of!(#T)` → tag integer type, accurate `sizeof!(#T)`, `T.variants` / `T.variantsCount` (`V.name`, `V.value`, `V.isUnit`, `V.hasPayload`, `V.isNamed`, `V.T`, `V.fields`, `V.attributes`), `has_member!` on enum methods, `#for (const V: T.variants)` inside `match`, `val is .Variant` / `val is .#{V.name}`, and dynamic construction `T.#{V.name}` / `T.#{V.name}(args...)`.
  3. **`@property` reflection**: deduplicated single `MemberMeta` (`M.isProperty`, `M.hasGetter`, `M.hasSetter`, `M.T`), `has_member!(#T, "prop", #PropTy)` value-type matching, and `obj.#{M.name}` getter/setter dispatch.
  4. **`extend` in `has_member!`**: `has_member!(#T, name [, sig])` checks inherent members then in-scope `_scope.extensions` (while `T.members` stays intrinsic-only).
  5. **Expanded structural & signature reflection**:
     - `T.fields` / `T.fieldsCount`, `T.methods` / `T.methodsCount`, `T.interfaces`
     - Member modifiers: `M.isPublic`, `M.isPrivate`, `M.isStatic`, `M.isConst`
     - Function/method signature reflection: `M.T`, `F.returnType`, `F.params`, `F.paramsCount`, `F.isThrows`
     - Generic instantiation args: `T.isGeneric`, `T.typeArgs`, `T.typeArgsCount`
     - `implements!(#T, #I)` interface satisfaction check & `T.isCopyable`
     - `alignof!(#T)` and `offsetof!(#T, "field")` in comptime evaluation
  6. **Comptime sugar parity**: `..=` inclusive ranges (`0..=5`, `len!(0..=5)`, `#for`), `in`/`!in` in comptime (`#if (#T in (#i32, #i64))`), `T.isNever`, expression `if`, and comptime `f"..."` interpolation.
- **Phase 9B — Reusable `@comptime func`**:
  - Pure compile-time functions (`@comptime pub func ...`) with regular Cxy control flow (`var`, `if`, `for`, `while`, `switch`, `return`, recursion), importable across modules, accepting/returning any `ComptimeVal` (including types and `MemberMeta`), constant-folded at call sites, with step/depth guardrails and zero runtime footprint.
- **Phase 9C — Generic Contracts & `where` Clauses**:
  - Unified generic bounds `T: Bound` using `+` (AND), `|` (OR), `!` (NOT), and `(...)` covering interfaces (`T: Named + Measurable`), base classes, allowed type sets (`T: string | i32`), built-in predicates (`T: isStruct + isCopyable`), and `@contract` functions (`T: Serializable`, 1 param returning `bool`, implies `@comptime`), plus optional contextual `where <comptime-bool-expr>` for multi-parameter constraints.

---

## 8. Resolved Design Decisions

1. **Range inclusivity (`..` vs `..=`)**: Keep `..` half-open `[a, b)` in expressions/loops (matching Cxy `for`, Rust, Swift, Zig) and add `..=` for inclusive `[a, b]` (`'0'..='9'`). Existing `switch` `case a..b =>` stays inclusive for backwards compatibility and also accepts `a..=b`.
2. **`x in container` generality**: Support both compile-time tuple/range membership (`k in (.A, .B)`, `x in 0..n`) and extensible container membership via operator overload `` `in` `` (`op__in`) on `HashSet`, `HashMap`, `Vector`, `strview`, etc. (`!in` automatically negates).
3. **Error-defer spelling**: `defer! stmt` / `defer! { ... }` (mirrors `!T` throwing syntax, zero new keywords).
4. **Expression `if`/`switch`/`match` block tail expressions**: Block arms in expression `if`, `switch`, and `match` evaluate their final expression implicitly (`{ ...; expr }`, implemented in `2d9b569`), while explicit `yield expr` remains optionally accepted; single-expression arms use `=> expr`.
5. **Struct punning move syntax**: Support `Foo{ &&x, y }` alongside `Foo{ x, y }` (explicit ownership, matches Cxy's `&&` move convention).
6. **Typed `catch match` dispatch**: `is-a` semantics with compile-time error on shadowed/duplicate arms (`BaseErr` before `SubErr`), lowered to O(1) `switch (ex->__vptr->__tid)` for leaf `exception`/`@final` arms with `__cxy_isa` fallback for non-final base classes.
7. **Named payload enums vs new keyword**: Extend `enum` directly (zero new keywords, 100% backwards-compatible plain integer `enum`s, `: u8` sets tag width on payload enums, keeps `A | B` anonymous unions untouched).
8. **Comptime classification of payload enums & `@distinct`**: Keep `T.isTaggedEnum` and `T.isDistinct` orthogonal (`T.isEnum` stays `false` on payload enums; `T.isStruct`/`T.isInteger` stay `false` on `@distinct`) so existing generic `#if (T.isEnum)` / `#if (T.isStruct)` code never misfires.

---

## 9. Implementation Roadmap

| Phase | Features | Touches | Status |
|---|---|---|---|
| **Phase 1** (Zero/tiny grammar) | Zero-cost `StringLiteral` → `strview` + wider implicit construction, `Struct{ x, y }` punning, `??=` | `cxy-core` (tiny), `bodies.cxy`, `lower.cxy` | Done (`8df548e`) |
| **Phase 2** (Control-flow wins) | `?? return/break/continue/raise`, `catch return/...`, `x in (.A, .B)` / `!in` | `cxy-core`, `bodies.cxy`, `lower.cxy` | Done (`792c702`) |
| **Phase 3** (Blocks & cleanup) | Expression `switch`/`match`, `defer!`, block `catch`, typed `catch match` (`switch tid` + shadow check) | `cxy-core`, `bodies.cxy`, `lower*.cxy` | Done (`e76128b`) |
| **Phase 4** (Data & lambdas) | Struct/tuple destructuring, `...base` update, contextual closure inference | `cxy-core`, `bodies.cxy`, `lower*.cxy` | Done (`a995839`) |
| **Phase 5** (Call ergonomics) | Named call arguments (`fn(a, flag: true)`) | `cxy-core`, `bodies.cxy`, `lower-call.cxy` | Done (`3ee8d3d`) |
| **Phase 6** (Properties & flow) | `@property` getters/setters, labeled `break`/`continue`, `todo!()`/`unreachable!()` | `cxy-core`, `signatures.cxy`, `bodies.cxy`, `lower*.cxy` | Done (`e5ad5bd`) |
| **Phase 7** (Literals & exprs) | Raw strings (`r"..."`), dedented `"""..."""` / `f"""..."""`, expression `if`, optional indexing (`?.[i]`), `@distinct` newtypes | `cxy-core` (lexer+grammar), `bodies.cxy`, `lower*.cxy` | Done (`f051950`) |
| **Phase 8A** (Payload ADTs) | Named payload `enum` (unit/positional/named variants, compact tags, generics, methods, `match` patterns, RAII) | `cxy-core`, `signatures.cxy`, `bodies.cxy`, `lower*.cxy` | Done (`98ae0ba`) |
| **Phase 8B** (Extensions) | `extend` extension methods (`extend Type { ... }`, `extend[T] Vector[T] { ... }`) | `cxy-core`, `scope.cxy`, `signatures.cxy`, `bodies.cxy`, `lower*.cxy` | Done (`025b937`) |
| **Phase 9A** (Comptime reflection) | `@distinct`, tagged `enum`, `@property`, `extend`, `fields`/`methods`/visibility, func sigs, `typeArgs`, `implements!`, `isCopyable`, `alignof!`/`offsetof!`, `..=`/`in`/`f"..."`/expr `if` | `cxy-core`, `comptime.cxy`, `bodies.cxy`, `lower*.cxy` | Done (`1723d34`) |
| **Phase 9B** (Comptime functions) | Reusable `@comptime func` (AST interpreter, module imports, type/value returns, constant folding, step/depth limits) | `signatures.cxy`, `comptime.cxy`, `bodies.cxy`, `lower*.cxy` | Done (`3554f6b`) |
| **Phase 9C** (Generic contracts) | Generic bounds (`T: A + B`, `T: i32 \| string`, `T: isStruct`, `T: Concept`, `!`, `where` clauses) with call-site & body enforcement | `cxy-core`, `signatures.cxy`, `comptime.cxy`, `bodies.cxy`, `fmt` | Done (`ce8dd03`) |
| **Phase 9D** (Code-building `Ast`) | `@comptime func ...: Ast` with implicit fragment bag, `quote!` statement & expression forms, unevaluated `Ast` params, hygienic CST-replay splicing | `types.cxy`, `signatures.cxy`, `comptime.cxy`, `bodies.cxy`, `lower*.cxy` | Done |

Every phase updates `cxy fmt` and adds end-to-end runtime (`[run]` + `[memtrace]` with 0 leaks) and sema diagnostic snapshot tests under `tests/lang/sugar/`.
