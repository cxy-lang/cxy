# Installing and Running Cxy

This chapter walks you through verifying your `cxy` installation, running your
first program, compiling optimized native binaries, type-checking without
compiling, writing unit tests, and scaffolding a new package.

## Checking Your Installation

Verify that `cxy` is on your `PATH` and inspect the available commands:

```bash
cxy --help
```

`cxy` locates its standard library automatically relative to the executable,
from `CXY_STDLIB_DIR`, from `CXY_ROOT/lib/cxy/std`, or from
`~/.cxy/lib/cxy/std`. If you installed the standard library in a custom
location, pass `-s /path/to/std` or export `CXY_STDLIB_DIR`.

## Hello, World!

Create a file named `hello.cxy`:

```cxy
func main() {
    println("Hello, World!")
}
```

### Run directly with `cxy run`

For quick iteration, `cxy run` compiles the file to a temporary binary,
executes it, and cleans up afterwards:

```bash
cxy run hello.cxy
```

```text
Hello, World!
```

`cxy run` accepts all global compiler flags — for example, you can pass
`-D GREETING` or `-O 2` before or after the subcommand.

### Build a native binary with `cxy build`

To produce a standalone executable, use `cxy build`:

```bash
cxy build hello.cxy -o hello
./hello
```

Without `-o`, `cxy build` writes the executable to `app` in the current
directory (or inside `--build-dir` if specified).

#### Common `cxy build` flags

| Flag | Default | Description |
| --- | --- | --- |
| `-o`, `--output <path>` | `app` | Output binary path |
| `--build-dir <dir>` | *(current dir)* | Directory for build outputs and intermediate files |
| `-O`, `--optimization <lvl>` | `d` | Optimization level: `0`, `d` (debug), `1`, `2`, `3`, or `s` (size) |
| `-g`, `--debug` | `false` | Emit debug symbols for debuggers and stack traces |
| `-D`, `--define <NAME[=VAL]>` | — | Define a compile-time flag (repeatable, e.g. `-D DISABLE_ASSERT`) |
| `--target-cpu <cpu>` | *(default)* | Target CPU architecture (e.g. `native`, `apple-m4`) |
| `--memory-trace` | `false` | Enable runtime memory/leak tracing (implies `-g`, defines `TRACE_MEMORY`) |
| `--plugin` | `false` | Compile as a dynamic compiler plugin shared library |
| `--plugins-dir <dir>` | `./plugins` | Directory where compiler plugins are loaded from |
| `--plugin-alias <a=b>` | — | Redirect a plugin name (repeatable; also via `CXY_PLUGIN_ALIASES`) |
| `-s`, `--stdlib <dir>` | *(auto)* | Root directory of the Cxy standard library (also `CXY_STDLIB_DIR`) |
| `--deps-dir <dir>` | `.cxy/packages` | Directory containing installed package dependencies |

Release build example with native CPU tuning:

```bash
cxy build hello.cxy -o hello -O 3 --target-cpu native
```

#### Diagnostics, runtime, and C interop flags

All compiler subcommands (`build`, `run`, `test`, `check-types`) also accept
these global flags:

- **Warnings & errors:** `--warnings <spec>` (e.g. `'~Warn1|Warn2'` or
  `'None'`), `--no-warnings`, `--warnings-all`, `--warning-as-error <spec>`,
  `--max-errors <N>` (default `10`).
- **Output control:** `--no-color` (also via `NO_COLOR`), `--no-progress`,
  `--dump-stats <NONE|SUMMARY|FULL>`. Set `CXY_AI=1` for compact, plain-text
  diagnostics suited for scripts and AI tools.
- **Runtime options:** `--shared-rt` (link against shared `libcxy-rt`),
  `--without-mm` (omit the reference-counting memory manager), `--no-pie`.
- **C interop (repeatable):** `--c-header-dir <dir>`, `--c-lib-dir <dir>`,
  `--c-lib <name>`, `--c-define <MACRO[=VAL]>`, `--cflags <flag>`.

#### Sharded parallel C builds

For larger programs, `cxy build` automatically splits generated C code into
multiple translation units and compiles them in parallel with per-shard `.o`
caching under `<out>.shards/` so unchanged shards are skipped on rebuild:

- **Automatic threshold:** programs with **400 or more reachable functions**
  auto-shard into 8 parallel C shards; smaller programs compile as a single unit.
- **Manual override:** set `CXY_C_SHARDS=<N>` (`1`..`64`) to force a specific
  shard count (use `CXY_C_SHARDS=1` to disable sharding).

```bash
CXY_C_SHARDS=8 cxy build app.cxy -o app
```

## Fast Type-Checking (`cxy check-types`)

When you want fast feedback on types and syntax across one or more files
without compiling and linking a binary, run `cxy check-types`:

```bash
cxy check-types hello.cxy
cxy check-types src/parser.cxy src/eval.cxy
```

```text
check-types: 2 files, 2 clean, 0 errors
```

`cxy check-types` exits with `0` when all files pass and `1` if any errors are
reported. You can also validate syntax alone with `cxy check-parse <files...>`
or lexing with `cxy check-lex <files...>`.

## Writing and Running Unit Tests

Cxy has unit tests built straight into the language. Add `test "..."` blocks to
any source file (or dedicated `*.spec.cxy` files) and check expectations with
the `ok!` assertion macro:

```cxy
pub func clamp(x: i32, lo: i32, hi: i32): i32 {
    if x < lo { return lo }
    if x > hi { return hi }
    return x
}

test "clamp keeps values inside bounds" {
    ok!(clamp(5, 0, 10) == 5)
    ok!(clamp(-3, 0, 10) == 0)
    ok!(clamp(42, 0, 10) == 10)
}
```

Run tests in one or more files with `cxy test`:

```bash
cxy test math.cxy
cxy test -j 0 src/math.cxy src/parser.cxy
```

#### `cxy test` flags

| Flag | Default | Description |
| --- | --- | --- |
| `-j`, `--parallel <N>` | `1` | Run multiple test files in parallel (`0` uses half of available CPU cores, which is also the cap) |
| `--reporter <name>` | `default` | Test output reporter: `default`, `tap` (live), `ndjson` (live), `json`, or `junit` |
| `--runner <module>` | `stdlib/test-runner.cxy` | Custom test runner Cxy module exporting `pub func runTests` (can extend `BaseTestReporter` from `stdlib/test-runner.cxy`) |
| `--build-dir <dir>` | `/tmp` | Directory for temporary test binaries |
| `--keep` | `false` | Keep the compiled test binary and generated C file after running |

Inside a package with a `Cxyfile.yaml`, `cxy package test` discovers all tests
automatically and adds project-level options such as `--filter <substring>`,
`--rerun-failed`, `--affected`, `--since <git-ref>`, `--list`, `--reporter`,
and `--runner`:

```bash
cxy package test                        # run all discovered tests
cxy package test --filter parser -j 0   # run matching test files in parallel
cxy package test --reporter=junit       # emit JUnit XML for CI
cxy package test --rerun-failed         # re-run only tests that failed last time
```

## Creating Your First Project

For anything beyond a single script, create a structured package with
`cxy package create`:

```bash
cxy package create --bin greeter -d greeter
cd greeter
```

Common `cxy package create` flags:

| Flag | Default | Description |
| --- | --- | --- |
| `--bin` | `false` | Create an executable binary package instead of a library |
| `-n`, `--name <name>` | *(positional or dir)* | Package name |
| `-d`, `--dir <dir>` | `.` | Target directory |
| `-a`, `--author <name>` | — | Author metadata |
| `--description <text>` | — | Short package description |
| `-l`, `--license <spdx>` | `MIT` | License identifier |
| `--version <semver>` | `0.1.0` | Initial semantic version |

This generates a `Cxyfile.yaml` manifest and starter source files. From inside
the project directory you can build, test, format, and lint with:

```bash
cxy package build              # debug build
cxy package build --release    # optimized (-O 3) release build
cxy package test               # run project test suite
cxy fmt src/                   # format source files in place
cxy lint src/                  # check for common bugs and style issues
```

## Next Steps

- Learn how `Cxyfile.yaml`, dependencies, build targets, and scripts work in
  [Packages & Workspaces](./packages.md).
- Take a tour of idiomatic Cxy syntax in
  [Syntax & Ergonomics](./syntax-and-sugar.md).
- Understand ownership, moves, borrows, and destructors in
  [Memory Management & Ownership](./memory.md).
