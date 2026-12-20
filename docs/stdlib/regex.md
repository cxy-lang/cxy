# Regular Expressions (`stdlib/regex.cxy`)

The Cxy standard library provides a linear-time regular expression engine via `stdlib/regex.cxy` and an optional compile-time plugin (`import plugin "regex" as regex`) for zero-overhead pattern compilation.

## Overview

- **Linear-time $O(N \cdot M)$ execution** — Backed by a lockstep **Pike VM (Thompson NFA)**, immune to catastrophic backtracking (ReDoS).
- **Compile-time & runtime compilation** — Compile literal patterns at compile time via `regex::compile(...)` (catching syntax errors during compilation), or dynamically at runtime via `Regex.compile(...)`.
- **Two-pass capture extraction + `memchr` prefilter** — Fast bounds discovery skips capture slot copying across the haystack and jumps to literal prefix bytes with `memchr`.
- **Zero-copy `strview` slicing** — `Match` stores byte `Span`s rather than allocating substrings.

---

## Quick Start

### Compile-Time Compilation (`regex` Plugin)

`regex::compile` accepts a compile-time string literal. If the string starts with `/`, it must end with `/<flags>` (escape literal `/` inside the pattern as `\/`). Valid flags are `i` (`CaseInsensitive`), `m` (`Multiline`), `s` (`DotAll`), `g` (`Global`), and `U` (`Ungreedy`):

```cxy
import { Regex } from "stdlib/regex.cxy"
import plugin "regex" as regex

func main(): void {
    var rx = regex::compile("/(?<num>\\d+) years/g")
    var text = "You are 10 years old, 20 years young"

    for (const m: rx.matches(text)) {
        const num = m.namedText(text, "num")
        if (num)
            println("Number: ", *num)
    }
}
```

### Runtime Compilation (`Regex.compile`)

```cxy
import { Regex, Options } from "stdlib/regex.cxy"

func main(): void {
    var rx = Regex.compile("\\b[a-z]+\\b", Options.CaseInsensitive) catch |e| {
        println("Invalid regex: ", e.what())
        return
    }

    if (rx.isMatch("Hello 123")) {
        println("Matched!")
    }

    var replaced = rx.replaceAll("Hello 123 World", "WORD")
    println(replaced) // "WORD 123 WORD"
}
```

---

## Supported Syntax

| Feature | Syntax | Notes |
|---|---|---|
| Literals & escapes | `a`, `\.`, `\n`, `\r`, `\t`, `\f`, `\v`, `\0`, `\xHH` | Works over arbitrary byte slices (`strview`). |
| Wildcard | `.` | Matches any byte except `\n` (includes `\n` with `Options.DotAll`). |
| Character classes | `[abc]`, `[a-z0-9_]`, `[^0-9]` | 256-bit bitmap lookup. |
| Shorthands | `\d`, `\D`, `\w`, `\W`, `\s`, `\S` | ASCII digit, word (`[A-Za-z0-9_]`), whitespace. |
| Anchors | `^`, `$`, `\b`, `\B`, `\A`, `\z` | `^` / `$` respect `Options.Multiline`. |
| Greedy quantifiers | `*`, `+`, `?`, `{n}`, `{n,}`, `{n,m}` | Bounded repeats up to 1024 per quantifier. |
| Lazy quantifiers | `*?`, `+?`, `??`, `{n,m}?` | Non-greedy (leftmost-shortest) matching. |
| Groups & alternation | `(...)`, `(?:...)`, `(?<name>...)`, `(?P<name>...)`, `a\|b` | Group 0 is the full match. |
| Inline flags | `(?i)`, `(?m)`, `(?s)`, `(?U)`, `(?-i)`, `(?i:...)` | Scoped or pattern-wide flags. |

*(Backreferences `\1`, lookarounds `(?=...)`/`(?<=...)`, and Unicode property tables `\p{...}` are intentionally omitted to preserve linear-time guarantees and minimal binary size.)*

---

## API Reference

### `Options`
- `Options.None` (`0`)
- `Options.CaseInsensitive` (`1`) — ASCII case-insensitive matching (`i`)
- `Options.Multiline` (`2`) — `^` and `$` match line boundaries (`m`)
- `Options.DotAll` (`4`) — `.` matches `\n` (`s`)
- `Options.Global` (`8`) — `rx.matches(text)` returns all non-overlapping matches
- `Options.Ungreedy` (`16`) — invert quantifier greediness by default (`U`)

### `Span`
- `start: u64`, `end: u64`
- `len(): u64` — byte length (`end - start`)
- `empty(): bool` — `true` if zero-length
- `slice(text: strview): strview` — returns substring slice

### `Match`
- `full(): Span` — full match span (group 0)
- `text(haystack: strview): strview` — full matched slice
- `group(idx: u64): Span?` — capture group span (`null` if unmatched/out of bounds)
- `groupText(haystack: strview, idx: u64): strview?`
- `named(name: strview): Span?` — named capture group span
- `namedText(haystack: strview, name: strview): strview?`
- `groupCount(): u64`

### `Regex`
- `Regex.compile(pattern: strview, options: Options = Options.None): !Regex`
- `Regex.escape(literal: strview): String`
- `isMatch(text: strview): bool`
- `isExactMatch(text: strview): bool`
- `find(text: strview, start: u64 = 0): Match?`
- `findAll(text: strview): Vector[Match]`
- `matches(text: strview): Vector[Match]` — all matches if `Options.Global`, else at most 1
- `findIter(text: strview): MatchIter[Regex]` — lazy iterator for `for (const m: rx.findIter(text))`
- `replace(text: strview, replacement: strview): String` — supports `$0`, `$&`, `$1..$N`, `${name}`, `$$`
- `replaceAll(text: strview, replacement: strview): String`
- `split(text: strview, limit: i64 = -1): Vector[strview]`
- `pattern(): strview`, `options(): Options`, `groupCount(): u64`
