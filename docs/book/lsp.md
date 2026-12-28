# Editor Integration and LSP

Cxy ships with a built-in Language Server Protocol (LSP 3.17) server via
`cxy lsp`. Because it runs directly inside the `cxy` binary, there is no
separate server package to install or keep in sync with your compiler version.

---

## Starting the language server

`cxy lsp` communicates using JSON-RPC 2.0 over **standard input/output
(`stdio`)** with standard LSP `Content-Length` framing. Editors launch it as a
subprocess:

```sh
cxy lsp
```

### Flags and environment variables

| Option / Env var | Description |
|---|---|
| `-s`, `--stdlib <dir>` | Root directory of the Cxy standard library. If omitted, `cxy` checks `CXY_STDLIB_DIR`, `CXY_ROOT/lib/cxy/std`, paths relative to the `cxy` executable, and `~/.cxy/lib/cxy/std`. |
| `-p`, `--packages <dir>` | Directory containing installed Cxy packages. Also accepts `--deps-dir <dir>` or `CXY_PACKAGES_DIR`. If omitted, the server defaults to `<workspace-root>/.cxy/packages`. |

Example with explicit paths:

```sh
cxy lsp --stdlib /usr/local/lib/cxy/std --packages .cxy/packages
```

### Quick CLI lookup with `cxy goto-def`

For scripts or terminal workflows outside an LSP client, Cxy also provides a
one-shot go-to-definition command using 1-based line and column numbers:

```sh
cxy goto-def src/main.cxy 42 15
# Output: /path/to/src/config.cxy:12:5 loadConfig
```

---

## Supported IDE features

`cxy lsp` supports the following LSP capabilities:

- **Incremental document synchronization** (`didOpen`, incremental and full
  `didChange`, `didSave`, `didClose`) — edits are analyzed directly from editor
  buffers without waiting for a disk save.
- **Real-time diagnostics** (`textDocument/publishDiagnostics`) — reports
  syntax, name-resolution, and type errors and warnings as you open, edit, and
  save files. Diagnostics inside plugin expansions and on post-splice lines are
  mapped cleanly back through plugin source maps to original source locations
  (anchoring external template errors at the host callsite with the template
  path prefixed).
- **Hover information** (`textDocument/hover`) — displays Markdown tooltips with
  inferred expression types, full declaration signatures (including generic
  parameters, return types, and `!` exception markers), and leading `///` or
  `//` doc comments.
- **Go to definition** (`textDocument/definition`) — jumps to the definition of
  symbols in the current file, local modules, installed packages, and the
  standard library.
- **Find references** (`textDocument/references`) — finds all references to a
  local variable within the current file, or to a named declaration across files
  loaded in the server session (honoring `includeDeclaration`).
- **Document highlights** (`textDocument/documentHighlight`,
  `documentHighlightProvider`) — highlights all read and write occurrences of
  the symbol under the cursor within the active document.
- **Symbol rename** (`textDocument/prepareRename` and `textDocument/rename`,
  `renameProvider`) — validates that the cursor is on a renameable identifier
  and renames local bindings within the file or named declarations across all
  loaded workspace files.
- **Code completion** (`textDocument/completion`) — triggers automatically on
  `.` and `:` (and on manual invoke):
  - Member completion after `.`, `?.`, and `&.` (automatically unwrapping
    optional `T?` and pointer `^T` receivers to suggest fields and methods)
  - Local variables, parameters, and enclosing type parameters
  - Module-level declarations and imported bindings
  - Cxy keywords
- **Document symbols** (`textDocument/documentSymbol`) — hierarchical outline
  view of structs, classes, interfaces, enums and enum variants, functions,
  methods, fields, type aliases, exceptions, macros, and `extend` blocks.
- **Document formatting** (`textDocument/formatting`) — formats the active
  buffer using `cxy fmt` and automatically picks up your project's `.cxy.yaml`
  `fmt:` settings.

> **Plugin source-map support:** All position-based LSP requests (hover,
> go-to-definition, references, highlights, rename, and completion) translate
> editor cursor offsets cleanly through plugin source maps, keeping navigation
> accurate both inside plugin-mapped expressions and on lines after plugin
> expansions.

---

## Editor setup

Make sure `cxy` is on your `PATH` (verify with `which cxy` and `cxy lsp --help`).

### VS Code

You can connect VS Code to `cxy lsp` using any generic LSP client extension
(such as `vscode-generic-lsp` or a workspace language-client extension) or a
minimal extension configuration pointing to the `cxy` binary:

1. Associate `*.cxy` files with the `cxy` language ID in your `settings.json`:

```json
{
  "files.associations": {
    "*.cxy": "cxy"
  },
  "[cxy]": {
    "editor.formatOnSave": true,
    "editor.tabSize": 4,
    "editor.insertSpaces": true
  }
}
```

2. Configure the language server command:

- **Command:** `cxy`
- **Arguments:** `["lsp"]` (add `"--stdlib", "/path/to/std"` if your stdlib is
  in a non-standard location)
- **Transport:** `stdio`
- **File / Language filter:** language ID `cxy` (`**/*.cxy`)

If your extension reads a JSON server definition, it looks like:

```json
{
  "cxy": {
    "command": "cxy",
    "args": ["lsp"],
    "filetypes": ["cxy"],
    "rootPatterns": ["Cxyfile.yaml", ".cxy.yaml", ".git"]
  }
}
```

### Neovim

#### Neovim 0.11+ (built-in `vim.lsp.config`)

Add to your `init.lua`:

```lua
vim.filetype.add({
  extension = { cxy = "cxy" },
})

vim.lsp.config("cxy", {
  cmd = { "cxy", "lsp" },
  filetypes = { "cxy" },
  root_markers = { "Cxyfile.yaml", ".cxy.yaml", ".git" },
})

vim.lsp.enable("cxy")
```

#### Neovim with `nvim-lspconfig`

Register `cxy` as a custom server configuration in your Lua config:

```lua
vim.filetype.add({
  extension = { cxy = "cxy" },
})

local lspconfig = require("lspconfig")
local configs = require("lspconfig.configs")

if not configs.cxy then
  configs.cxy = {
    default_config = {
      cmd = { "cxy", "lsp" },
      filetypes = { "cxy" },
      root_dir = lspconfig.util.root_pattern("Cxyfile.yaml", ".cxy.yaml", ".git"),
      single_file_support = true,
    },
  }
end

lspconfig.cxy.setup({
  -- Pass custom flags if needed:
  -- cmd = { "cxy", "lsp", "--stdlib", "/path/to/lib/cxy/std" },
})
```

### Helix

Add the language server and language entry to `~/.config/helix/languages.toml`:

```toml
[language-server.cxy-lsp]
command = "cxy"
args = ["lsp"]

[[language]]
name = "cxy"
scope = "source.cxy"
file-types = ["cxy"]
roots = ["Cxyfile.yaml", ".cxy.yaml", ".git"]
comment-token = "//"
indent = { tab-width = 4, unit = "    " }
language-servers = ["cxy-lsp"]
auto-format = true
```

Verify the setup with `hx --health cxy`.

---

## Troubleshooting

### Standard library imports (`stdlib/...`) are unresolved

`cxy lsp` resolves the standard library in this order:

1. `--stdlib <dir>` passed on the command line
2. `CXY_STDLIB_DIR` environment variable
3. `$CXY_ROOT/lib/cxy/std`
4. Sibling `../lib/cxy/std` relative to the `cxy` binary
5. `~/.cxy/lib/cxy/std`

If your editor launches with a minimal `PATH` or environment (common in GUI
editors on macOS), either export `CXY_STDLIB_DIR` in your login profile or pass
`--stdlib` explicitly in your editor's `cxy lsp` args.

### Package imports (`@pkg/...`) are unresolved

1. Confirm your editor opens the project at the directory containing
   `Cxyfile.yaml` (so the workspace root matches your project root).
2. Run `cxy package install` so dependencies exist under `.cxy/packages/`.
3. If your packages live in a custom directory, set `CXY_PACKAGES_DIR` or pass
   `--packages <dir>` to `cxy lsp`.

### Checking symbol resolution outside the editor

If go-to-definition behaves unexpectedly on a specific symbol, test it directly
from the terminal:

```sh
cxy goto-def src/app.cxy 28 12
```

This runs the exact same resolver as the LSP server and prints either the
resolved `file:line:col` target or `unresolved`.

### Conditional compilation (`#if defined(...)`)

`cxy lsp` currently forwards `--stdlib` and `--packages` / `--deps-dir` to the
language server session and does not yet accept per-workspace `-D` build
profiles automatically. For branches gated behind custom `#if defined(...)`
flags, run `cxy check -D MY_FLAG ...` or `cxy lint -D MY_FLAG ...` to verify
those build configurations from the command line.

### Formatting inside the editor differs from `cxy fmt`

`textDocument/formatting` automatically discovers `.cxy.yaml` by walking upward
from the open file. If your editor formats differently than expected, check that:

- `.cxy.yaml` is valid YAML (run `cxy fmt --check <file>` to surface any config
  errors).
- No other formatter plugin is intercepting `.cxy` files before `cxy lsp`.
- The file has no syntax errors (formatting returns no edits while a file fails
  to parse).
