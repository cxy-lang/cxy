# Packages & Workspaces

Cxy ships with a built-in package manager (`cxy package`) that handles project scaffolding, dependency installation, version locking, multi-target builds, test discovery, task scripts, and native library or compiler plugin setup. Everything is driven from a single declarative manifest: `Cxyfile.yaml`.

---

## Quick Start

Create a new application or library, add a dependency, build it, and run its tests:

```bash
# Create a new executable package in a new directory
cxy package create my-app --bin --dir my-app
cd my-app

# Or create a library package in the current directory
cxy package create my-lib

# Add dependencies (from the registry, Git, or a local path)
cxy package add cxy-json --version "^1.0.0"
cxy package add github:cxy-lang/cxy-http --tag v0.4.0
cxy package add --name my-utils --path ../my-utils

# Install dependencies and run install hooks
cxy package install

# Build the default target
cxy package build

# Run tests
cxy package test

# Run a script defined in Cxyfile.yaml
cxy package run --list
```

`cxy package create` scaffolds a ready-to-use layout:

- **Library package** (default): `Cxyfile.yaml`, `index.cxy` (public exports), `src/hello.cxy` (with an inline unit test), `README.md`, `LICENSE`, and `.gitignore`.
- **Binary package** (`--bin`): `Cxyfile.yaml` (with a `builds:` target), `main.cxy`, `src/hello.cxy`, `README.md`, `LICENSE`, and `.gitignore`.

Running `cxy package install` places dependencies under `.cxy/packages/`, writes `Cxyfile.lock` for reproducible builds, and executes any `install:` hooks (such as finding system C libraries or compiling bundled compiler plugins).

---

## The `Cxyfile.yaml` Manifest

`Cxyfile.yaml` lives at the root of your package. Any `cxy package` command searches the current directory and its parent directories to find it (or you can point to one explicitly with `--cxyfile <path>`).

Here is a complete example showing the main sections:

```yaml
package:
  name: image-service
  version: 0.4.0
  description: Fast HTTP image processing service
  author: Jane Doe <jane@example.com>
  license: MIT
  repository: https://github.com/example/image-service
  homepage: https://example.com/image-service

dependencies:
  - name: cxy-core
    path: ../cxy-core
  - name: cxy-http
    repository: https://github.com/cxy-lang/cxy-http.git
    version: "^1.2.0"
  - name: cxy-gpu
    repository: https://github.com/cxy-lang/cxy-gpu.git
    tag: v0.2.0

dev-dependencies:
  - name: bench-kit
    repository: https://github.com/cxy-lang/bench-kit.git
    branch: main

builds:
  server:
    default: true
    entry: src/main.cxy
    output: image-server
    c-libs:
      - pthread
    defines:
      - ENABLE_METRICS=1
  cli:
    entry: src/cli.cxy
    output: image-cli
    flags:
      - "-O2"

install:
  - name: openssl
    required: true
    script: |
      cxy package find-system openssl --include-dir --lib-dir --lib

scripts:
  env:
    DIST_DIR: "{{SOURCE_DIR}}/dist"
  build-all:
    inputs:
      - "src/**/*.cxy"
    outputs:
      - "{{BUILD_DIR}}/image-server"
    command: cxy package build --all
  release:
    depends: [build-all]
    command: |
      mkdir -p {{DIST_DIR}}
      cp {{BUILD_DIR}}/image-server {{DIST_DIR}}/

tests:
  - file: "src/**/*.cxy"
  - file: "tests/*.cxy"
    args:
      - "-D__CXY_THREADS_ENABLED__"
```

### `package:` Metadata

Identifies your package and provides metadata used for builds and publishing:

| Field | Required | Description |
| --- | --- | --- |
| `name` | Yes | Package identifier used in `@name` imports and registry lookups |
| `version` | Yes | Semantic version (e.g. `0.1.0`, `2.3.1`) |
| `description` | No | Short summary of what the package does |
| `author` | For publish | Maintainer name and optional email |
| `license` | For publish | License identifier (e.g. `MIT`, `Apache-2.0`) |
| `repository` | For publish | Canonical Git repository URL |
| `homepage` | No | Project website or documentation URL |

### `dependencies:` and `dev-dependencies:`

Dependencies are split into production (`dependencies`) and development-only (`dev-dependencies`, installed only when passing `--dev` to `cxy package install`):

```yaml
dependencies:
  # Git repository with a semver constraint
  - name: json-parser
    repository: https://github.com/cxy-lang/json.git
    version: "^1.2.0"

  # Pinned to a specific Git tag
  - name: crypto
    repository: https://github.com/cxy-lang/crypto.git
    tag: v2.0.5

  # Tracking a Git branch during development
  - name: experimental-net
    repository: https://github.com/cxy-lang/net.git
    branch: dev

  # Local workspace / sibling repository dependency
  - name: cxy-core
    path: ../cxy-core

dev-dependencies:
  - name: fuzz-helpers
    repository: https://github.com/cxy-lang/fuzz-helpers.git
    version: "~0.5.0"
```

**Version constraints** follow Semantic Versioning:

| Constraint | Meaning |
| --- | --- |
| `*` | Any version |
| `1.2.3` | Exact version `1.2.3` |
| `^1.2.3` | Compatible updates: `>=1.2.3` and `<2.0.0` (does not change the leftmost non-zero digit) |
| `~1.2.3` | Patch-level updates only: `>=1.2.3` and `<1.3.0` |
| `>=1.2.3` | Minimum version |

**Local `path:` dependencies** are symlinked directly into `.cxy/packages/<name>` during `cxy package install`. Edits in the local dependency take effect immediately without reinstalling, making multi-package workspaces and monorepos seamless.

When adding dependencies from the CLI, `cxy package add` accepts bare registry package names, full Git URLs, or host shorthands (`github:owner/repo`, `gitlab:owner/repo`, `bitbucket:owner/repo`):

```bash
cxy package add cxy-json --version "^1.0.0"
cxy package add github:cxy-lang/cxy-http --tag v0.4.0
cxy package add --name cxy-core --path ../cxy-core
cxy package add github:cxy-lang/test-utils --dev
```

### `build:` and `builds:`

Use `build:` for a single executable or `builds:` for multiple named targets.

**Single target:**

```yaml
build:
  entry: src/main.cxy
  output: my-app
```

**Multiple targets:**

```yaml
builds:
  app:
    default: true
    entry: main.cxy
    output: my-tool
  worker:
    entry: tools/worker.cxy
    output: my-worker
    c-libs:
      - pthread
      - m
    defines:
      - WORKER_MODE=1
    flags:
      - "-O2"
```

When you run `cxy package build` without a target name, Cxy chooses the target marked `default: true`. If none is marked, it prefers a target named `app`, then `default`, and otherwise falls back to the first target. (Any entry whose name starts with `_` is ignored, which is useful for YAML anchor templates.)

If no `entry:` is given, `cxy package build` looks for `app.cxy`, `lib.cxy`, `src/main.cxy`, or `src/lib.cxy` in order.

**Supported build fields:**

| Field | Description |
| --- | --- |
| `entry` | Entry-point `.cxy` source file |
| `output` | Output binary filename (placed in the build directory, `.cxy/build` by default) |
| `default` | Set to `true` to mark the default target under `builds:` |
| `c-libs` | List of C libraries to link (e.g. `pthread`, `ssl`, `z`) |
| `c-lib-dirs` | Additional C library search directories |
| `c-header-dirs` | Additional C header include directories |
| `c-defines` | C preprocessor definitions passed to the C compiler and C importer |
| `c-flags` | Extra flags passed directly to the C compiler |
| `defines` | Cxy compile-time definitions (`#if (defined NAME)`) |
| `flags` | Additional Cxy compiler flags (e.g. `-g`, `-O3`, `--shared-rt`) |
| `plugins-dir` | Custom directory containing compiler plugins (defaults to `<build-dir>/plugins`) |
| `stdlib` | Custom standard library root path |
| `target-cpu` | Target CPU architecture for optimization (e.g. `native`) |

Build a specific target, list all targets, or build everything at once:

```bash
cxy package build --list
cxy package build worker
cxy package build --all --release
cxy package build app --debug --clean
```

You can also forward extra compiler flags after `--`:

```bash
cxy package build app -- -DEXTRA_LOGGING=1
```

### `tests:`

Declare which files contain tests using explicit paths or glob patterns (including `**` for recursive directory matching):

```yaml
tests:
  - file: "src/**/*.cxy"
  - file: "tests/*.cxy"
    args:
      - "-D__CXY_THREADS_ENABLED__"
```

Each entry may attach `args:` containing extra compiler flags applied to the matching test files.

`cxy package test` supports fast, selective test runs out of the box:

```bash
# Run all tests from Cxyfile.yaml
cxy package test

# Run tests in parallel across 4 workers (-j 0 uses half of available CPU cores)
cxy package test -j 4

# Run only tests whose path contains a substring
cxy package test --filter parser

# Run specific test files or globs directly
cxy package test tests/http_test.cxy

# Re-run only the test files that failed last time
cxy package test --rerun-failed

# Run only tests impacted by local edits (uses dependency graph + content hash cache)
cxy package test --affected

# Run only tests impacted since a Git ref (implies --affected)
cxy package test --since main

# Preview which tests would run without executing them
cxy package test --affected --list

# Emit structured test reports (default | tap | ndjson | json | junit)
cxy package test --reporter=junit
cxy package test --reporter=tap

# Run tests with a custom runner module (exporting `pub func runTests`)
cxy package test --runner=tests/custom_runner.cxy
```

### `scripts:`

Define repeatable project commands with dependency ordering, shared environment variables, and incremental file caching.

**Simple commands and dependencies:**

```yaml
scripts:
  clean: rm -rf {{BUILD_DIR}}
  generate: ./tools/gen.sh {{BUILD_DIR}}/generated.cxy
  build:
    depends: [generate]
    command: cxy package build
  check:
    depends: [build]
    command: cxy package test -j 4
```

(`depends:`, `dependencies:`, and `deps:` are all accepted.) Running `cxy package run check` resolves the dependency graph topologically (`generate` -> `build` -> `check`), detects circular dependencies, and stops immediately if any step fails.

**Incremental caching with `inputs:` and `outputs:`:**

When a script declares both `inputs:` and `outputs:`, `cxy package run` compares modification timestamps before executing. If every output file exists and is newer than every file matching the input globs, the script is skipped as cached:

```yaml
scripts:
  build-gen:
    inputs:
      - tools/gen.cxy
    outputs:
      - "{{BUILD_DIR}}/gen"
    command: cxy package build gen

  codegen:
    depends: [build-gen]
    inputs:
      - "{{BUILD_DIR}}/gen"
      - "schema/**/*.yaml"
    outputs:
      - "{{BUILD_DIR}}/schema_gen.cxy"
    command: |
      ${BUILD_DIR}/gen schema ${BUILD_DIR}/schema_gen.cxy
```

Bypass the cache at any time with `--no-cache`:

```bash
cxy package run codegen --no-cache
```

**Environment variables and `{{VAR}}` templates:**

Define shared variables in `scripts.env:`. Variables can reference built-in variables or other `env:` variables using `{{VAR}}` syntax, and every variable is also exported to the child shell environment as `$VAR`:

```yaml
scripts:
  env:
    DIST_DIR: "{{SOURCE_DIR}}/dist"
    ARCHIVE: "{{PACKAGE_NAME}}-{{PACKAGE_VERSION}}.tar.gz"
  package:
    depends: [build]
    command: |
      mkdir -p "$DIST_DIR"
      tar -czf "{{DIST_DIR}}/{{ARCHIVE}}" -C "{{BUILD_DIR}}" .
```

**Built-in script variables:**

| Variable | Value |
| --- | --- |
| `BUILD_DIR` | Active build directory (`.cxy/build`, or `.cxy/build/deps/<dep>` for dependency scripts) |
| `PROJECT_BUILD_DIR` | Root project's build directory (`.cxy/build`) |
| `SOURCE_DIR` | Absolute path to the directory containing the active `Cxyfile.yaml` |
| `CXY_PACKAGE_DIR` | Directory of the package defining the script |
| `CXY_PROJECT_DIR` | Directory of the invoking root project |
| `CXY_PACKAGES_DIR` | Path to `.cxy/packages` |
| `PACKAGE_NAME` | `package.name` of the active package |
| `PACKAGE_VERSION` | `package.version` of the active package |
| `SCRIPT_INPUTS` | Space-separated expanded input files (when `inputs:` is set) |
| `SCRIPT_OUTPUTS` | Space-separated output paths (when `outputs:` is set) |

When `-v` / `--verbose` is passed, `CXY_VERBOSE=1` and `VERBOSE=1` are also exported.

**Forwarding arguments:**

Extra arguments after the script name (or after `--` to pass flags safely) are forwarded to the final script in the chain as shell positional arguments (`$@`):

```yaml
scripts:
  run-app:
    depends: [build]
    command: ${BUILD_DIR}/my-app $@
```

```bash
cxy package run run-app -- --port 8080 --verbose
```

**Exported dependency scripts:**

A library or tooling package can expose scripts to downstream consumers by setting `export: true`:

```yaml
# Inside package `schema-tools`'s Cxyfile.yaml
scripts:
  generate:
    export: true
    command: cxy run {{CXY_PACKAGE_DIR}}/tools/gen.cxy -- {{CXY_PROJECT_DIR}}/schema.yaml
```

A project that depends on `schema-tools` runs it with either `@<dep>:<script>` or `@<dep> <script>`:

```bash
cxy package run @schema-tools:generate -- --strict
cxy package run @schema-tools generate -- --strict
cxy package run @schema-tools --list
```

Exported scripts execute with the consumer project root as their working directory, while `CXY_PACKAGE_DIR` points to the dependency's directory and `BUILD_DIR` points to an isolated `.cxy/build/deps/<dep>` folder.

**Signal forwarding:** `cxy package run` launches script commands in their own process group, forwards `SIGINT`, `SIGTERM`, and `SIGHUP` to the entire child process group, and waits for the child process to exit cleanly before returning so background workers or servers are never orphaned.

### `install:` and `install-dev:` Hooks

Packages that link against system C libraries, build native artifacts, or ship compiler plugins can declare `install:` (and optional `install-dev:`) hooks.

When `cxy package install` runs:
1. It installs all direct and transitive dependencies.
2. It runs each dependency's `install:` hooks (dependencies before dependents), then the root package's `install:` hooks (and `install-dev:` hooks when `--dev` is passed).
3. Any compiler flags printed to stdout (lines starting with `-`) are collected and saved to `.cxy/build/.install.yaml` (and `.cxy/build/.install.dev.yaml` for dev builds).
4. Subsequent `cxy package build` and `cxy package test` invocations apply those saved flags automatically.

`install:` supports three kinds of entries:

#### 1. Native system libraries with `find-system`

Use `cxy package find-system` to locate system libraries via `pkg-config` or standard OS directories (`/usr`, `/usr/local`, `/opt/homebrew`, or custom `--search-root` paths) and emit Cxy compiler flags:

```yaml
install:
  - name: openssl
    required: true
    script: |
      cxy package find-system openssl --include-dir --lib-dir --lib

  - name: sqlite3
    required: false
    script: |
      if cxy package find-system sqlite3 --include-dir --lib-dir --lib; then
        echo "--define=HAS_SQLITE=1"
      fi
```

`required:` defaults to `true`. If a required entry exits non-zero, `cxy package install` aborts with an error; optional entries (`required: false`) emit a warning and continue.

#### 2. Custom flag scripts or `run:` references

Any `script:` can print Cxy flag lines to stdout (such as `--c-header-dir=`, `--c-lib-dir=`, `--c-lib=`, `--define=`, `--c-define=`, `--c-flag=`). You can also point an install entry at a named script in `scripts:` using `run:`:

```yaml
install:
  - name: threads
    script: |
      echo "--define=__CXY_THREADS_ENABLED__"
    required: true

  - name: native-codec
    run: build-native-codec
    required: true
```

#### 3. Compiler plugin install hooks

A package that provides a compiler plugin declares a `plugin:` entry in `install:`. `cxy package install` compiles the plugin into `.cxy/build/plugins/<name>` automatically and caches it against the listed `inputs:` globs:

```yaml
install:
  - name: gpu
    plugin:
      entry: plugin/index.cxy
      inputs:
        - "plugin/**/*.cxy"
        - "plugin/**/*.h"
        - "plugin/**/*.m"
      args:
        - "--define=ENABLE_METAL=1"
    required: true
```

For a single-file plugin with no extra inputs or args, you can use the shorthand form:

```yaml
install:
  - name: my-plugin
    plugin: plugin/index.cxy
```

See [Compiler Plugins](plugins.md) for a full guide to using and authoring plugins.

---

## Importing Packages

Prefix an import path with `@` to import from an installed package in `.cxy/packages/`:

```cxy
// Import public symbols exported by the package's `index.cxy`
import { alloc, available, deviceName } from "@cxy-gpu"

// Or import the whole package under an alias
import "@cxy-json" as json

// Import a specific submodule inside a package
import { parseEnumOr } from "@cxy-core/src/base/enum.cxy"
```

When resolving imports, the compiler checks:
1. Standard library imports (`"stdlib/..."`)
2. Package imports (`"@package-name"` -> `.cxy/packages/<package-name>/index.cxy`, or `"@package-name/path/to/file.cxy"`)
3. Relative file imports (`"./..."`, `"../..."`)

To create a package whose symbols are imported directly via `@my-pkg`, export them from `index.cxy` at the root of the package:

```cxy
// index.cxy
package my_pkg

export { Parser, parse } from "./src/parser.cxy"
export { Value } from "./src/value.cxy"
```

---

## Lockfiles, Updating, Publishing, and `.cxy/` Layout

### `Cxyfile.lock`

Running `cxy package install` generates `Cxyfile.lock` at the root of your project using the Stage 0 lockfile schema (`dependencies:` and `devDependencies:` arrays), recording each resolved dependency's `repository:` or `path:`, resolved `version:`, `tag:`, Git `commit:` hash, and `git archive` SHA-256 `checksum:`:

```yaml
dependencies:
  - name: cxy-http
    repository: https://github.com/cxy-lang/cxy-http.git
    version: 1.2.4
    tag: v1.2.4
    commit: 8a1b2c3d4e5f6a7b8c9d0e1f2a3b4c5d6e7f8a9b
    checksum: 9f86d081884c7d659a2feaa0c55ad015a3bf4f1b2b0b822cd15d6c15b0f00a08
  - name: cxy-core
    path: ../cxy-core
    version: 0.2.0
devDependencies:
  - name: bench-kit
    repository: https://github.com/cxy-lang/bench-kit.git
    version: 0.3.1
    tag: v0.3.1
    commit: 1a2b3c4d5e6f7a8b9c0d1e2f3a4b5c6d7e8f9a0b
    checksum: 4b227777d4dd1fc61c6f884f48641d02b4d121d3fd328cb08b5531fcacdabf8a
```

Commit `Cxyfile.lock` to version control for applications so teammates and CI pipelines get identical dependency versions.

Useful install flags for lockfiles and CI:

- `cxy package install --frozen-lockfile` — fail if `Cxyfile.lock` is missing **or** out of sync with `Cxyfile.yaml` (ideal for CI).
- `cxy package install --verify` — verify installed dependency checkouts under `.cxy/packages/` against `Cxyfile.lock` (checking both Git `commit` and `git archive` SHA-256 `checksum`).
- `cxy package install --clean` — remove cached dependency checkouts and reinstall from scratch.
- `cxy package install --offline` — install using only already-cached packages without network access.

### Updating Dependencies (`cxy package update`)

`cxy package update [pkgs...]` upgrades direct dependencies (matching their version constraints, or ignoring constraints with `--latest`) and automatically:

1. Resolves and installs any newly added or updated **transitive dependencies**.
2. Syncs `Cxyfile.lock` with the updated commits, versions, and SHA-256 checksums.
3. Re-runs `install:` hooks across installed dependencies (honoring `--build-dir`) so updated packages rebuild their plugins and scripts while **preserving all existing compiler/linker flags** from unchanged packages in `.cxy/build/.install.yaml`.

### Publishing Packages (`cxy package publish`)

After authenticating with `cxy package login` (or setting `CXY_API_KEY`), publish a package with `cxy package publish`:

- Pass `--bump <major|minor|patch>` to bump `package.version` in `Cxyfile.yaml` in place and create the release commit before tagging.
- **Working tree checks:** without `--bump`, publishing aborts if the Git working tree has uncommitted changes. With `--bump`, Cxy warns and prompts for confirmation before including uncommitted changes in the version-bump commit.
- Creates the annotated Git tag (`v<version>` by default, overridable with `--tag` / `-m`), pushes **both the current branch and the tag** to `origin`, computes a `git archive` SHA-256 checksum for the tagged commit, and registers the release with the package registry.
- Use `--dry-run` to preview the version, tag, repository, and registry target without modifying Git or uploading.

### Project Directory Layout

```text
my-project/
├── Cxyfile.yaml                 # Package manifest (commit)
├── Cxyfile.lock                 # Resolved dependency lockfile (commit)
├── main.cxy                     # Binary entry point (or index.cxy for libraries)
├── src/                         # Source modules
├── tests/                       # Standalone test files
└── .cxy/                        # Generated by cxy package (add to .gitignore)
    ├── packages/                # Installed dependencies (clones or local symlinks)
    │   ├── cxy-core -> ...
    │   └── cxy-http/
    └── build/                   # Default build artifacts and caches
        ├── my-project           # Compiled binary
        ├── plugins/             # Compiled compiler plugins built by install hooks
        ├── deps/<dep>/          # Isolated build dirs for dependency install/scripts
        ├── .install.yaml        # Collected compiler flags from install hooks
        ├── .install.dev.yaml    # Collected flags when installed with --dev
        ├── .failed-tests        # Failed test list used by --rerun-failed
        └── .test-cache          # Content-hash cache used by --affected
```

Add `.cxy/` to your `.gitignore` (this is done automatically by `cxy package create`).

---

## `cxy package` CLI Reference

### Global Flags

These flags work with any `cxy package` subcommand:

| Flag | Description |
| --- | --- |
| `--cxyfile <path>` | Path to `Cxyfile.yaml` or its directory (default: searches upward from cwd) |
| `--packages-dir <dir>` | Directory for installed dependencies (default: `.cxy/packages`) |
| `--plugin-alias <old=new>` | Redirect a compiler plugin name (repeatable; e.g. `--plugin-alias cxyml=cxyml2`) |
| `-q`, `--quiet` | Suppress non-error output |
| `-v`, `--verbose` | Enable verbose output (and export `VERBOSE=1` / `CXY_VERBOSE=1` to scripts) |

### Subcommands

| Subcommand | Purpose | Key Options |
| --- | --- | --- |
| `cxy package create [name]` | Scaffold a new library or binary package | `-n/--name`, `--bin`, `-d/--dir`, `-a/--author`, `--description`, `-l/--license`, `--version` |
| `cxy package add [repo\|name]` | Add a dependency to `Cxyfile.yaml` and install it | `-n/--name`, `--version`, `-t/--tag`, `-b/--branch`, `-p/--path`, `--dev`, `--no-install`, `--registry` |
| `cxy package remove <pkgs...>` | Remove one or more dependencies from `Cxyfile.yaml` | — |
| `cxy package update [pkgs...]` | Update dependencies, sync transitive deps & lockfile, and preserve `.install.yaml` flags | `--latest`, `--dry-run`, `--dev`, `--build-dir` |
| `cxy package install` | Install dependencies, write `Cxyfile.lock`, and run `install:` hooks | `--dev`, `--clean`, `--offline`, `--frozen-lockfile`, `--verify`, `--build-dir` |
| `cxy package build [target]` | Compile one or all build targets | `-g/--debug`, `--release`, `--all`, `--list`, `--clean`, `--build-dir` |
| `cxy package test [files...]` | Discover and run package tests | `-j/--parallel`, `--filter`, `--rerun-failed`, `--affected`, `--since <ref>`, `--list`, `--keep`, `--reporter=<default\|tap\|ndjson\|json\|junit>`, `--runner=<module>`, `--build-dir` |
| `cxy package run [script] [args...]` | Run a local script or exported `@dep:script` / `@dep script` | `--list`, `--no-cache`, `--build-dir` |
| `cxy package clean` | Remove build artifacts and/or installed package cache | `--build`, `--cache`, `--all`, `-f/--force`, `--build-dir` |
| `cxy package info [package]` | Inspect the current package or a remote registry package | `--json`, `--registry` |
| `cxy package list [query]` | Search the package registry, or list workspace dependencies | `--local`, `--limit`, `--offset`, `--sort <relevance\|downloads\|updated\|name>`, `--json`, `--registry` |
| `cxy package find-system <pkg>` | Locate a system C library and print compiler/linker flags | `--include-dir`, `--lib-dir`, `--lib`, `--version`, `--cflags`, `--ldflags`, `-f/--format <flags\|json\|yaml>`, `--search-root` |
| `cxy package login [url]` | Save API credentials for a package registry | `--registry` |
| `cxy package publish` | Bump version, create/push Git tag, and publish to the registry | `--bump <major\|minor\|patch>`, `--tag`, `-m/--message`, `--dry-run`, `--registry` |
| `cxy package yank <name> <ver>` | Hide (or restore) a published version from fresh resolution | `--undo`, `--registry` |
| `cxy package completion <shell>` | Generate shell completion scripts (`bash`, `zsh`) | — |
