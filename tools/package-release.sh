#!/usr/bin/env bash
set -euo pipefail

# Build, verify, and package release artifacts for cxy-cxy:
#   - dist/cxy-<version>-<target>.tar.gz  (bin/, lib/, lib/cxy/{std,plugins}, share/cxy/)
#   - dist/cxy-<version>-<target>.c.gz    (self-hosted stage3 C bootstrap seed)
#   - dist/SHA256SUMS.<target>            (SHA-256 checksums)
#
# Usage:
#   ./tools/package-release.sh <version> <target> [dist-dir] [stage1-bin]

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$ROOT_DIR"

VERSION="${1:?usage: package-release.sh <version> <target> [dist-dir] [stage1-bin]}"
TARGET="${2:?usage: package-release.sh <version> <target> [dist-dir] [stage1-bin]}"
DIST_DIR="${3:-dist}"
STAGE1="${4:-.cxy/build/cxy}"

if [ ! -x "$STAGE1" ]; then
    echo "package-release: compiler not found: $STAGE1" >&2
    exit 1
fi

STDLIB_ROOT="${CXY_STDLIB_DIR:-$ROOT_DIR}"
if [ ! -d "$STDLIB_ROOT/stdlib" ]; then
    echo "package-release: stdlib directory not found under $STDLIB_ROOT" >&2
    exit 1
fi

export CXY_STDLIB_DIR="$STDLIB_ROOT"
if [ -f /etc/alpine-release ] && [ -z "${CXY_OS:-}" ]; then
    export CXY_OS="__ALPINE__"
fi

mkdir -p "$DIST_DIR"
DIST_ABS="$(cd "$DIST_DIR" && pwd)"

TMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/cxy-release.XXXXXX")"
trap 'rm -rf "$TMP_DIR"' EXIT

PREFIX="cxy-${VERSION}-${TARGET}"
STAGE_DIR="$TMP_DIR/$PREFIX"
mkdir -p \
    "$STAGE_DIR/bin" \
    "$STAGE_DIR/lib/cxy/plugins" \
    "$STAGE_DIR/lib/cxy/std" \
    "$STAGE_DIR/share/cxy"

echo "[1/6] Building shared runtime and trace libraries..."
UNAME_S="$(uname -s)"
cc -std=gnu11 -O2 -g -fPIC -c "$STDLIB_ROOT/stdlib/trace/coro.c" -o "$TMP_DIR/trace_coro.o"
cc -std=gnu11 -O2 -g -fPIC -c "$STDLIB_ROOT/stdlib/trace/mem.c" -o "$TMP_DIR/trace_mem.o"
ar rcs "$STAGE_DIR/lib/libcxy-trace.a" "$TMP_DIR/trace_coro.o" "$TMP_DIR/trace_mem.o"

if [ "$UNAME_S" = "Darwin" ]; then
    cc -O2 -shared -fPIC -Wall -Wextra src/runtime/cxy_rt.c \
        -Wl,-install_name,@rpath/libcxy-rt.dylib \
        -o "$STAGE_DIR/lib/libcxy-rt.dylib"
    cc -O2 -g -shared -fPIC -DENABLE_MEMORY_TRACE -Wall -Wextra src/runtime/cxy_rt.c \
        -Wl,-force_load,"$STAGE_DIR/lib/libcxy-trace.a" -Wl,-undefined,dynamic_lookup \
        -Wl,-install_name,@rpath/libcxy-rt-trace.dylib \
        -o "$STAGE_DIR/lib/libcxy-rt-trace.dylib"
else
    cc -O2 -shared -fPIC -Wall -Wextra src/runtime/cxy_rt.c \
        -Wl,-soname,libcxy-rt.so \
        -o "$STAGE_DIR/lib/libcxy-rt.so"
    cc -O2 -g -shared -fPIC -DENABLE_MEMORY_TRACE -Wall -Wextra src/runtime/cxy_rt.c \
        -Wl,--whole-archive "$STAGE_DIR/lib/libcxy-trace.a" -Wl,--no-whole-archive \
        -Wl,-soname,libcxy-rt-trace.so \
        -o "$STAGE_DIR/lib/libcxy-rt-trace.so"
fi

echo "[2/6] Building self-hosted stage2 (-O2) -> stage3 (-O2, --shared-rt) release compiler..."
"$STAGE1" build -O 2 -o "$TMP_DIR/stage2" main.cxy
CXY_RT_LIB_DIR="$STAGE_DIR/lib" "$TMP_DIR/stage2" build -O 2 --shared-rt -o "$STAGE_DIR/bin/cxy" main.cxy

echo "[3/6] Building cxy-lsp (-O2) and compiler plugins..."
CXY_RT_LIB_DIR="$STAGE_DIR/lib" "$STAGE_DIR/bin/cxy" build -O 2 --shared-rt -o "$STAGE_DIR/bin/cxy-lsp" tools/cxy-lsp.cxy
CXY_RT_LIB_DIR="$STAGE_DIR/lib" "$STAGE_DIR/bin/cxy" build --plugin plugins/regex.cxy -o "$STAGE_DIR/lib/cxy/plugins/regex"
CXY_RT_LIB_DIR="$STAGE_DIR/lib" "$STAGE_DIR/bin/cxy" build --plugin plugins/jsonrpc.cxy -o "$STAGE_DIR/lib/cxy/plugins/jsonrpc"
rm -rf "$STAGE_DIR/bin/"*.c "$STAGE_DIR/bin/"*.shards "$STAGE_DIR/lib/cxy/plugins/"*.c "$STAGE_DIR/lib/cxy/plugins/"*.shards

echo "[4/6] Staging stdlib, LLDB helper, and docs..."
cp -R "$STDLIB_ROOT/stdlib" "$STAGE_DIR/lib/cxy/std/stdlib"
cp tools/cxy_lldb.py "$STAGE_DIR/share/cxy/cxy_lldb.py"
[ -f LICENSE ] && cp LICENSE "$STAGE_DIR/LICENSE"
[ -f README.md ] && cp README.md "$STAGE_DIR/README.md"

echo "[5/6] Generating release tarball and C bootstrap seed..."
TARBALL="$DIST_ABS/${PREFIX}.tar.gz"
SEED_GZ="$DIST_ABS/${PREFIX}.c.gz"

tar -C "$TMP_DIR" -czf "$TARBALL" "$PREFIX"

"$STAGE_DIR/bin/cxy" dev --last-stage=Codegen -o "$TMP_DIR/${PREFIX}.c" main.cxy
gzip -9 -c "$TMP_DIR/${PREFIX}.c" > "$SEED_GZ"

echo "[6/6] Smoke-testing extracted tarball and C seed..."
SMOKE_DIR="$TMP_DIR/smoke"
mkdir -p "$SMOKE_DIR"
if ! tar -C "$SMOKE_DIR" -xzf "$TARBALL" 2>/dev/null; then
    # Fallback for GNU tar 1.35 openat2 ENOSYS under Rosetta x86_64 emulation
    python3 -c 'import sys, tarfile; tarfile.open(sys.argv[1]).extractall(sys.argv[2])' "$TARBALL" "$SMOKE_DIR"
fi
EXT_ROOT="$SMOKE_DIR/$PREFIX"

cat > "$SMOKE_DIR/hello.cxy" <<'EOF'
import { Regex } from "stdlib/regex.cxy"
import plugin "regex" as regex

func main(): i32 {
    var rx = regex::compile("/cxy-[0-9]+/")
    println("release-smoke:", rx.isExactMatch("cxy-2026"))
    return 0
}
EOF

OUT="$(env -u CXY_STDLIB_DIR -u CXY_PLUGINS_DIR -u CXY_RT_LIB_DIR \
    CXY_ROOT="$EXT_ROOT" \
    "$EXT_ROOT/bin/cxy" build -O 0 -o "$SMOKE_DIR/hello" "$SMOKE_DIR/hello.cxy" >/dev/null \
    && "$SMOKE_DIR/hello")"
if [ "$OUT" != "release-smoke:true" ]; then
    echo "package-release: tarball smoke test failed (got: '$OUT')" >&2
    exit 1
fi
"$EXT_ROOT/bin/cxy-lsp" --help >/dev/null

# Smoke-test compiling the generated .c.gz seed with plain cc
CC_FLAGS=(-std=gnu11 -O0 -w "-I${STDLIB_ROOT}/stdlib/native")
LD_FLAGS=(-lm -lpthread)
[ -n "${CXY_OS:-}" ] && CC_FLAGS+=("-D${CXY_OS}")
[ "$UNAME_S" = "Linux" ] && LD_FLAGS+=(-ldl)

gzip -dc "$SEED_GZ" > "$SMOKE_DIR/seed.c"
cc "${CC_FLAGS[@]}" \
    "$SMOKE_DIR/seed.c" \
    .cxy/build/embedded.c \
    src/plugin/dl_shim.c \
    "$STDLIB_ROOT/stdlib/native/evloop/ae.c" \
    "$STDLIB_ROOT/stdlib/native/nos.c" \
    "$STDLIB_ROOT/stdlib/native/sysinfo.c" \
    "$STDLIB_ROOT/stdlib/native/regex/compiler.c" \
    "${LD_FLAGS[@]}" \
    -o "$SMOKE_DIR/cxy-seed-smoke"
"$SMOKE_DIR/cxy-seed-smoke" --help >/dev/null

# Write per-target SHA-256 checksums
(
    cd "$DIST_ABS"
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "${PREFIX}.tar.gz" "${PREFIX}.c.gz" > "SHA256SUMS.${TARGET}"
    else
        shasum -a 256 "${PREFIX}.tar.gz" "${PREFIX}.c.gz" > "SHA256SUMS.${TARGET}"
    fi
)

echo "Release artifacts ready in $DIST_DIR:"
ls -lh "$TARBALL" "$SEED_GZ" "$DIST_ABS/SHA256SUMS.${TARGET}"
