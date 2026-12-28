# Error Handling and Exceptions

Cxy handles recoverable errors with **checked exceptions**: any function that
can fail declares so in its return type (`!T` or `!void`), and callers must
either handle the failure with `catch` or propagate it by returning `!U`
themselves. Combined with `defer` and `defer!`, error paths stay explicit,
fast, and leak-free.

## Declaring Exceptions

Only declared exception types can be raised. Declare an exception with the
`exception` keyword:

```cxy
exception EmptyInput
exception TimeoutError => "operation timed out"
exception ConfigError {
    return "invalid configuration"
}
exception IoError(msg: String) => msg.str()
```

An exception declaration has:

1. A **name** (`EmptyInput`, `IoError`).
2. Optional **parameters** (just like function parameters, including default
   values). Parameters are how an exception carries state.
3. An optional **body** (`=> expr` or `{ ... }`) that returns a `string`
   describing the error. That message is returned by `.what()` when the
   exception is caught or printed.

Parameters can hold owned values such as `String` and compute a default message
inside the body:

```cxy
exception HttpError(status: i32, msg: String = null) {
    if msg == null {
        msg = f"HTTP request failed with status {status}"
    }
    return msg.str()
}
```

## Fallible Functions (`!T`) and `raise`

Prefix a function's return type with `!` to declare that it may raise an
exception:

- `!void` — returns nothing on success, or raises an exception.
- `!i32`, `!String`, `!Config` — returns a value of that type on success, or
  raises an exception.

Use `raise` to throw a declared exception:

```cxy
exception DivByZeroError => "division by zero"

func divide(a: i32, b: i32): !i32 {
    if b == 0 {
        raise DivByZeroError()
    }
    return a / b
}
```

### Automatic propagation

Calling a throwing function without a `catch` automatically propagates any
raised exception to the caller. Because propagation is checked at compile time,
the enclosing function must also have a `!` return type:

```cxy
func average(total: i32, count: i32): !i32 {
    // If divide raises, average immediately exits and propagates the error
    return divide(total, count)
}
```

Calling a `!T` function inside a non-throwing function without handling it is a
compile error. In particular, an uncaught throwing expression cannot be used
directly as an `if` or `while` condition inside a non-throwing function — handle
it with `catch` (for example, `if isReady() catch false { ... }`) or mark the
enclosing function `!T`.

Throwing (`func(...) -> !R`) and non-throwing (`func(...) -> R`) function and
closure types are also strictly distinct: assigning or passing one where the
other is expected is rejected with a type mismatch error (`E0501`).

### Re-raising (`raise`)

Inside a `catch` block, a bare `raise` statement re-throws the exception that
was just caught (also requiring an enclosing `!` function or outer `catch`):

```cxy
func loadPort(text: strview): !i32 {
    return parsePort(text) catch {
        stderr << "failed to parse port: " << ex!.what() << "\n"
        raise
    }
}
```

## Catching Exceptions

The `catch` operator handles errors produced by its left-hand expression. Using
`catch` on an expression that cannot raise is a compile error.

### Fallback value (`catch expr`)

Supply a default value of the same type when the call fails:

```cxy
var port = parsePort(raw) catch 8080
var text = readFile("config.yaml") catch "".S
```

### Ignoring an error (`catch discard`)

When the return value is unused (`!void` or a discarded expression statement),
use `catch discard` to explicitly ignore any raised exception:

```cxy
writeAuditLog("started") catch discard
```

`catch discard` is only allowed when the expression's value is not used.

### Control-flow exits (`catch return`, `break`, `continue`)

The right-hand side of `catch` can be a control-flow statement (`return`,
`break`, `continue`, or `raise`), letting you write concise early exits without
nested blocks:

```cxy
func tryLoad(path: strview): bool {
    var raw = readFile(path) catch return false
    var cfg = parseConfig(raw.view()) catch return false
    apply(cfg)
    return true
}

for path in candidates {
    var cfg = loadConfig(path) catch continue
    useConfig(cfg)
    break
}
```

### Catch blocks, `yield`, and inspecting the exception (`ex!` / `catch as ex`)

For multi-step recovery, attach a block to `catch`. If the `catch` expression
produces a non-`void` value that is used, every non-exiting path through the
block must produce a fallback with `yield`:

```cxy
var result = divide(10, denom) catch {
    stderr << "warning: " << ex!.what() << "\n"
    yield 0
}
```

You can inspect the caught exception either with the built-in `ex!` macro or by
binding it explicitly with `catch as ex`:

```cxy
var result = divide(10, denom) catch as ex {
    stderr << "warning: " << ex.what() << "\n"
    yield 0
}
```

### Grouping multiple calls with block `catch`

When several throwing operations share the same error handler, wrap them in a
block followed by `catch`. Block `catch` works both as a statement and as an
expression with `yield`:

```cxy
// Statement form
{
    var raw = readFile(path)
    var cfg = parseConfig(raw.view())
    validate(&cfg)
} catch as ex {
    stderr << "startup failed: " << ex.what() << "\n"
}

// Expression form
var port = {
    var raw = readFile("port.txt")
    yield parsePort(raw.view())
} catch 8080
```

### Dispatching by exception type (`catch match`)

Use `catch match` to handle different exception types separately:

```cxy
exception IoError(msg: String) => msg.str()
exception PermError(msg: String) => msg.str()

var code = openResource(path) catch match {
    IoError as ex => {
        stderr << "I/O problem: " << ex.what() << "\n"
        yield 1
    }
    PermError as ex => {
        stderr << "permission denied: " << ex.what() << "\n"
        yield 2
    }
    ... => 99
}
```

`catch match` also composes naturally with block `catch`:

```cxy
{
    var data = readFile(path)
    process(data.view())
} catch match {
    IoError as ex => stderr << "read failed: " << ex.what() << "\n"
    PermError as ex => stderr << "access denied: " << ex.what() << "\n"
    ... => stderr << "unexpected error\n"
}
```

Inside a **throwing (`!T`) function**, omitting the wildcard `...` arm
automatically re-raises any unmatched exception to the caller:

```cxy
func readWithFallback(path: strview): !String {
    return readFile(path) catch match {
        IoError as ex => {
            stderr << "falling back after I/O error: " << ex.what() << "\n"
            yield "".S
        }
        // PermError and all other exceptions automatically propagate
    }
}
```

Inside a non-throwing function, `catch match` must include a `...` arm so all
possible exceptions are accounted for.

## Cleanup on Error Paths: `defer` and `defer!`

In Cxy, owned local variables (`class` handles and `struct`s with destructors)
are always destroyed automatically when a scope unwinds due to an exception.
For non-RAII cleanup — unlocking a mutex, closing a raw file descriptor, or
rolling back a multi-step transaction — pair exceptions with `defer` and
`defer!`:

- **`defer <stmt>`** runs when the enclosing scope exits for **any** reason
  (normal completion, `return`, `break`, or `raise`).
- **`defer! <stmt>`** runs **only** when the enclosing scope exits because of
  an error (`raise` or an uncaught propagated exception). It is valid inside
  throwing (`!T`) functions and inside block `catch` bodies.

Multiple deferred actions run in **reverse order of registration** (LIFO):

```cxy
exception TxError(msg: String) => msg.str()

func runTransaction(conn: &DbConn, failStep2: bool): !i32 {
    conn.begin()
    defer conn.release()              // always runs on exit
    defer! conn.rollback()            // runs only if a later step raises

    var a = conn.execStep1()
    defer! { conn.clearTempCache() }  // runs before rollback() on error

    if failStep2 {
        raise TxError("step 2 failed".S)
    }

    conn.commit()
    return a
}
```

- On success (`failStep2 == false`): `commit()` runs, then `conn.release()`.
  Neither `defer!` action executes.
- On error (`failStep2 == true`): `clearTempCache()` runs first, then
  `rollback()`, then `conn.release()`, and `TxError` propagates to the caller.

Similarly, `defer!` makes resource-acquiring constructors clean without manual
`catch { cleanup(); raise }` boilerplate:

```cxy
func openHeader(path: strview): !File {
    var fd = openRaw(path)
    defer! closeRaw(fd)        // closes fd only if readHeader raises
    var hdr = readHeader(fd)
    return File{ fd, hdr }     // ownership of fd transfers to the caller
}
```

## Unhandled Exceptions and Stack Traces

If `main` has return type `!void` (or `!i32`) and an exception propagates all
the way out of `main`, the runtime prints the exception name, message, and a
call stack trace before aborting:

```cxy
exception AgeError(msg: String) => msg.str()

struct User {
    - name: String
    - age: i32 = 16

    func `init`(name: String) {
        this.name = &&name
    }

    func drink(): !void {
        if age < 21 {
            raise AgeError(f"{name} is under age")
        }
        println("Cheers!")
    }
}

func main(): !void {
    var user = User("Carter".S)
    user.drink()
}
```

```text
AgeError("Carter is under age") at:
 User::drink (app.cxy:12)
 main (app.cxy:20)
```

Build with `-g` (`cxy build -g`) to ensure full source file and line
information in stack traces. When `raise` is expanded from inside a macro (such
as `ok!` or a custom assertion macro), the stack trace points directly to the
**macro callsite** rather than the macro definition.
