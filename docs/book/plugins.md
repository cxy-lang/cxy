# Compiler Plugins

Cxy compiler plugins are native shared libraries—written in Cxy itself—that plug directly into the compiler at compile time. Plugins let libraries provide ergonomic syntax, validate domain-specific rules with real Cxy diagnostics, generate boilerplate methods from type metadata, or even emit compiled artifacts such as GPU shaders or precompiled bytecode directly into your final binary.

Examples in the Cxy ecosystem include:
- **`regex`** — compiles regular expression literals (`regex::compile("/^\\d+$/")`) into bytecode at compile time, catching syntax errors before your program ever runs.
- **`jsonrpc`** — inspects `@api`-annotated methods on an interface class and generates typed JSON-RPC client methods automatically.
- **`cxy-gpu`** — turns `@gpu::kernel`, `@gpu::reduce`, `@gpu::loop`, and `gpu::batch` into GPU compute shaders with automatic CPU fallback and compile-time shader validation.

---

## Using a Plugin

### 1. Add the Plugin Package and Install

When a plugin is distributed as a Cxy package (such as `cxy-gpu`), add it to `dependencies:` in your `Cxyfile.yaml` and run `cxy package install`:

```yaml
dependencies:
  - name: cxy-gpu
    repository: https://github.com/cxy-lang/cxy-gpu.git
    tag: v0.1.0
```

```bash
cxy package install
```

During installation, `cxy package install` automatically runs the dependency's `install:` plugin hook and compiles the plugin shared library into `.cxy/build/plugins/`. When you run `cxy package build` or `cxy package test`, the compiler automatically searches `.cxy/build/plugins/`—no extra flags required.

### 2. Import the Plugin in Code

Load a plugin in any `.cxy` module with `import plugin "<name>" as <alias>`:

```cxy
import { Regex } from "stdlib/regex.cxy"
import plugin "regex" as regex
```

```cxy
import { alloc, available, deviceName } from "@cxy-gpu"
import plugin "gpu" as gpu
```

Plugins are loaded once and cached across all modules in a compilation.

### 3. Invoke Plugin Hooks

Plugins expose actions under their imported alias. Depending on what the plugin registers, you invoke them in three ways:

**Attribute hooks** on declarations or statements (`@alias::action`):

```cxy
@gpu::kernel
func saxpy(a: f32, x: const [f32], y: [f32]): !void {
    var i = gpu.tid.x
    if i < y.len {
        y.[i] = a * x.[i] + y.[i]
    }
}

@gpu::reduce(op: "add")
func sumSquares(data: const [f32]): !f32 {
    var i = gpu.tid.x
    var v = data.[i]
    return v * v
}

func scaleInPlace(n: u64, scale: f32, y: [f32]): !void {
    // Statement attribute hook: captures local variables from scope
    @gpu::loop
    for i in 0.u64..n {
        y.[i] = y.[i] * scale + 1.0.f32
    }
}
```

**Macro / expression and block hooks** (`alias::action(...)` or `alias::action { ... }`):

```cxy
// Compile-time regex compilation (expression hook)
var dateRx = regex::compile("/(?<year>\\d{4})-(?<month>\\d{2})/g")

// Batching multiple GPU dispatches into a single command buffer (block hook)
gpu::batch {
    affine(2.0.f32, -1.0.f32, src.[..], tmp.[..])
    relu(tmp.[..])
}
```

**Type-member hooks** inside a `struct` or `class` body (`alias.action!(...)`):

```cxy
import plugin "jsonrpc" as jsonrpc

pub class JSONRPCClient[T] {
    // Generates typed client methods for every @api method on T
    jsonrpc.addClientMethods!((submit, Exception, Void), #T)
}
```

### 4. Locating Plugins (`--plugins-dir`)

When invoking `cxy build`, `cxy run`, or `cxy test` directly (outside `cxy package build`), pass `--plugins-dir` if your plugins live in a custom directory:

```bash
cxy build main.cxy --plugins-dir .cxy/build/plugins -o app
```

The compiler searches for `<name>.dylib` (macOS), `<name>.so` (Linux), or `<name>` in the following order:

1. Exact file path if the import string points directly to an existing file
2. `--plugins-dir <dir>` CLI flag (or `plugins-dir:` in `Cxyfile.yaml`)
3. `CXY_PLUGINS_DIR` environment variable
4. `.cxy/build/plugins`
5. `./plugins`
6. Built-in plugin directories alongside the Cxy installation (`<cxy-root>/lib/cxy/plugins`, `~/.cxy/lib/cxy/plugins`)

You can also redirect a plugin name without editing source files using `--plugin-alias` (or the `CXY_PLUGIN_ALIASES` environment variable):

```bash
cxy build main.cxy --plugin-alias legacy_ui=modern_ui
```

---

## Authoring a Plugin

Plugins are standard Cxy programs compiled as dynamic libraries using `cxy build --plugin` and linked against the plugin SDK provided by `@cxy-core`.

### Building a Plugin

Compile a plugin source file into a loadable shared library with `--plugin`:

```bash
cxy build --plugin plugin/index.cxy --build-dir .cxy/build/plugins -o myplugin
```

Or specify the output path directly:

```bash
cxy build --plugin plugin/index.cxy -o myplugin
```

### Registering a Plugin in `Cxyfile.yaml`

To make your plugin build automatically whenever you—or any downstream consumer—runs `cxy package install`, add a `plugin:` entry under `install:`:

```yaml
package:
  name: my-plugin-pkg
  version: 0.1.0
  license: MIT

dependencies:
  - name: cxy-core
    path: ../cxy-core

install:
  - name: myplugin
    plugin:
      entry: plugin/index.cxy
      inputs:
        - "plugin/**/*.cxy"
    required: true
```

`cxy package install` checks the modification times of `entry` and every file matching `inputs:`. If the compiled plugin in `.cxy/build/plugins/myplugin` is already up to date, the build is skipped.

### The Four Plugin Phases

A plugin can participate at whichever compiler stage matches its job—from simple syntax rewriting all the way to whole-program backend code generation:

```mermaid
flowchart LR
    Src["Source (.cxy)"] --> P["1. Parse<br/>Syntax desugaring & tagging"]
    P --> S["2. Sema<br/>Type queries, validation & rewrites"]
    S --> L["3. Lower<br/>CPU lowering control / IR isolation"]
    L --> G["4. Codegen<br/>Typed IR backend & artifact emission"]
    G --> Out["Native Binary"]
```

| Phase | Registration Method | What It's For |
| --- | --- | --- |
| **Parse** | `host.registerParse(name, fn)` | Pure syntax rewriting, compile-time literal parsing (e.g. `regex::compile`), desugaring custom attributes/blocks, and attaching metadata tags for later phases. |
| **Sema** | `host.registerSema(name, fn)`<br/>`host.registerSemaDecl(tag, fn)`<br/>`host.registerSemaStmt(name, fn)`<br/>`host.registerSemaExpr(name, fn)` | Type-aware code generation and validation: inspecting class/struct methods and fields (`typeInfo`), checking memory layouts (`typeLayout`), resolving lexical variable types (`lookupLocalType`), and reporting semantic errors. |
| **Lower** | `host.registerLower(tag, fn)` | Controlling how tagged functions or blocks lower to CPU code via `ctx.setLowerDirective(...)`: keep normally (`CXY_PLUGIN_LOWER_KEEP`), omit from CPU output (`CXY_PLUGIN_LOWER_SKIP`), or isolate into plugin-owned IR (`CXY_PLUGIN_LOWER_ISOLATE`). |
| **Codegen** | `host.registerCodegen(fn)` | Whole-program backend emission: walking lowered typed IR functions and types (`irFuncCount`, `irFuncInfo`, `irTypeInfo`), embedding compiled binary blobs (`emitBlob`) or text globals (`emitTextGlobal`), adding extra native source files (`addNativeSource`) or linker libraries (`addLinkLib`), and reporting compile-time backend diagnostics. |

Most plugins only need **Parse** (for compile-time literals and syntactic sugar) or **Sema** (for type-driven code generation). **Lower** and **Codegen** are opt-in and add zero overhead when unused.

### Required Exports and Core SDK Types

Every plugin exports three entry points:

- `cxy_plugin_api_version(): u32` — returns `CXY_PLUGIN_API_VERSION`.
- `cxy_plugin_syntax_hash(): u32` — returns `CXY_PLUGIN_SYNTAX_HASH` so the compiler verifies syntax compatibility before loading.
- `cxy_plugin_init(rawHost: ^const CxyPluginHost): bool` — registers your hooks on `PluginHost` and optionally interns frequently used identifier names once at load time.

Inside your callbacks, you work with three main types imported from `@cxy-core`:

- **`PluginHost`** (used inside `cxy_plugin_init`):
  - `host.registerParse(...)`, `host.registerSema(...)`, `host.registerSemaDecl(...)`, `host.registerSemaStmt(...)`, `host.registerSemaExpr(...)`, `host.registerLower(...)`, `host.registerCodegen(...)`
  - `host.intern("MyType".s)` — interns a string once so you can reuse its fast `Name` ID across invocations.
- **`PluginCtx`** (used inside every action callback via `PluginCtx.of(rawCtx)`):
  - **Arguments**: `ctx.argCount()`, `ctx.arg(i)` returning a `PluginArg` (`isString()`, `strVal()`, `isInt()`, `intVal()`, `isBool()`, `boolVal()`, `isType()`, `typeHandle()`, `raw()`, `span()`).
  - **Syntax & Type Queries**: `ctx.hostCst()` (read-only view of the parsed syntax at the call site), `ctx.typeInfo(handle)`, `ctx.typeMethod(...)`, `ctx.typeField(...)`, `ctx.typeLayout(handle)`, `ctx.lookupLocalType(name)`.
  - **Diagnostics**: `ctx.error(msg)`, `ctx.errorAt(span, msg)`, `ctx.warningAt(span, msg)`, `ctx.noteAt(span, msg)` — reported with exact source locations just like built-in compiler diagnostics.
  - **Emitting Code**: `ctx.emitExprTree(&b)`, `ctx.emitStmtTree(&b)`, `ctx.emitMembersTree(&b)`, `ctx.emitItemsTree(&b)` (or string-based `ctx.emitExpr(code)`, `ctx.emitStmt(code)`, `ctx.emitItems(code)`).
- **`AstBuilder`** (created via `ctx.newBuilder()`):
  - Constructs syntax trees directly (`startSourceFile()`, `startCall()`, `u64Lit(...)`, `stringLit(...)`, `startArrayExpr()`, `startFuncDecl(...)`, `finishNode()`, etc.) with zero re-lexing or re-parsing overhead.
  - Supports grafting existing user syntax nodes verbatim via `cst.graftInto(b, nodeIdx)`.

### ABI v4 Source-Origin Mapping

Plugin ABI v4 (`CXY_PLUGIN_API_VERSION = 4`, backward-compatible down to `CXY_PLUGIN_API_VERSION_MIN = 2`) lets Parse-phase plugins attach fine-grained source-origin records to emitted syntax trees so compiler diagnostics and LSP navigation point straight back to the user's original source rather than generated expansion offsets.

- **Recording origins in a plugin:**
  - When splicing user-authored expressions or subtrees into an emitted `AstBuilder` tree (for example, expressions parsed out of a DSL string or an external template file), call `AstBuilder.graftSubtreeAt(tree, root, origStart, origEnd, file, isOneToOne)` to record a `CxyPluginOrigin` mapping for the grafted element range (`file` empty for the host `.cxy` file, or the path to an external template file such as `.cxyml`; `isOneToOne = true` when byte offsets correspond 1:1 to original characters).
  - The SDK forwards the collected `CxyPluginOrigin` array to the compiler via `host.emitTreeOrigins` when emitting the tree.
- **How diagnostics and spans map back:**
  - **Exact inner expressions (`isOneToOne = true`)** map 1:1 to their exact byte/line/column span in the original host `.cxy` file or external template file.
  - **Post-splice lines** in the host `.cxy` file remain completely unshifted regardless of how many lines the plugin expanded into.
  - **Synthetic glue code** emitted by the plugin falls back to the plugin callsite span in the host file and prints a concise trailing note (`note: in plugin expansion: <line>`) showing the offending expanded line.

### Minimal Complete Plugin Example

Below is a complete compile-time `hash` plugin that computes a 64-bit FNV-1a hash of a string literal during compilation and replaces the call with a `u64` constant.

**1. Write the plugin (`plugins/hash.cxy`):**

```cxy
import {
    CXY_PLUGIN_API_VERSION,
    CXY_PLUGIN_SYNTAX_HASH,
    CxyPluginHost,
    CxyPluginActionCtx,
    PluginHost,
    PluginCtx
} from "@cxy-core"

func fnv1a64(s: strview): u64 {
    var h = 14695981039346656037.u64
    var i = 0.u64
    while i < s.size() {
        h ^= <u64>(<u8>s.[i])
        h *= 1099511628211.u64
        i += 1
    }
    return h
}

func fnv1aAction(rawCtx: ^const CxyPluginActionCtx, @unused userData: ^void): bool {
    var ctx = PluginCtx.of(rawCtx)

    // Validate arguments and emit a real compiler error on mismatch
    var argOpt = ctx.arg(0)
    if !argOpt || !(*argOpt).isString() || ctx.argCount() != 1 {
        var sp = argOpt ? (*argOpt).span() : ctx.callSiteSpan()
        ctx.errorAt(sp, "hash::fnv1a expects a single string literal".s)
        return false
    }

    var digest = fnv1a64((*argOpt).strVal())

    // Build a u64 literal node directly with AstBuilder
    var b = ctx.newBuilder()
    b.startSourceFile()
    b.u64Lit(digest)
    b.finishNode()
    return ctx.emitExprTree(&b)
}

@[used, linkage("External")]
pub func cxy_plugin_api_version(): u32 => CXY_PLUGIN_API_VERSION

@[used, linkage("External")]
pub func cxy_plugin_syntax_hash(): u32 => CXY_PLUGIN_SYNTAX_HASH

@[used, linkage("External")]
pub func cxy_plugin_init(rawHost: ^const CxyPluginHost): bool {
    var host = PluginHost.of(rawHost)
    return host.registerParse("fnv1a".s, fnv1aAction)
}
```

**2. Register it in `Cxyfile.yaml`:**

```yaml
package:
  name: hash-demo
  version: 0.1.0
  license: MIT

dependencies:
  - name: cxy-core
    path: ../cxy-core

builds:
  app:
    entry: main.cxy
    output: hash-demo

install:
  - name: hash
    plugin:
      entry: plugins/hash.cxy
      inputs:
        - "plugins/hash.cxy"
    required: true
```

**3. Use it in `main.cxy`:**

```cxy
import plugin "hash" as hash

const HELLO_KEY = hash::fnv1a("hello")

func main() {
    println("Compile-time hash: ", HELLO_KEY)
}
```

**4. Install, build, and run:**

```bash
cxy package install    # Builds .cxy/build/plugins/hash automatically
cxy package build      # Compiles main.cxy using the plugin
./.cxy/build/hash-demo
```

At runtime, `HELLO_KEY` is already a folded `u64` constant—zero hashing work happens when the program executes, and passing a non-string argument to `hash::fnv1a(...)` produces a compile-time error pointing directly at the offending call site.
