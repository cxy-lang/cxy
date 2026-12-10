# Stage 0 issues found while writing cxy-cxy

Bugs and sharp edges in the C compiler (`cxy`) hit while writing cxy-cxy (design §7).
Each entry: what happened, minimal repro, workaround used, status.

| # | Area | Issue | Workaround | Status |
|---|---|---|---|---|
| 1 | Parser | A field initializer followed by a line starting with `- name` (private field) parses as subtraction: `_size: u32 = 0` / `- _starts = ...` becomes `0 - _starts`, then reports `expecting struct member` | Terminate private field declarations with `;` | Open (language: newline is not a separator after an expression) |
| 2 | Sema | `var i = 0` infers the smallest integer type (`i8`), so `while i < 1000 { i += 1 }` never terminates; only a C compiler warning (`-Wtautological-constant-out-of-range-compare`) hints at it | Give loop counters an explicit type: `var i = 0`u32` | Open (consider inferring at least `i32`, or widening from the compared constant) |
| 3 | Sema | A class whose fields all have defaults has no implicit constructor: `Diagnostics()` fails with `does not have a constructor` | Declare `func `init`() {}` | Open (by design?) |
| 4 | Parser | `range` is a keyword, so it can't be a field or parameter name; error points at later lines (`expecting 'identifier', but got 'func'`) rather than the keyword | Use `span` | Open (diagnostic quality) |
