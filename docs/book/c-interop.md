# C Interoperability & Inline Assembly

Cxy integrates directly with the C ecosystem with **zero wrapper boilerplate**.
You can import C headers straight into a Cxy module, compile companion C or
Objective-C source files alongside your Cxy code, link native libraries and
macOS frameworks, pass Cxy callbacks to C APIs, and drop down to inline
assembly when hardware-level control is required.

---

## Direct C Header Imports

Import any system or local C header with `import "<header>" as <alias>`. C
header imports always require a namespace alias:

```cxy
module sys_demo

import "stdio.h" as cstdio
import "math.h" as cmath
import "unistd.h" as unistd
import "./my_lib.h" as lib

pub func isTerminal(fd: i32): bool => unistd.isatty(fd) != 0

pub func hypotenuse(a: f64, b: f64): f64 => cmath.sqrt(a * a + b * b)

func main(): i32 {
    cstdio.puts("hello from C" !: ^const char)
    println("diag=", hypotenuse(3.0, 4.0))
    return 0
}
```

When you import a C header:

- C functions, structs, unions, typedefs, and enums are accessed through the
  namespace alias (`cmath.sqrt`, `unistd.isatty`, `lib.MyConfig`).
- C `#define` constants and function-like macros from the header are available
  with `!` (for example, `EINTR!`, `INT_MAX!`, `_SC_NPROCESSORS_ONLN!`).
- Relative paths like `"./my_lib.h"` or `"native/evloop/ae.h"` resolve
  relative to the importing `.cxy` file; standard headers like `"stdio.h"` and
  `"openssl/ssl.h"` resolve through the system and configured C include paths.

---

## Compiling & Linking C and Objective-C Sources

You do not need an external Makefile or CMake script to compile small C or
Objective-C bridges alongside your Cxy code. Cxy lets you declare native
sources and libraries right inside the module that wraps them, or project-wide
in `Cxyfile.yaml`.

### Inline directives (`@__cc` and `@__cc:clib`)

Use `@__cc` to compile a `.c` or `.m` source file relative to the current
`.cxy` file, and `@__cc:clib` to link a C library:

```cxy
module crypto_wrap

import "openssl/ssl.h" as SSL
import "openssl/crypto.h" as CRYPTO
import "./native/helper.h" as helper

@__cc "native/helper.c"
@__cc:clib "crypto"
@__cc:clib "ssl"
```

- **`.c` files** are compiled automatically with the C compiler and linked into
  the final binary.
- **`.m` (Objective-C) files** are automatically compiled with `-fobjc-arc`,
  making it straightforward to bridge Apple frameworks like Metal, AppKit, or
  CoreFoundation.
- **`@__cc:clib "name"`** links `-lname` (e.g. `@__cc:clib "sqlite3"`,
  `@__cc:clib "z"`).

### Linking macOS frameworks

On macOS, prefix a library name with `framework:` to pass `-framework <Name>`
to the linker:

```cxy
##if (defined MACOS) {
    import "./native/metal_bridge.h" as metal
    __cc "native/metal_bridge.m"
    __cc:clib "framework:Metal"
    __cc:clib "framework:Foundation"
} else ##if (defined LINUX) {
    import "dlfcn.h" as dl
    __cc:clib "dl"
}
```

Inside a top-level `##if (...) { ... }` block, write `__cc` and `__cc:clib`
without the leading `@`. This keeps platform-specific headers, native sources,
and linker flags cleanly grouped in one place.

### Project-wide C settings in `Cxyfile.yaml`

For libraries, header directories, or preprocessor macros shared across a whole
project, declare them under `build:` (or per-target under `builds:`) in
`Cxyfile.yaml`:

```yaml
package:
  name: my-app
  version: 0.1.0

build:
  entry: main.cxy
  output: my-app
  c-header-dirs:
    - third_party/include
    - /opt/homebrew/include
  c-lib-dirs:
    - third_party/lib
    - /opt/homebrew/lib
  c-libs:
    - sqlite3
    - ssl
    - crypto
    - framework:CoreFoundation
  c-defines:
    - SQLITE_THREADSAFE=1
  c-flags:
    - -fno-omit-frame-pointer
```

| `Cxyfile.yaml` field | Effect |
| --- | --- |
| `c-libs` | Links each entry as `-l<name>`, or `-framework <Name>` when prefixed with `framework:` |
| `c-lib-dirs` | Adds `-L<dir>` library search paths |
| `c-header-dirs` | Adds `-I<dir>` include paths for both C header imports and companion C/ObjC sources |
| `c-defines` | Passes `-D<MACRO>` to both C header imports and companion C/ObjC sources |
| `c-flags` | Passes extra compiler flags directly to the C compiler |

See [Packages & Workspaces](packages.md) for multi-target builds and
dependency install hooks.

---

## Calling C Functions & Exporting Cxy Callbacks

### Declaring external C symbols (`extern`)

When you only need a handful of C functions and do not want to import an entire
header, declare them directly with `extern func`:

```cxy
extern func puts(s: ^const char): i32
pub extern func strlen(s: string): u64
pub extern func snprintf(buf: ^char, len: u64, fmt: string, ...args: auto): i64
```

You can combine `extern func` with attributes such as `@noreturn` (for
functions like `_exit`) when appropriate:

```cxy
@noreturn
extern func _exit(code: i32): void
```

### Exporting Cxy functions to C (`@linkage("External")`)

By default, Cxy mangles top-level function names to prevent collisions across
modules. To expose a Cxy function under its exact, unmangled C symbol name —
for example, so C code can call into your library or a host can load it with
`dlsym` — annotate it with `@linkage("External")`:

```cxy
@linkage("External")
pub func mylib_add(a: i32, b: i32): i32 => a + b
```

(`@linkage("Weak")` similarly preserves the unmangled symbol name with weak
linkage.)

### Passing Cxy functions as C callbacks (`@pure`)

In Cxy, an ordinary function value (`func(i32) -> void`) is a **closure** that
pairs a code pointer with a capture environment. C APIs, however, expect a
plain raw function pointer with no capture environment.

Mark callback types, fields, parameters, or variables with **`@pure`** to use
the raw C function-pointer ABI:

```cxy
struct TimerConfig {
    intervalMs: i32
    @pure onTick: func(tick: i32, userData: ^void) -> void
    userData: ^void
}

struct AppState {
    count: i32 = 0
}

// Top-level non-capturing function matching the raw C callback signature
@pure
func handleTick(tick: i32, userData: ^void): void {
    var state = userData !: ^AppState
    state.count += tick
}

func runTimer(): void {
    var state = AppState{ count: 0 }
    var cfg = TimerConfig{
        intervalMs: 100,
        onTick: handleTick,
        userData: ptrof state !: ^void
    }
    cfg.onTick(1, cfg.userData)
    println("ticks=", state.count)
}
```

Key rules for `@pure` callbacks:

- `@pure` function pointers **cannot capture local variables** — pass state
  through C's conventional `userData: ^void` pointer instead.
- Parameters of `extern func` declarations that have a `func(...) -> ...` type
  are treated as raw C function pointers automatically.
- You can also annotate a Cxy wrapper function (`@pure func register(cb: func(i32) -> i32)`),
  a struct field (`@pure cb: func(i32) -> i32`), or a local variable
  (`@pure var fp: func(i32) -> i32 = myFn`).

---

## Bridging Types Safely

### Common C-to-Cxy type mapping

| C type | Cxy type | Notes |
| --- | --- | --- |
| `void` | `void` | Return type only |
| `bool` / `_Bool` | `bool` | 1-byte boolean |
| `char` / `unsigned char` | `char` / `u8` | Cast explicitly with `<u8>c` / `<char>b` |
| `int8_t` .. `int64_t` | `i8`, `i16`, `i32`, `i64` | Fixed-width signed integers |
| `uint8_t` .. `uint64_t` | `u8`, `u16`, `u32`, `u64` | Fixed-width unsigned integers |
| `int` / `unsigned int` | `i32` / `u32` | On 64-bit Unix/Windows targets |
| `size_t` / `ssize_t` | `u64` / `i64` | On 64-bit platforms |
| `float` / `double` | `f32` / `f64` | IEEE 754 floating point |
| `T *` / `const T *` | `^T` / `^const T` | Nullable raw C pointers |
| `void *` / `const void *` | `^void` / `^const void` | Untyped raw pointers |
| `const char *` | `^const char` or `string` | NUL-terminated C string |
| `T[N]` | `[T, N]` | Fixed-size array |
| `struct Foo *` (opaque handle) | `^lib.Foo` or `opaque` | Opaque C handle |

### Pointers (`^T`, `ptrof`, `ptroff!`, `slice!`, `!:`)

Unlike Cxy references (`&T`, which are non-null and auto-dereference), raw C
pointers (`^T`, `^const T`, `^void`) are nullable and explicit:

- **`ptrof x`** takes the raw address of a variable or field (`^T`).
- **`*ptr`** dereferences a raw pointer (check `ptr != null` first).
- **`ptroff!(ptr + n)`** performs element-wise pointer arithmetic cleanly
  (negative offsets like `ptroff!(ptr + (-1))` are also supported).
- **`slice!(ptr, count)`** wraps a raw pointer and element count into a Cxy
  slice `[T]`.
- **`expr !: TargetType`** performs an explicit unsafe reinterpret cast between
  pointer types (e.g. `buf !: ^const void`, `raw !: ^u8`).

```cxy
import "unistd.h" as unistd

func writeAll(fd: i32, data: ^const u8, total: u64): !void {
    var written = 0.u64
    while written < total {
        var n = unistd.write(
            fd,
            ptroff!(data + written) !: ^const void,
            total - written
        )
        if n <= 0 { break }
        written += <u64>n
    }
}
```

### Passing and receiving strings

Cxy has three string types, and crossing the C boundary safely depends on
which one you hold:

| Cxy type | NUL-terminated? | Passing to C |
| --- | --- | --- |
| `string` (literals like `"hi"`) | Always | Pass directly where `string` is expected, or cast with `s !: ^const char` |
| `String` (owned mutable buffer) | Always (`s.str()`) | **Bind to a `var` first**, then pass `s.str() !: ^const char` (or `s.data()` + `s.size()`) |
| `strview` (borrowed slice) | **Not guaranteed** | For pointer+length APIs, pass `v.data() !: ^const void` and `v.size()`. For NUL-terminated APIs, copy into a `var owned = String(v)` first |

```cxy
import "stdlib.h" as cstdlib
import "unistd.h" as unistd

// 1. Passing an owned String to a NUL-terminated C function
func removeFile(path: strview): i32 {
    var owned = String(path)                // guarantees NUL termination & stable lifetime
    return unistd.unlink(owned.str() !: ^const char)
}

// 2. Receiving a `const char *` from C
func readEnvVar(name: string): String? {
    var raw = cstdlib.getenv(name !: ^const char)
    if raw == null {
        return null
    }
    return String(raw !: string)            // copy into owned Cxy String
}
```

> **Watch out:** Never pass a temporary `String`'s `.str()` directly to C
> (`unlink(f"/tmp/{id}".str() !: ^const char)`). Bind the `String` to a `var`
> first so its buffer stays alive across the C call.

### C structs, out-parameters, and fixed arrays

C structs imported from a header can be value-initialized with `{}` (which
zero-initializes all fields) and passed by address with `ptrof`:

```cxy
import "sys/wait.h" as syswait
import "unistd.h" as unistd

func waitForPid(pid: i32): i32 {
    var status = 0.i32
    while syswait.waitpid(pid, ptrof status, 0) < 0 {
        if errno! != EINTR! { return -1 }
    }
    return status
}

func currentWorkingDir(): String? {
    var buf: [char, 1024]
    var ptr = unistd.getcwd(ptrof buf.[0], len!(buf))
    if ptr == null { return null }
    return String(ptr !: string)
}
```

When defining a Cxy `struct` that must match a C binary layout (for example, a
packed network header or a SIMD-aligned struct passed to C), use `@packed` and
`@align(N)`:

```cxy
@packed
pub struct PacketHeader {
    magic: u16
    flags: u8
    length: u32
}

@align(16)
pub struct Vec4 {
    x: f32
    y: f32
    z: f32
    w: f32
}
```

---

## Inline Assembly (`asm`)

When you need instructions that C and Cxy do not expose directly — such as
reading hardware cycle counters, emitting custom memory barriers, or
context-switching registers — Cxy supports extended inline assembly with `asm`:

```cxy
asm("template" : outputs : inputs : clobbers)
```

Attach `@volatile` (`@volatile asm(...)`) whenever the instruction has side
effects, interacts with hardware state, or must not be removed or reordered by
the optimizer.

### Template syntax and constraints

Cxy uses familiar GCC/Clang extended-asm constraints, with a cleaner template
syntax:

- **Operands** use `$0`, `$1`, `$2`, ... (numbered across outputs first, then
  inputs).
- **Unique local labels** inside a template use `$=` (e.g. `LOOP$=:`).
- **Registers** are written with a single `%` (e.g. `%rax`, `%rsp` — no `%%`
  doubling required).
- **Literal `$` immediates** (on x86 AT&T syntax) are escaped as `$$` (e.g.
  `$$1`).
- **Constraints**: `"=r"(out)` for a write-only register output, `"=&r"(out)`
  for an early-clobber output, `"+r"(inout)` for read-write, `"r"(in)` for an
  input register, and `"memory"` / `"cc"` in the clobber list when memory or
  condition flags are modified.
- Multi-line templates use triple-quoted strings `"""..."""`.

### Architecture-guarded example

Always guard architecture-specific `asm` blocks with `#if (defined ...)` and
provide a clean fallback where possible:

```cxy
/// Reads a high-resolution hardware tick counter.
@inline
pub func readCycleCounter(): u64 {
    #if (defined __x86_64) {
        var lo: u32 = 0
        var hi: u32 = 0
        @volatile asm(
            "rdtsc" :
            "=a"(lo), "=d"(hi) :
            :
        )
        return (<u64>hi << 32) | <u64>lo
    } else #if (defined __aarch64__) {
        var cnt: u64 = 0
        @volatile asm(
            "mrs $0, cntvct_el0" :
            "=r"(cnt) :
            :
        )
        return cnt
    } else {
        return 0.u64
    }
}

/// Compiler memory barrier preventing reordering across this point.
@inline
pub func compilerBarrier(): void {
    @volatile asm("" : : : "memory")
}
```

### Practical tips for inline assembly

1. **Reach for standard abstractions first.** For atomics and memory ordering,
   use `Atomic[T]` from `stdlib/atomic.cxy`. For vector math, use `Simd[T, N]`
   and `stdlib/simd.cxy` (see [SIMD & Parallel Computing](simd-and-parallel.md)).
   Reserve `asm` for instructions that genuinely have no portable equivalent.
2. **Use `@volatile` by default for side effects.** Without `@volatile`, an
   `asm` statement whose outputs are unused — or whose inputs appear unchanged
   — may be hoisted out of loops or eliminated entirely.
3. **List every clobber accurately.** Missing `"memory"`, `"cc"`, or a scratch
   register can cause subtle bugs that only appear under `-O 2` / `-O 3`. Use
   `"=&r"` (early-clobber) for outputs written before all inputs have been read.
4. **Keep `asm` blocks tiny and wrapped.** Encapsulate each assembly snippet in
   a small `@inline` helper function guarded by `#if (defined __x86_64)` /
   `#if (defined __aarch64__)` so the rest of your codebase stays portable and
   easy to test.
