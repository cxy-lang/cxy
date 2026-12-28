# Cxy

**Cxy** is a statically typed systems programming language and self-hosted compiler built for native performance, deterministic memory safety, ergonomic syntax, and an all-in-one toolchain.

`cxy` compiles straight to native machine code via C with zero garbage-collector pauses, and ships compiler, package manager, formatter, linter, test runner, LSP server, and AI code-intelligence tools in a single executable.

---

## Highlights

- **Native performance, direct C interop** — Value types (`struct`, tuples, arrays, slices, primitives) live inline with zero allocation overhead; import C headers directly (`import "sqlite3.h" as sqlite`) with no hand-written bindings.
- **Deterministic memory safety** — RAII for structs, reference counting for classes, explicit moves (`&&`) and borrows (`&` / `&const`), `@scoped` non-escaping borrow types, `@weak` compile-time cycle enforcement, always-on borrow/lifetime analysis, `defer` / `defer!` cleanup, and an async-signal-safe crash handler with Cxy stack traces and memory introspection.
- **Modern, ergonomic syntax** — Optional truthiness & chaining (`if var`, `?.`, `?.[i]`, `&.`, `??`, `??=`, `?? return`), payload `enum` ADTs, expression `if` / `switch` / `match` with implicit tail values, `in` / `!in` membership, `@property` getters/setters, scoped `extend` methods, raw & dedented multiline strings (`r"..."`, `"""..."""`, `f"""..."""`), and typed exceptions (`!T`, `raise`, `catch match`).
- **Zero-overhead compile-time metaprogramming** — `#if`, `#for`, `@comptime func`, type reflection, generic contracts, and direct AST/CST compiler plugins (`import plugin`) with ABI v4 source-origin mapping.
- **Concurrency & parallelism** — Stackful coroutines (`@task`, `@async`, `Channel`, non-blocking I/O), coroutine-aware OS thread pools (`launch`, `ThreadPool`, `SharedChannel`), `@parallel for` loops, and portable SIMD (`Simd[T, N]`, `f16` / `bf16`).
- **Batteries-included standard library** — Collections, HTTP server/client/SSE/WebSocket, TLS, compression (`gzip`/`deflate`/`zlib`/`tar.gz`/`zip`), JSON, YAML, NDJSON streaming, SQLite, Redis, Regex, Aho-Corasick, CLI args + shell completion, and pluggable test reporters.

---

## Quick Example

```cxy
exception ParseError(msg: String) => msg.str()

enum Event {
    Ping,
    Metric(name: String, value: f64),
    Alert(code: i32, msg: String),
}

func parseEvent(line: strview): !Event {
    if line == "ping".s { return .Ping }
    if line.startswith("alert:".s) {
        var msg = line.substr(6).trim()
        if msg.empty() { raise ParseError("alert message cannot be empty".S) }
        return Event.Alert(500, String(msg))
    }
    raise ParseError(f"unknown event: {line}")
}

func formatEvent(ev: &const Event): String => match *ev {
    .Ping => "PING".S
    .Metric(m) => f"METRIC {m.name}={m.value}"
    .Alert(a) => f"ALERT[{a.code}] {a.msg}"
}

func main() {
    var samples = ["ping".s, "alert: disk almost full".s, "bad".s]
    for raw in samples {
        var ev = parseEvent(raw) catch as ex {
            println("skipped: ", ex.what())
            continue
        }
        println(formatEvent(&ev))
    }
}

test "parseEvent parses ping and alert" {
    var ev = parseEvent("ping".s) catch { ok!(false); return }
    ok!(ev is .Ping)
}
```

---

## Installation

### Prebuilt Releases

Download a prebuilt archive for macOS (`darwin-arm64`) or Linux (`linux-musl-x86_64`, `linux-musl-arm64`, `linux-gnu-x86_64`) from [GitHub Releases](https://github.com/cxy-lang/cxy/releases), extract it, and add its `bin/` directory to `PATH`:

```bash
tar -xzf cxy-<version>-<target>.tar.gz -C ~/.cxy --strip-components=1
export PATH="$HOME/.cxy/bin:$PATH"
cxy --version
```

### Building from Source

Requires a C11 compiler (`clang` or `gcc`), `git`, and a checkout of [`cxy-lang/cxy-core`](https://github.com/cxy-lang/cxy-core) alongside this repo (`../cxy-core`).

If you already have `cxy` installed:

```bash
./tools/install.sh            # builds & installs cxy, cxy-lsp, stdlib, runtime, and standard plugins into ~/.cxy
```

From a clean machine with no existing `cxy` binary (C-seed bootstrap):

```bash
./tools/bootstrap.sh          # compiles the release C seed, then self-hosts cxy
```

---

## CLI Toolchain

| Command | Description |
| --- | --- |
| `cxy run file.cxy` | Compile and run a file in one step |
| `cxy build file.cxy -o app` | Compile to a native binary (auto-shards large builds in parallel; tune with `CXY_C_SHARDS`) |
| `cxy test file.cxy` | Run inline `test "..."` blocks (`--reporter=default\|tap\|ndjson\|json\|junit`) |
| `cxy package <cmd>` | Manage `Cxyfile.yaml` & `Cxyfile.lock` (`install`, `update`, `build`, `run`, `test`, `publish --bump`, `add`, `remove`) |
| `cxy lint [paths]` | Structural CST & type-aware linter with `--preset recommended\|sugar\|strict` and safe `--fix` |
| `cxy fmt [paths]` | Lossless Wadler-Lindig source formatter (`--check`, `--diff`, `--stdin`) |
| `cxy ide` / `cxy-lsp` | Language Server Protocol server (diagnostics, hover, completion, go-to-def, references, rename, highlights) |
| `cxy ai <cmd>` | Code-intelligence CLI (`guide`, `explain <CODE>`, `check`, `inspect`, `lookup`, `scan`) |

---

## Documentation

- **The Cxy Book & Standard Library Reference:** [docs/SUMMARY.md](docs/SUMMARY.md) (build locally with `mdbook build docs`)
- **Language & Sugar Guide:** [docs/book/syntax-and-sugar.md](docs/book/syntax-and-sugar.md)
- **Memory & Ownership Model:** [docs/book/memory.md](docs/book/memory.md)
- **Linter & Formatter:** [docs/book/lint-and-fmt.md](docs/book/lint-and-fmt.md)
- **Packages & Plugins:** [docs/book/packages.md](docs/book/packages.md) · [docs/book/plugins.md](docs/book/plugins.md)
- **Compiler Architecture & Internals:** [docs/internals/design.md](docs/internals/design.md)
- **Offline Quick Reference:** run `cxy ai guide` or `cxy ai explain E0712`

---

## Development & Testing

```bash
cxy package run build-cxy     # build .cxy/build/cxy
cxy package run snap-test     # run the 261-test compiler snapshot suite
cxy test src/lint/lint.spec.cxy
./tools/ci-test.sh            # run the full compiler & stdlib test suite
```

## License

MIT — see [LICENSE](LICENSE).
