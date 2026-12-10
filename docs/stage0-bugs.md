# Stage 0 issues found while writing cxy-cxy

Bugs and sharp edges in the C compiler (`cxy`) hit while writing cxy-cxy (design §7).
Each entry: what happened, minimal repro, workaround used, status.

| # | Area | Issue | Workaround | Status |
|---|---|---|---|---|
| 1 | Parser | A field initializer followed by a line starting with `- name` (private field) parses as subtraction: `_size: u32 = 0` / `- _starts = ...` becomes `0 - _starts`, then reports `expecting struct member` | Terminate private field declarations with `;` | Open (language: newline is not a separator after an expression) |
| 2 | Sema | `var i = 0` infers the smallest integer type (`i8`), so `while i < 1000 { i += 1 }` never terminates; only a C compiler warning (`-Wtautological-constant-out-of-range-compare`) hints at it | Give loop counters an explicit type: `var i = 0.u32` | Open (consider inferring at least `i32`, or widening from the compared constant) |
| 3 | Sema | A class whose fields all have defaults has no implicit constructor: `Diagnostics()` fails with `does not have a constructor` | Declare `func `init`() {}` | Open (by design?) |
| 4 | Parser | `range` is a keyword, so it can't be a field or parameter name; error points at later lines (`expecting 'identifier', but got 'func'`) rather than the keyword | Use `span` | Open (diagnostic quality) |
| 5 | Sema | `os << value` rejects a `const` enum (`type enum kinds.SyntaxKind not supported by OutputStream::<<`), e.g. `tok.kind` from `for (const tok, _: tokens)`; non-const enums print fine | Copy into a `var` first | Open (`U.isEnum` false for const-wrapped enum in `builtins.cxy` `<<`) |
| 6 | Parser | A macro call right before a block in a paren-less condition is misparsed: `if depth != FSTRING_TEXT! {` and `while i < len!(args) {` report `... without parentheses requires braces around body` | Parenthesize the condition | Open |
| 7 | Sema | Calling a method defined later in the class fails when the callee has an inferred return type (`returning a deducted type before the return type is deduced`), even for `void` helpers | Annotate return types (`: void`, `: bool`) | Open (by design, but common) |
| 8 | Parser | `@inline - func f()` (attribute before a private member's `-`) is rejected; also `@inline - const func f() => expr` | Put the attribute on its own line | Open |
| 10 | Sema | `v.[i]` on a `Vector` of structs yields a reference: `v.[i].field = x` is rejected (`lhs of assignment expression is a constant`), and `var e = v.[i]` aliases the element, so reading `e.field` after `v.[i] = ...` sees the new value | Assign whole elements (`v.[i] = S{...}`) and copy fields into locals before overwriting | Open |
| 11 | Parser | `maybeClosure` tests `checkPeek(P, 2, tokIdent) && checkPeek(P, 2, tokColon)` for `(...a: T) =>`, which is always false, so a closure starting with a variadic param is parsed as a tuple | cxy-cxy mirrors it for now | Open (should be `checkPeek(P, 3, tokColon)`) |
| 12 | Parser | `macroDecl` checks `check(P, tokAssign) && peek(P, tokLParen)`: `peek` takes an index, so the second test is always true and `macro X = ...` always takes the expression form | Harmless today | Open |
| 9 | Comptime | `E.members` / `V.attributes` only work on a generic type parameter; on a concrete enum `K.members` is read as an enum option (`enum K does not have an option named members`) | Wrap in a generic: `func makeKeywords[E]()` called as `makeKeywords[SyntaxKind]()` | Open |
