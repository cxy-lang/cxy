#!/usr/bin/env bash
set -euo pipefail

# Build, smoke-test, and install self-hosted cxy-cxy into a prefix (default: ~/.cxy).
# See docs/install.md for full layout and Stage 0 migration details.

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$ROOT_DIR"

PREFIX="${CXY_INSTALL_PREFIX:-$HOME/.cxy}"
COMPILER=""
STAGE2=0
SHARED_RT=1
OPT_LEVEL="2"
SYMLINK_STDLIB=0
BUILD_LSP=1
DO_BACKUP=1
MIGRATE_STAGE0=0
FORCE=0
DRY_RUN=0

usage() {
    cat <<'EOF'
Usage: ./tools/install.sh [options]

Options:
  --prefix <dir>      Target install prefix (default: ${CXY_INSTALL_PREFIX:-~/.cxy})
  --compiler <path>   Bootstrap compiler binary (default: .cxy/build/cxy, else cxy on PATH)
  --stage2            Full self-hosted stage2 -> stage3 build before installing
  --static-rt         Link cxy and cxy-lsp without --shared-rt
  --opt <level>       Optimization level: 0, 1, 2, 3, s (default: 2)
  --symlink-stdlib    Symlink $PREFIX/lib/cxy/std/stdlib -> <repo>/stdlib instead of copying
  --no-lsp            Skip building and installing cxy-lsp
  --no-backup         Do not save previous $PREFIX/bin/cxy as cxy.prev
  --migrate-stage0    If $PREFIX has a Stage 0 install (lib/libcxy-plugin.a), move it to
                      ~/.cxy0 and install a $PREFIX/bin/cxy0 wrapper (CXY_ROOT=~/.cxy0)
  --force             Overwrite an existing Stage 0 install without migrating to ~/.cxy0
  --dry-run           Show planned build/install steps without modifying $PREFIX
  -h, --help          Show this help message
EOF
}

while [ $# -gt 0 ]; do
    case "$1" in
        --prefix)
            PREFIX="${2:?--prefix requires a directory}"
            shift 2
            ;;
        --prefix=*)
            PREFIX="${1#--prefix=}"
            shift
            ;;
        --compiler)
            COMPILER="${2:?--compiler requires a path}"
            shift 2
            ;;
        --compiler=*)
            COMPILER="${1#--compiler=}"
            shift
            ;;
        --stage2)
            STAGE2=1
            shift
            ;;
        --static-rt)
            SHARED_RT=0
            shift
            ;;
        --opt)
            OPT_LEVEL="${2:?--opt requires a level}"
            shift 2
            ;;
        --opt=*)
            OPT_LEVEL="${1#--opt=}"
            shift
            ;;
        --symlink-stdlib)
            SYMLINK_STDLIB=1
            shift
            ;;
        --no-lsp)
            BUILD_LSP=0
            shift
            ;;
        --no-backup)
            DO_BACKUP=0
            shift
            ;;
        --migrate-stage0)
            MIGRATE_STAGE0=1
            shift
            ;;
        --force)
            FORCE=1
            shift
            ;;
        --dry-run)
            DRY_RUN=1
            shift
            ;;
        -h|--help)
            usage
            exit 0
            ;;
        *)
            echo "install: unknown option: $1" >&2
            usage >&2
            exit 2
            ;;
    esac
done

# Normalize tilde in --prefix
case "$PREFIX" in
    "~") PREFIX="$HOME" ;;
    "~/"*) PREFIX="$HOME/${PREFIX#~/}" ;;
esac

if [ ! -d "$ROOT_DIR/stdlib" ] || [ ! -f "$ROOT_DIR/src/runtime/builtins.cxy" ]; then
    echo "install: repo is missing stdlib/ or src/runtime/builtins.cxy" >&2
    exit 1
fi

# Locate bootstrap compiler
if [ -z "$COMPILER" ]; then
    if [ -x "$ROOT_DIR/.cxy/build/cxy" ]; then
        COMPILER="$ROOT_DIR/.cxy/build/cxy"
    elif command -v cxy >/dev/null 2>&1; then
        COMPILER="$(command -v cxy)"
    else
        echo "install: no compiler found (.cxy/build/cxy or cxy on PATH); pass --compiler <path>" >&2
        exit 1
    fi
fi

if [ ! -x "$COMPILER" ]; then
    echo "install: compiler is not executable: $COMPILER" >&2
    exit 1
fi

STAGE0_DETECTED=0
if [ -f "$PREFIX/lib/libcxy-plugin.a" ]; then
    STAGE0_DETECTED=1
fi

STAGE0_ARCHIVE="$HOME/.cxy0"
if [ "$STAGE0_DETECTED" -eq 1 ] && [ "$MIGRATE_STAGE0" -eq 0 ] && [ "$FORCE" -eq 0 ]; then
    echo "install: detected an existing Stage 0 installation at $PREFIX (found lib/libcxy-plugin.a)." >&2
    echo "  Stage 0 and cxy-cxy have incompatible plugin ABIs." >&2
    echo "  Pass --migrate-stage0 to archive Stage 0 to $STAGE0_ARCHIVE (with a 'cxy0' wrapper)," >&2
    echo "  or --prefix <other-dir> to install side-by-side, or --force to overwrite in place." >&2
    exit 1
fi

if [ "$STAGE0_DETECTED" -eq 1 ] && [ "$MIGRATE_STAGE0" -eq 1 ] && [ -e "$STAGE0_ARCHIVE" ]; then
    echo "install: --migrate-stage0 requested, but $STAGE0_ARCHIVE already exists." >&2
    echo "  Move or remove $STAGE0_ARCHIVE first so it is not overwritten." >&2
    exit 1
fi

if [ "$DRY_RUN" -eq 1 ]; then
    echo "install (dry-run):"
    echo "  prefix:         $PREFIX"
    echo "  compiler:       $COMPILER"
    echo "  stage2:         $STAGE2"
    echo "  shared-rt:      $SHARED_RT"
    echo "  opt-level:      -O $OPT_LEVEL"
    echo "  build-lsp:      $BUILD_LSP"
    echo "  symlink-stdlib: $SYMLINK_STDLIB"
    echo "  stage0-at-dest: $STAGE0_DETECTED (migrate=$MIGRATE_STAGE0, force=$FORCE)"
    exit 0
fi

UNAME_S="$(uname -s)"
if [ "$UNAME_S" = "Darwin" ]; then
    RT_LIB_NAME="libcxy-rt.dylib"
    RT_TRACE_LIB_NAME="libcxy-rt-trace.dylib"
else
    RT_LIB_NAME="libcxy-rt.so"
    RT_TRACE_LIB_NAME="libcxy-rt-trace.so"
fi

if [ -f /etc/alpine-release ] && [ -z "${CXY_OS:-}" ]; then
    export CXY_OS="__ALPINE__"
fi

# Ensure .cxy/build/embedded.c is fresh against src/runtime/* and docs/ai-guide.yaml
EMBEDDED_C="$ROOT_DIR/.cxy/build/embedded.c"
NEED_EMBED=0
if [ ! -f "$EMBEDDED_C" ]; then
    NEED_EMBED=1
else
    for src_f in \
        src/runtime/builtins.cxy \
        src/runtime/prologue.h \
        src/runtime/mm.h \
        src/runtime/mm_trace.h \
        src/runtime/epilogue.h \
        src/runtime/crash.c \
        src/runtime/cxy_rt.h \
        docs/ai-guide.yaml
    do
        if [ "$src_f" -nt "$EMBEDDED_C" ]; then
            NEED_EMBED=1
            break
        fi
    done
fi

if [ "$NEED_EMBED" -eq 1 ]; then
    echo "[0/6] Regenerating .cxy/build/embedded.c..."
    mkdir -p "$ROOT_DIR/.cxy/build"
    GEN_RT="$ROOT_DIR/.cxy/build/gen-runtime"
    if [ ! -x "$GEN_RT" ] || [ tools/gen-runtime.cxy -nt "$GEN_RT" ]; then
        CXY_STDLIB_DIR="$ROOT_DIR" "$COMPILER" build -O 0 tools/gen-runtime.cxy -o "$GEN_RT"
    fi
    "$GEN_RT" src/runtime "$EMBEDDED_C" docs/ai-guide.yaml src/runtime/cxy_rt.h
fi

TMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/cxy-install.XXXXXX")"
trap 'rm -rf "$TMP_DIR"' EXIT

STAGE_DIR="$TMP_DIR/stage"
mkdir -p \
    "$STAGE_DIR/bin" \
    "$STAGE_DIR/lib/cxy/plugins" \
    "$STAGE_DIR/lib/cxy/std" \
    "$STAGE_DIR/share/cxy"

echo "[1/6] Building runtime and trace libraries..."
cc -std=gnu11 -O2 -g -fPIC -c stdlib/trace/coro.c -o "$TMP_DIR/trace_coro.o"
cc -std=gnu11 -O2 -g -fPIC -c stdlib/trace/mem.c -o "$TMP_DIR/trace_mem.o"
ar rcs "$STAGE_DIR/lib/libcxy-trace.a" "$TMP_DIR/trace_coro.o" "$TMP_DIR/trace_mem.o"

if [ "$UNAME_S" = "Darwin" ]; then
    cc -O2 -shared -fPIC -Wall -Wextra src/runtime/cxy_rt.c \
        -Wl,-install_name,@rpath/libcxy-rt.dylib \
        -o "$STAGE_DIR/lib/$RT_LIB_NAME"
    cc -O2 -g -shared -fPIC -DENABLE_MEMORY_TRACE -Wall -Wextra src/runtime/cxy_rt.c \
        -Wl,-force_load,"$STAGE_DIR/lib/libcxy-trace.a" -Wl,-undefined,dynamic_lookup \
        -Wl,-install_name,@rpath/libcxy-rt-trace.dylib \
        -o "$STAGE_DIR/lib/$RT_TRACE_LIB_NAME"
else
    cc -O2 -shared -fPIC -Wall -Wextra src/runtime/cxy_rt.c \
        -Wl,-soname,libcxy-rt.so \
        -o "$STAGE_DIR/lib/$RT_LIB_NAME"
    cc -O2 -g -shared -fPIC -DENABLE_MEMORY_TRACE -Wall -Wextra src/runtime/cxy_rt.c \
        -Wl,--whole-archive "$STAGE_DIR/lib/libcxy-trace.a" -Wl,--no-whole-archive \
        -Wl,-soname,libcxy-rt-trace.so \
        -o "$STAGE_DIR/lib/$RT_TRACE_LIB_NAME"
fi

BUILD_FLAGS=(-O "$OPT_LEVEL")
if [ "$SHARED_RT" -eq 1 ]; then
    BUILD_FLAGS+=(--shared-rt)
fi

if [ "$STAGE2" -eq 1 ]; then
    echo "[2/6] Building stage2 -> stage3 compiler (-O $OPT_LEVEL)..."
    CXY_STDLIB_DIR="$ROOT_DIR" "$COMPILER" build -O "$OPT_LEVEL" -o "$TMP_DIR/stage2" main.cxy
    CXY_STDLIB_DIR="$ROOT_DIR" CXY_RT_LIB_DIR="$STAGE_DIR/lib" \
        "$TMP_DIR/stage2" build "${BUILD_FLAGS[@]}" -o "$STAGE_DIR/bin/cxy" main.cxy
else
    echo "[2/6] Building cxy compiler (-O $OPT_LEVEL)..."
    CXY_STDLIB_DIR="$ROOT_DIR" CXY_RT_LIB_DIR="$STAGE_DIR/lib" \
        "$COMPILER" build "${BUILD_FLAGS[@]}" -o "$STAGE_DIR/bin/cxy" main.cxy
fi

echo "[3/6] Building cxy-lsp and standard plugins..."
if [ "$BUILD_LSP" -eq 1 ]; then
    CXY_STDLIB_DIR="$ROOT_DIR" CXY_RT_LIB_DIR="$STAGE_DIR/lib" \
        "$STAGE_DIR/bin/cxy" build "${BUILD_FLAGS[@]}" -o "$STAGE_DIR/bin/cxy-lsp" tools/cxy-lsp.cxy
fi
CXY_STDLIB_DIR="$ROOT_DIR" CXY_RT_LIB_DIR="$STAGE_DIR/lib" \
    "$STAGE_DIR/bin/cxy" build --plugin plugins/regex.cxy -o "$STAGE_DIR/lib/cxy/plugins/regex"
CXY_STDLIB_DIR="$ROOT_DIR" CXY_RT_LIB_DIR="$STAGE_DIR/lib" \
    "$STAGE_DIR/bin/cxy" build --plugin plugins/jsonrpc.cxy -o "$STAGE_DIR/lib/cxy/plugins/jsonrpc"
rm -f "$STAGE_DIR/bin/"*.c "$STAGE_DIR/lib/cxy/plugins/"*.c

echo "[4/6] Staging stdlib and support files..."
cp -R "$ROOT_DIR/stdlib" "$STAGE_DIR/lib/cxy/std/stdlib"
cp "$ROOT_DIR/tools/cxy_lldb.py" "$STAGE_DIR/share/cxy/cxy_lldb.py"
[ -f "$ROOT_DIR/LICENSE" ] && cp "$ROOT_DIR/LICENSE" "$STAGE_DIR/LICENSE"
[ -f "$ROOT_DIR/README.md" ] && cp "$ROOT_DIR/README.md" "$STAGE_DIR/README.md"

echo "[5/6] Smoke-testing staged install (zero CXY_* env vars)..."
SMOKE_DIR="$TMP_DIR/smoke"
mkdir -p "$SMOKE_DIR"

cat > "$SMOKE_DIR/smoke_plugin.cxy" <<'EOF'
import { Regex } from "stdlib/regex.cxy"
import plugin "regex" as regex

func main(): i32 {
    var rx = regex::compile("/cxy-[0-9]+/")
    println("install-smoke:", rx.isExactMatch("cxy-2026"))
    return 0
}
EOF

# Invoke via a symlink in another directory to verify realpath exe-relative lookup
ln -s "$STAGE_DIR/bin/cxy" "$SMOKE_DIR/cxy-symlink"
OUT="$(cd "$SMOKE_DIR" && env -u CXY_STDLIB_DIR -u CXY_PLUGINS_DIR -u CXY_RT_LIB_DIR -u CXY_MEMORY_TRACE_LIB_DIR -u CXY_ROOT \
    "$SMOKE_DIR/cxy-symlink" build -O 0 -o "$SMOKE_DIR/smoke_plugin" "$SMOKE_DIR/smoke_plugin.cxy" >/dev/null \
    && "$SMOKE_DIR/smoke_plugin")"
if [ "$OUT" != "install-smoke:true" ]; then
    echo "install: plugin smoke test failed (got: '$OUT')" >&2
    exit 1
fi

cat > "$SMOKE_DIR/smoke_trace.cxy" <<'EOF'
class Box {
    v: i32 = 0
    func `init`(x: i32) { v = x }
}
func main(): i32 {
    var b = Box(42)
    println("trace-smoke:", b.v)
    return 0
}
EOF

TRACE_OUT="$(cd "$SMOKE_DIR" && env -u CXY_STDLIB_DIR -u CXY_PLUGINS_DIR -u CXY_RT_LIB_DIR -u CXY_MEMORY_TRACE_LIB_DIR -u CXY_ROOT \
    "$STAGE_DIR/bin/cxy" build -O 0 --memory-trace -o "$SMOKE_DIR/smoke_trace" "$SMOKE_DIR/smoke_trace.cxy" >/dev/null \
    && "$SMOKE_DIR/smoke_trace")"
if [ "$TRACE_OUT" != "trace-smoke:42" ]; then
    echo "install: memory-trace smoke test failed (got: '$TRACE_OUT')" >&2
    exit 1
fi

if [ "$BUILD_LSP" -eq 1 ]; then
    env -u CXY_STDLIB_DIR -u CXY_PLUGINS_DIR -u CXY_RT_LIB_DIR -u CXY_MEMORY_TRACE_LIB_DIR -u CXY_ROOT \
        "$STAGE_DIR/bin/cxy-lsp" --help >/dev/null
fi

echo "[6/6] Installing into $PREFIX..."
if [ "$STAGE0_DETECTED" -eq 1 ] && [ "$MIGRATE_STAGE0" -eq 1 ]; then
    echo "  Archiving Stage 0: $PREFIX -> $STAGE0_ARCHIVE"
    mv "$PREFIX" "$STAGE0_ARCHIVE"
fi

mkdir -p \
    "$PREFIX/bin" \
    "$PREFIX/lib/cxy/plugins" \
    "$PREFIX/lib/cxy/std" \
    "$PREFIX/share/cxy"

if [ "$DO_BACKUP" -eq 1 ] && [ -f "$PREFIX/bin/cxy" ] && [ ! -L "$PREFIX/bin/cxy" ]; then
    cp -p "$PREFIX/bin/cxy" "$PREFIX/bin/cxy.prev"
fi

atomic_install() {
    local src="$1"
    local dst="$2"
    local mode="${3:-0755}"
    local tmp_dst="${dst}.tmp.$$"
    cp "$src" "$tmp_dst"
    chmod "$mode" "$tmp_dst"
    mv -f "$tmp_dst" "$dst"
}

atomic_install "$STAGE_DIR/bin/cxy" "$PREFIX/bin/cxy" 0755
if [ "$BUILD_LSP" -eq 1 ]; then
    atomic_install "$STAGE_DIR/bin/cxy-lsp" "$PREFIX/bin/cxy-lsp" 0755
fi
atomic_install "$STAGE_DIR/lib/$RT_LIB_NAME" "$PREFIX/lib/$RT_LIB_NAME" 0755
atomic_install "$STAGE_DIR/lib/$RT_TRACE_LIB_NAME" "$PREFIX/lib/$RT_TRACE_LIB_NAME" 0755
atomic_install "$STAGE_DIR/lib/libcxy-trace.a" "$PREFIX/lib/libcxy-trace.a" 0644
atomic_install "$STAGE_DIR/lib/cxy/plugins/regex" "$PREFIX/lib/cxy/plugins/regex" 0755
atomic_install "$STAGE_DIR/lib/cxy/plugins/jsonrpc" "$PREFIX/lib/cxy/plugins/jsonrpc" 0755
atomic_install "$STAGE_DIR/share/cxy/cxy_lldb.py" "$PREFIX/share/cxy/cxy_lldb.py" 0644
[ -f "$STAGE_DIR/LICENSE" ] && atomic_install "$STAGE_DIR/LICENSE" "$PREFIX/LICENSE" 0644
[ -f "$STAGE_DIR/README.md" ] && atomic_install "$STAGE_DIR/README.md" "$PREFIX/README.md" 0644

rm -rf "$PREFIX/lib/cxy/std/stdlib"
if [ "$SYMLINK_STDLIB" -eq 1 ]; then
    ln -s "$ROOT_DIR/stdlib" "$PREFIX/lib/cxy/std/stdlib"
else
    cp -R "$STAGE_DIR/lib/cxy/std/stdlib" "$PREFIX/lib/cxy/std/stdlib"
fi

# Install isolated Stage 0 wrapper whenever ~/.cxy0/bin/cxy exists
if [ -x "$STAGE0_ARCHIVE/bin/cxy" ]; then
    cat > "$PREFIX/bin/cxy0.tmp.$$" <<EOF
#!/bin/sh
export CXY_ROOT="$STAGE0_ARCHIVE"
exec "$STAGE0_ARCHIVE/bin/cxy" "\$@"
EOF
    chmod 0755 "$PREFIX/bin/cxy0.tmp.$$"
    mv -f "$PREFIX/bin/cxy0.tmp.$$" "$PREFIX/bin/cxy0"
fi

echo ""
echo "Installed cxy-cxy into $PREFIX:"
echo "  compiler: $PREFIX/bin/cxy"
[ "$BUILD_LSP" -eq 1 ] && echo "  lsp:      $PREFIX/bin/cxy-lsp"
[ -x "$PREFIX/bin/cxy0" ] && echo "  stage0:   $PREFIX/bin/cxy0 (-> $STAGE0_ARCHIVE)"
echo "  stdlib:   $PREFIX/lib/cxy/std/stdlib"
echo "  plugins:  $PREFIX/lib/cxy/plugins/{regex,jsonrpc}"
echo "  runtime:  $PREFIX/lib/{$RT_LIB_NAME,$RT_TRACE_LIB_NAME,libcxy-trace.a}"

case ":$PATH:" in
    *":$PREFIX/bin:"*) ;;
    *)
        echo ""
        echo "Note: $PREFIX/bin is not currently on PATH. Add:"
        echo "  export PATH=\"$PREFIX/bin:\$PATH\""
        ;;
esac
