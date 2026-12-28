# Operating System & Process Primitives (`stdlib/os.cxy`)

The Cxy standard library provides POSIX operating system primitives through `stdlib/os.cxy`, including environment variables, file descriptors, file I/O streams, temporary files, signal handling, and child process management.

## Overview

- **Child processes** — Spawn commands directly (`capture`, `spawn`, `execvp`, `execvpe`, `execlp`, `execlpe`) or via a shell (`shell`, `execute`, `sh!`), with piped `stdin`/`stdout`/`stderr`, process-group isolation, and coroutine-friendly `waitAsync()`.
- **File I/O & streams** — Owning `FileDescriptor`, `FileInputStream`, `FileOutputStream`, `readAll`, `copy`, and `TempFile` (`mkstemp`), with both synchronous and coroutine-friendly async (`readAsync`, `writeAsync`) operations.
- **Environment & terminal** — `getenv`, `setenv`, `unsetenv`, and `readPrompt` (with optional echo suppression for passwords).
- **Signals** — Coroutine-friendly `waitSignal([SIGTERM!, SIGINT!])` without blocking other tasks.

---

## Quick Start

```cxy
import "stdlib/os.cxy" as os

func main(args: [string]): !void {
    // 1. Execute a command and capture its stdout/stderr
    var proc = os.capture("ls", "-al", ".")
    var out = proc.stdout().readAsync()
    var err = proc.stderr().readAsync()
    var code = proc.waitAsync()

    if code == 0 {
        stdout << out
    } else {
        stderr << "error (" << code << "): " << err
    }

    // 2. Execute a shell command and capture its output
    var shProc = os.shell("echo Hello $MY_NAME", { MY_NAME: "Cxy" })
    stdout << shProc.stdout().readAsync()
    var _ = shProc.waitAsync()

    // 3. Execute a shell command inheriting parent stdio using the `sh!` macro
    //    (expands to os.execute(cmd, env))
    var status = os.sh!("echo Hello ${USERNAME}", { USERNAME: "awesome" })
    println("exit code: ", status)
}
```

---

## Environment Variables & Terminal Input

### Functions

| Function | Signature | Description |
|---|---|---|
| `getenv` | `func getenv(name: string, def: string = null): !strview` | Looks up environment variable `name`, returning a `strview` or `def`. Raises `OSError` if unset and `def == null`. |
| `setenv` | `func setenv(name: string, value: string, overwrite: bool = false): !void` | Sets `name=value` (only overwrites an existing variable if `overwrite == true`). Raises `OSError` on failure. |
| `unsetenv` | `func unsetenv(name: string): !void` | Removes `name` from the process environment. Raises `OSError` on failure. |
| `readPrompt` | `func readPrompt(prompt: strview, echo: bool = true): !String` | Prints `prompt` (when stdin is a TTY) and reads one line (up to 1023 bytes, CR/LF stripped). Set `echo: false` for password input. Raises `OSError` on EOF or failure. |

```cxy
import { getenv, setenv, unsetenv, readPrompt } from "stdlib/os.cxy"

func main(): !void {
    var home = getenv("HOME", "/tmp")
    println("HOME = ", home)

    setenv("APP_MODE", "dev", overwrite: true)
    println("APP_MODE = ", getenv("APP_MODE"))
    unsetenv("APP_MODE")

    var secret = readPrompt("Password: ".s, echo: false)
    println("Read ", secret.size(), " bytes")
}
```

---

## Files, Descriptors, Temp Files, and Streams

### Quick File Reading & Copying

```cxy
import { readAll, open, mkstemp, copy } from "stdlib/os.cxy"

func main(): !void {
    // Read an entire file into a String (use nonBlocking: true inside coroutines)
    var content = readAll("README.md", nonBlocking: true)
    println("Read ", content.size(), " bytes")

    // Create a temporary file (automatically unlinked when `tmp` is dropped, unless `tmp.keep()` is called)
    var tmp = mkstemp("/tmp/cxy-demo-", ".txt".s)
    var src = open("README.md")
    copy(&tmp, &src)
    println("Copied ", tmp.size(), " bytes to ", tmp.name())
}
```

### File & Metadata API

| Symbol | Signature / Members | Description |
|---|---|---|
| `Stat` | `type Stat = nos.Stat` | POSIX `struct stat` record. |
| `stat` / `fstat` / `lstat` | `func stat(path: string, s: ^Stat)`, `func fstat(fd: i32, s: ^Stat)`, `func lstat(path: string, s: ^Stat)` | Queries file metadata (`0` on success, `-1` on error). |
| `setNonblocking` | `func setNonblocking(fd: i32, blocking: bool = false): bool` | Sets (`blocking: false`) or clears (`blocking: true`) `O_NONBLOCK` on `fd`. |
| `Seek` | `enum Seek { Set, Current, End }` | Origin for `seek(...)` operations. |
| `FileDescriptor` | `fd: i32`, `size(): !u64`, `close()`, `!!` | Owning or borrowed OS file descriptor wrapper (closes on drop when opened via `open`). |
| `open` | `func open(path: string\|strview\|String, nonBlocking: bool = true, flags: i32 = O_RDONLY!, mode: i32 = 0o666): !FileDescriptor` | Opens `path`, returning an owning `FileDescriptor` that closes on drop. Raises `IOError` on failure. |
| `TempFile` | `fd: i32`, `path: String`, `name(): &String`, `size(): !u64`, `keep(): String`, `!!` | Temporary file handle from `mkstemp`. Unlinks `path` on drop unless `keep()` is called. |
| `mkstemp` | `func mkstemp(prefix: string, suffix: strview = strview(), nonBlocking: bool = true): !TempFile` | Creates a unique temp file `<prefix>XXXXXX<suffix>`. Raises `IOError` on failure. |
| `copy` | `func copy[Src, Dest](dst: &const Dest, src: &const Src): !void` | Copies data between `FileDescriptor`, `TempFile`, or source path string (uses `fcopyfile` on macOS, `sendfile` on Linux). Pass a writable `FileDescriptor`/`TempFile` for `dst`. |
| `readAll` | `func readAll(path: string\|strview\|String, nonBlocking: bool = false): !String` | Reads the entire file into a `String` (synchronous mode caps regular files at 1 MiB; `nonBlocking: true` uses `readAsync()`). |

### `FileInputStream` and `FileOutputStream`

`FileInputStream` (inherits `InputStream`) and `FileOutputStream` (inherits `OutputStream`) wrap an OS file descriptor for streaming I/O:

- **`FileInputStream`**:
  - `FileInputStream.open(path: string, nonBlocking: bool = true, mode: i32 = 0o666): !FileInputStream`
  - `read(buf: ^void, size: u64): u64?` — single POSIX `read` (`0` on EOF, `null` on error)
  - `seek(off: u64, whence: Seek = Seek.Set): u64?`
  - `readAsync(timeout: u64 = 0): !String` — reads until EOF, yielding on `EAGAIN` (`timeout` in ms, `0` = no timeout)
  - `readAsync(os: &OutputStream, timeout: u64 = 0): !void` — streams into `os` until EOF
  - `readToBufferAsync(buf: ^void, size: u64, timeout: u64 = 0): !u64`
  - `readAll(): !String` / `readAll(os: &OutputStream): !void` — synchronous reads for blocking descriptors
- **`FileOutputStream`**:
  - `FileOutputStream.open(path: string, nonBlocking: bool = true, flags: i32 = O_WRONLY!|O_CREAT!|O_APPEND!, mode: i32 = 0o666): !FileOutputStream`
  - `append(data: ^const void, size: u64): u64?` / `write(buf: ^const void, size: u64): u64?`
  - `writeAsync(buf: ^const void, size: u64, timeout: u64 = 0): !u64` — writes all bytes, yielding on `EAGAIN`
  - `seek(off: u64, whence: Seek = Seek.Set): u64?`

```cxy
import { FileOutputStream, FileInputStream } from "stdlib/os.cxy"

func main(): !void {
    {
        var out = FileOutputStream.open("/tmp/cxy-stream.txt", flags: O_WRONLY!|O_CREAT!|O_TRUNC!)
        var msg = "Hello, streams!\n"
        var _ = out.writeAsync(msg !: ^const void, strlen(msg))
    }

    var inp = FileInputStream.open("/tmp/cxy-stream.txt")
    println(inp.readAsync())
}
```

---

## Child Processes

All process-spawning functions isolate the child in its own process group (`pgid == pid`) and close inherited parent descriptors `>= 3` before `exec`.

When running foreground shell commands or scripts via `execute` / `sh!`, `stdlib/os.cxy` also intercepts `SIGINT`, `SIGTERM`, and `SIGHUP` while waiting and forwards them to the child's entire process group (`kill(-pid, sig)`). After the direct child exits due to a forwarded or terminating signal, it waits for any remaining processes in the group to exit (escalating to `SIGKILL` after 2 seconds) and restores the parent's original signal handlers so Ctrl-C / termination never leaves orphaned background grandchildren behind.

### Spawning Functions

| Function | Signature | Description |
|---|---|---|
| `capture` | `func capture(cmd: string, ...args: auto): !Process` | Spawns `cmd` with variadic string arguments and an optional final env override (anonymous struct like `{ LANG: "C" }` or `[(string, string)]`), returning a piped `Process`. |
| `shell` | `func shell(cmd: string, ...args: string): !Process` | Spawns `sh -c` with `cmd` (and optional extra arguments / final env override), returning a piped `Process`. |
| `spawn` / `execvpe` | `func spawn(cmd: string, argv: [string], env: [(string, string)] = []): !Process` | Spawns `cmd` with explicit null-terminated `argv` (where `argv.[0] == cmd`) and optional `env` overrides. |
| `execvp` | `func execvp(cmd: string, argv: [string]): !Process` | Same as `execvpe` using the inherited environment. |
| `execlp` | `func execlp(cmd: string, ...args: string): !Process` | Spawns `cmd` with variadic string arguments (auto-fills `argv.[0]` and trailing `null`). |
| `execlpe` | `func execlpe(cmd: string, env: [(string, string)], ...args: string): !Process` | Same as `execlp` with explicit `env` overrides. |
| `execute` | `func execute[T](cmd: string, env: T): !i32` | Runs `cmd` via `sh -c` inheriting parent stdio, blocks until exit, and returns the exit code (`-1` if killed by a signal). `env` is a struct of `string` fields or `[(string, string)]`. |
| `sh!` | `macro sh(cmd, ...env)` | Convenience macro expanding to `execute(cmd, env)` (with `env` defaulting to `{}`). |

### `Process` Methods

`Process` is non-copyable (`@nocopy`). Its `deinit` closes unborrowed pipe descriptors, but does **not** wait for or kill the child — always call `wait()` or `waitAsync()` to reap the child process.

| Method | Signature | Description |
|---|---|---|
| `stdout()` | `func stdout(): &FileInputStream` | Lazily wraps the child's stdout pipe in a non-blocking `FileInputStream`. |
| `stderr()` | `func stderr(): &FileInputStream` | Lazily wraps the child's stderr pipe in a non-blocking `FileInputStream`. |
| `stdin()` | `func stdin(): &FileOutputStream` | Lazily wraps the child's stdin pipe in a non-blocking `FileOutputStream`. |
| `wait()` | `func wait(): !i32` | Blocks the OS thread until the child exits; returns exit code (`0..255`) or `-1` if killed by a signal. |
| `waitAsync()` | `func waitAsync(): !i32` | Waits without blocking other coroutines; returns exit code (`0..255`) or `-1` if killed by a signal. |
| `isExited()` | `const func isExited(): bool` | Non-blocking `waitpid(WNOHANG)` check (note: reaps the child if already exited). |
| `pid()` / `pgid()` | `const func pid(): Pid` / `const func pgid(): Pid` | Returns the child's PID and process group ID. |
| `kill(sig, group)` | `func kill(sig: i32 = SIGTERM!, group: bool = false): !void` | Sends `sig` to the child (or its entire process group when `group: true`). |
| `killpg(sig)` | `func killpg(sig: i32 = SIGTERM!): !void` | Sends `sig` to the child's entire process group (`-pid`). |
| `Process.spawn` | `func spawn(cmd: string, argv: [string], env: [(string, string)] = []): !Process` | Static alias for `execvpe`. |

### Piping Input and Waiting Asynchronously

```cxy
import { execvp } from "stdlib/os.cxy"

func main(): !void {
    var proc = execvp("cat", ["cat", null])
    var sin = proc.stdin()
    var msg = "hello via stdin\n"
    var _ = sin.writeAsync(msg !: ^const void, strlen(msg))

    // Read available output or terminate interactive child
    proc.kill()
    var code = proc.waitAsync()
    println("cat exited with: ", code)
}
```

---

## Signal Handling (`waitSignal`)

`waitSignal` suspends the calling coroutine until one of the specified signals arrives, without blocking other coroutines on the event loop:

```cxy
import { waitSignal } from "stdlib/os.cxy"

func main(): !void {
    println("Waiting for SIGINT or SIGTERM...")
    var sig = waitSignal([SIGINT!, SIGTERM!])
    println("Received signal ", sig, ", shutting down gracefully.")
}
```

---

## Exceptions

- **`IOError`** — Raised on file, pipe, signal, or child-process I/O failures.
- **`OSError`** — Raised on environment variable (`getenv`, `setenv`, `unsetenv`) or `readPrompt` failures.
