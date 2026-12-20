# Installing `cxy-cxy` & Migrating Off Stage 0

This document describes how `cxy-cxy` becomes self-contained (owning `stdlib/` and `runtime/` directly), how it installs into a prefix matching Stage 0's `~/.cxy` layout, and how to run `cxy-cxy` side-by-side with Stage 0 during a gradual package-by-package migration.

---

## 1. Goals

1. **Decouple `cxy-cxy` from `../cxy`**: Copy `stdlib/` and the runtime files (`builtins.cxy`, `prologue.h`, `mm.h`, `mm_trace.h`, `epilogue.h`) into `cxy-cxy` so building, testing, packaging, and installing never require a sibling Stage 0 checkout.
2. **Drop-in Stage 0 install layout**: Installing into `~/.cxy` (the default prefix) produces the same `bin/`, `lib/`, `lib/cxy/std/stdlib/`, `lib/cxy/plugins/` structure that existing tools, scripts, and editors expect, plus `bin/cxy-lsp`, `lib/libcxy-rt*`, and `share/cxy/cxy_lldb.py`.
3. **Safe side-by-side coexistence during slow migration**: Installing into a separate prefix (e.g. `--prefix ~/.cxy2`) works with **zero environment variables** and **zero interference** with Stage 0 in `~/.cxy`, because `cxy-cxy` resolves its stdlib, plugins, and runtime libraries relative to its own executable path first.
4. **Atomic, smoke-tested installs**: Never clobber a working `$PREFIX/bin/cxy` with a broken build. Stage everything into a temporary directory, run a compile+run smoke test (including a plugin and `cxy-lsp`), then swap into `$PREFIX` (keeping a rollback backup).

---

## 2. Repository Layout Changes

### 2.1 Copy `stdlib/` into `cxy-cxy/stdlib/`

Copy from `../cxy/src/cxy/stdlib/` to `stdlib/`:

| Included | Purpose |
|---|---|
| `stdlib/*.cxy`, `stdlib/yaml/*.cxy` | Standard library modules and specs |
| `stdlib/native/**` | C sources/headers compiled on demand (`evloop/ae.c`, `nos.c`, `sysinfo.c`, `regex/compiler.c`, `coro/`, `dns/`, `http/`, `thread/`, `memtrace.c`) |
| `stdlib/trace/{coro.c,mem.c,trace_json.h}` | Sources for building `libcxy-trace.a` |

**Excluded**: `stdlib/plugins/{jsonrpc.c,regex.c}` — those are Stage 0 C-ABI plugins. `cxy-cxy` already owns pure-Cxy replacements in `plugins/jsonrpc.cxy` and `plugins/regex.cxy` (which still compile `stdlib/native/regex/compiler.c`).

> `Cxyfile.yaml` only discovers unit tests under `src/**/*.cxy`, so copying `stdlib/*.spec.cxy` will not slow down `cxy-cxy`'s unit test suite. We can add a `stdlib-test` script in `Cxyfile.yaml` to run `stdlib/**/*.spec.cxy` explicitly.

### 2.2 Copy `runtime/` into `cxy-cxy/src/runtime/`

Copy from `../cxy/src/cxy/runtime/` into `src/runtime/` (alongside the existing `cxy_rt.c`, `cxy_rt.h`, `embedded.cxy`):

```
src/runtime/
├── builtins.cxy
├── cxy_rt.c
├── cxy_rt.h
├── embedded.cxy
├── epilogue.h
├── mm.h
├── mm_trace.h
└── prologue.h
```

### 2.3 Update Internal References to `../cxy`

| File | Current | New |
|---|---|---|
| `Cxyfile.yaml` (`gen-runtime`) | `../cxy/src/cxy/runtime` | `src/runtime` |
| `Cxyfile.yaml` (`build-rt`) | reads `libcxy-trace.a` from `~/.cxy/lib` | builds `libcxy-trace.a` from `stdlib/trace/{coro,mem}.c` into `${BUILD_DIR}/libcxy-trace.a` |
| `tools/gen-runtime.cxy` | default `"../cxy/src/cxy/runtime"` | default `"src/runtime"` |
| `tools/bootstrap.sh` | `$STAGE0_ABS/src/cxy/{runtime,stdlib}` | `src/runtime` and `.` (repo root containing `stdlib/`) |
| `tools/package-release.sh` | `$STAGE0_ABS/src/cxy/stdlib` | `.` (repo root containing `stdlib/`) |
| `tools/ci-test.sh` | `STAGE0_DIR=../cxy` for stdlib | local `stdlib/` |
| `src/ir/lower.spec.cxy`, `src/sema/{scope,resolve,bodies.spec}.cxy`, `src/cimport/{parser.spec,cimport.spec}.cxy` | `"../cxy/src/cxy"` | `"."` (repo root containing `stdlib/`) |

> `tools/diff-test.cxy` intentionally keeps `--cxy-root ../cxy` because its purpose is comparing `cxy-cxy` output against Stage 0 tests/examples.

---

## 3. Installed Prefix Layout

Default prefix: `${CXY_INSTALL_PREFIX:-${HOME}/.cxy}` (overridable via `--prefix <dir>`).

```
$PREFIX/
├── bin/
│   ├── cxy                       # Self-hosted compiler (-O 2 --shared-rt)
│   ├── cxy-lsp                   # Language server (-O 2 --shared-rt)
│   └── cxy.prev                  # Previous bin/cxy backup (if overwritten, unless --no-backup)
├── lib/
│   ├── libcxy-rt.dylib           # Shared runtime (libcxy-rt.so on Linux)
│   ├── libcxy-rt-trace.dylib     # Shared memory-traced runtime (.so on Linux)
│   ├── libcxy-trace.a            # Static memory/coro trace archive (from stdlib/trace/)
│   └── cxy/
│       ├── std/
│       │   └── stdlib/           # Full stdlib tree (modules + native/ + trace/ + yaml/)
│       └── plugins/
│           ├── regex             # Built with `cxy build --plugin plugins/regex.cxy`
│           └── jsonrpc           # Built with `cxy build --plugin plugins/jsonrpc.cxy`
├── share/
│   └── cxy/
│       └── cxy_lldb.py           # LLDB pretty-printer helper
├── LICENSE
└── README.md
```

### Differences vs. Stage 0 `~/.cxy`

| Item | Stage 0 | `cxy-cxy` | Notes |
|---|---|---|---|
| `bin/cxy` | C++ binary (~57 MB) | Self-hosted binary (~8 MB) | Drop-in CLI |
| `bin/cxy-lsp` | — | Self-hosted LSP binary | Used by `zed-cxy-extension` |
| `lib/libcxy-rt*` | — | Shared runtime + traced runtime | Loaded via `@executable_path/../lib` / `$ORIGIN/../lib` |
| `lib/libcxy-trace.a` | Built by CMake | Built by `cc` + `ar` from `stdlib/trace/` | Used by `--memory-trace` and `libcxy-rt-trace` |
| `lib/libcxy-plugin.a` + `include/cxy/*.h` | Stage 0 C plugin SDK | **Not installed** | `cxy-cxy` plugins are written in Cxy and built with `cxy build --plugin` |
| `lib/cxy/plugins/{regex,jsonrpc}` | Stage 0 C ABI | `cxy-cxy` plugin2 ABI | **Incompatible ABIs** — see §4 & §6 |
| `lib/cxy/std/stdlib/` | Copied stdlib | Copied stdlib | Same import path (`"stdlib/..."`) |

---

## 4. Executable-Relative Path Discovery

### Why this matters

Stage 0 and `cxy-cxy` have **incompatible plugin ABIs** in `lib/cxy/plugins/`. During a slow migration, installing `cxy-cxy` to a separate prefix (e.g. `~/.cxy2`) must never accidentally pick up Stage 0's plugins or stdlib from `~/.cxy`.

`src/codegen/c.cxy` already embeds `-Wl,-rpath,@executable_path/../lib` (macOS) / `-Wl,-rpath,$ORIGIN/../lib` (Linux) for `--shared-rt`, and `src/plugin/dl_shim.c` already checks `<exe_dir>/../lib/libcxy-rt.*`. We extend the same exe-relative lookup to the compiler driver so any installed prefix is 100% self-contained without setting `CXY_ROOT`.

### Lookup Precedence

Let `<exe_dir>` be the directory containing the running `cxy` binary (resolved via `_NSGetExecutablePath` + `realpath` on macOS, `/proc/self/exe` + `realpath` on Linux — following symlinks so a symlink like `~/.local/bin/cxy2 -> ~/.cxy2/bin/cxy` still resolves `<exe_dir>` to `~/.cxy2/bin`!).

1. **Stdlib (`resolveStdlibDir` in `src/driver/options.cxy`)**:
   1. `--stdlib <dir>` CLI flag
   2. `$CXY_STDLIB_DIR`
   3. `$CXY_ROOT/lib/cxy/std`
   4. **`<exe_dir>/../lib/cxy/std`** (if `<exe_dir>/../lib/cxy/std/stdlib` exists) ← *new*
   5. **`<exe_dir>/../..`** (if `<exe_dir>/../../stdlib/vector.cxy` exists — handles dev build `.cxy/build/cxy` inside repo!) ← *new*
   6. `$HOME/.cxy/lib/cxy/std`

2. **Built-in Plugins (`PluginHost.configureDefaults` in `src/plugin/host.cxy`)**:
   1. `--plugins-dir <dir>` CLI flag
   2. `$CXY_PLUGINS_DIR`
   3. `.cxy/build/plugins` and `./plugins` (project-local plugins)
   4. `<stdlib_dir>/../plugins`
   5. **`<exe_dir>/../lib/cxy/plugins`** (if directory exists) ← *new*
   6. `$CXY_ROOT/lib/cxy/plugins`
   7. `$HOME/.cxy/lib/cxy/plugins`

3. **Shared Runtime (`resolveSharedRtLibDir`) & Trace Archive (`resolveMemoryTraceLibDir`)**:
   1. `$CXY_RT_LIB_DIR` / `$CXY_MEMORY_TRACE_LIB_DIR`
   2. `hintDir` / `.cxy/build`
   3. `$CXY_ROOT/lib`
   4. **`<exe_dir>/../lib`** (if target lib exists) ← *new*
   5. `$HOME/.cxy/lib`

> **Result**: If `~/.cxy2/bin/cxy` is invoked (directly or via a symlink on `PATH`), it finds `~/.cxy2/lib/cxy/std`, `~/.cxy2/lib/cxy/plugins`, `~/.cxy2/lib/libcxy-rt.dylib`, and `~/.cxy2/lib/libcxy-trace.a` automatically — with zero env vars and zero leakage from `~/.cxy`.

---

## 5. `tools/install.sh` Design

### Usage & Flags

```bash
./tools/install.sh [options]
```

| Flag | Default | Description |
|---|---|---|
| `--prefix <dir>` | `${CXY_INSTALL_PREFIX:-$HOME/.cxy}` | Target install prefix |
| `--compiler <path>` | `.cxy/build/cxy` (or `cxy` on `PATH`) | Bootstrap compiler used to build the installed artifacts |
| `--stage2` | off | Run a full self-hosted stage2 → stage3 build before installing (slower, maximum confidence) |
| `--static-rt` | off | Link `cxy` and `cxy-lsp` without `--shared-rt` (default uses `--shared-rt -O 2`) |
| `--opt <level>` | `2` | Optimization level for installed `cxy` and `cxy-lsp` (`0`, `1`, `2`, `3`, `s`) |
| `--symlink-stdlib` | off | Symlink `$PREFIX/lib/cxy/std/stdlib` → `<repo>/stdlib` (handy for stdlib development; default copies) |
| `--no-lsp` | off | Skip building/installing `cxy-lsp` |
| `--no-backup` | off | Do not save previous `$PREFIX/bin/cxy` as `cxy.prev` |
| `--migrate-stage0` | off | If `$PREFIX` contains a Stage 0 install (`lib/libcxy-plugin.a`), move it to `~/.cxy0` and install a `$PREFIX/bin/cxy0` wrapper with `CXY_ROOT=~/.cxy0` |
| `--dry-run` | off | Print planned build & install actions without modifying `$PREFIX` |

Also exposed via `Cxyfile.yaml`:
```yaml
  install:
    dependencies: [build-cxy]
    command: ./tools/install.sh $@
```
So `cxy package run install -- --prefix ~/.cxy2` works directly.

### Build & Staging Pipeline (6 Steps)

1. **Preflight**:
   - Locate bootstrap compiler (`--compiler`, else `.cxy/build/cxy`, else `command -v cxy`).
   - Verify `stdlib/` and `src/runtime/` exist in the repo.
   - Regenerate `.cxy/build/embedded.c` if any file in `src/runtime/` or `docs/ai-guide.yaml` is newer.
   - Create isolated staging directory `TMP_DIR/stage` (cleaned up on exit).

2. **Build Runtime Libraries** (into `$STAGE/lib/`):
   - Compile `stdlib/trace/coro.c` and `stdlib/trace/mem.c` (`cc -O2 -g -fPIC -c`) and archive into `$STAGE/lib/libcxy-trace.a`.
   - Build `$STAGE/lib/libcxy-rt.{dylib,so}` from `src/runtime/cxy_rt.c` (`-Wl,-install_name,@rpath/libcxy-rt.dylib` on macOS, `-Wl,-soname,libcxy-rt.so` on Linux).
   - Build `$STAGE/lib/libcxy-rt-trace.{dylib,so}` from `src/runtime/cxy_rt.c` + `$STAGE/lib/libcxy-trace.a` (`-DENABLE_MEMORY_TRACE`).

3. **Build `cxy` & `cxy-lsp`** (into `$STAGE/bin/`):
   - Always compiles using `CXY_STDLIB_DIR="$ROOT_DIR"` and `CXY_RT_LIB_DIR="$STAGE/lib"`.
   - Default (fast, ~15 s): `"$COMPILER" build -O "$OPT" --shared-rt -o "$STAGE/bin/cxy" main.cxy`.
   - With `--stage2`: builds `$TMP_DIR/stage2` with `"$COMPILER"`, then uses `$TMP_DIR/stage2` to build `$STAGE/bin/cxy`.
   - Builds `$STAGE/bin/cxy-lsp` using the newly built `$STAGE/bin/cxy` (unless `--no-lsp`).

4. **Build Standard Plugins** (into `$STAGE/lib/cxy/plugins/`):
   - `$STAGE/bin/cxy build --plugin plugins/regex.cxy -o "$STAGE/lib/cxy/plugins/regex"`
   - `$STAGE/bin/cxy build --plugin plugins/jsonrpc.cxy -o "$STAGE/lib/cxy/plugins/jsonrpc"`
   - Strip intermediate `*.c` files from `$STAGE/bin/` and `$STAGE/lib/cxy/plugins/`.

5. **Stage `stdlib/` and Support Files**:
   - Copy `stdlib/` → `$STAGE/lib/cxy/std/stdlib/` (or create symlink if `--symlink-stdlib`).
   - Copy `tools/cxy_lldb.py` → `$STAGE/share/cxy/cxy_lldb.py`, plus `LICENSE` and `README.md`.

6. **Smoke Test Before Installing**:
   - Run with `env -u CXY_STDLIB_DIR -u CXY_PLUGINS_DIR -u CXY_RT_LIB_DIR -u CXY_ROOT` (verifying exe-relative discovery works with **no** env vars!):
     - Compile & run a small `.cxy` file importing `stdlib/regex.cxy` + `import plugin "regex"`.
     - Compile & run a small `.cxy` file with `--memory-trace` (verifies `libcxy-trace.a` + `libcxy-rt-trace`).
     - Run `$STAGE/bin/cxy-lsp --help`.
   - Only if all smoke checks pass:
     - Back up existing `$PREFIX/bin/cxy` → `$PREFIX/bin/cxy.prev` (unless `--no-backup`).
     - Replace `$PREFIX/lib/cxy/std/stdlib` cleanly (removing stale files from previous installs).
     - Copy staged `bin/`, `lib/`, `lib/cxy/plugins/`, `share/cxy/` into `$PREFIX` (using temp-file + `mv` for binaries/dylibs so running processes aren't corrupted mid-write).
   - Print installed paths, version, and `PATH` hint if `$PREFIX/bin` is not on `PATH`.

---

## 6. Migration Plan (`~/.cxy0` + `~/.cxy`)

Because `cxy-cxy` is ready to be the primary compiler, we make `~/.cxy` belong to `cxy-cxy` directly and preserve Stage 0 at `~/.cxy0` as an isolated fallback (`cxy0`) while migrating local packages:

### Step 1 — Archive Stage 0 to `~/.cxy0`

```bash
mv ~/.cxy ~/.cxy0
```

> **Important**: Stage 0 defaults to `$CXY_ROOT` or `$HOME/.cxy`, so it cannot simply be symlinked into `~/.cxy/bin/cxy0` or it would try to load `cxy-cxy`'s plugins from `~/.cxy/lib/cxy/plugins`. Instead, install a tiny wrapper script at `~/.cxy/bin/cxy0`:
> ```sh
> #!/bin/sh
> export CXY_ROOT="$HOME/.cxy0"
> exec "$HOME/.cxy0/bin/cxy" "$@"
> ```
> `tools/install.sh` automatically creates `~/.cxy/bin/cxy0` whenever `~/.cxy0/bin/cxy` exists (and refuses to overwrite an existing Stage 0 `~/.cxy` detected via `lib/libcxy-plugin.a` unless `--migrate-stage0` or `--force` is passed).

### Step 2 — Install `cxy-cxy` into `~/.cxy`

```bash
./tools/install.sh --migrate-stage0 --stage2
```

- Moves existing Stage 0 `~/.cxy` → `~/.cxy0` (if not already moved).
- Builds and smoke-tests `cxy-cxy` (stage2 → stage3 `-O 2 --shared-rt`), `cxy-lsp`, `libcxy-rt*`, `libcxy-trace.a`, and `plugins/{regex,jsonrpc}`.
- Installs cleanly into `~/.cxy` and writes the `~/.cxy/bin/cxy0` wrapper.
- Now:
  - `cxy` on `PATH` is self-hosted `cxy-cxy` (using `~/.cxy/lib/cxy/{std,plugins}`).
  - `cxy-lsp` on `PATH` is `cxy-cxy`'s LSP server.
  - `cxy0` on `PATH` is Stage 0 (fully isolated in `~/.cxy0`, including Stage 0's stdlib, plugins, and `libcxy-plugin.a`).

### Step 3 — Migrate Local Packages One by One

- Build and test each package with `cxy package build` / `cxy package test` (`cxy-cxy`).
- For plugin packages (e.g. `cxyml`), build their Cxy plugin2 entrypoint with `cxy build --plugin`.
- If any package temporarily still needs Stage 0, run `cxy0 ...` without changing env vars or `PATH`.
- Once all local packages are migrated and verified, `rm -rf ~/.cxy0 ~/.cxy/bin/cxy0` removes Stage 0 completely.

---

## 7. Implementation Checklist

- [x] Copy `../cxy/src/cxy/stdlib/` → `stdlib/` (excluding Stage 0 `stdlib/plugins/*.c`)
- [x] Copy `../cxy/src/cxy/runtime/` → `src/runtime/` (`builtins.cxy`, `prologue.h`, `mm.h`, `mm_trace.h`, `epilogue.h`)
- [x] Update `Cxyfile.yaml`, `tools/gen-runtime.cxy`, `tools/bootstrap.sh`, `tools/package-release.sh`, `tools/ci-test.sh`, and `src/**/*.spec.cxy` to use local `stdlib/` and `src/runtime/`
- [x] Add `resolveExeDir()` and exe-relative fallback to `src/driver/options.cxy` and `src/plugin/host.cxy`
- [x] Write `tools/install.sh` + add `install` script to `Cxyfile.yaml`
- [x] Test `./tools/install.sh --prefix /tmp/cxy-install-test` (including symlink test `ln -s /tmp/cxy-install-test/bin/cxy /tmp/cxy-link && /tmp/cxy-link ...` with empty `CXY_*` env)
- [x] Verify full `cxy-cxy` build, unit specs, and `snap-test` (261/261) still pass with zero `../cxy` dependency
