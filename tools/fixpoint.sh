#!/usr/bin/env bash
set -euo pipefail

# 3-stage self-hosting fixpoint verification (stage1 -> stage2 -> stage3):
#   stage1 (built by stage0 or passed as $1) compiles main.cxy -> stage2 + stage2.c
#   stage2 compiles main.cxy -> stage3 + stage3.c
#   Asserts stage2.c == stage3.c byte-for-byte (0 bytes diff) and smoke-tests stage3.

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
export CXY_STDLIB_DIR="${CXY_STDLIB_DIR:-$ROOT_DIR}"

STAGE1="${1:-.cxy/build/cxy}"
ENTRY="${2:-main.cxy}"

if [ ! -x "$STAGE1" ]; then
    echo "fixpoint: stage1 compiler not found or not executable: $STAGE1" >&2
    exit 1
fi

TMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/cxy-fixpoint.XXXXXX")"
trap 'rm -rf "$TMP_DIR"' EXIT

echo "[1/4] stage1 ($STAGE1) -> stage2 binary + stage2.c"
"$STAGE1" build -O 0 -o "$TMP_DIR/stage2" "$ENTRY"
"$STAGE1" dev --last-stage=Codegen -o "$TMP_DIR/stage2.c" "$ENTRY"

echo "[2/4] stage2 -> stage3 binary + stage3.c"
"$TMP_DIR/stage2" build -O 0 -o "$TMP_DIR/stage3" "$ENTRY"
"$TMP_DIR/stage2" dev --last-stage=Codegen -o "$TMP_DIR/stage3.c" "$ENTRY"

echo "[3/4] comparing stage2.c vs stage3.c"
LINE_COUNT="$(wc -l < "$TMP_DIR/stage3.c" | tr -d '[:space:]')"
BYTE_COUNT="$(wc -c < "$TMP_DIR/stage3.c" | tr -d '[:space:]')"
if ! cmp -s "$TMP_DIR/stage2.c" "$TMP_DIR/stage3.c"; then
    echo "FAIL: stage2.c and stage3.c differ!" >&2
    diff -u "$TMP_DIR/stage2.c" "$TMP_DIR/stage3.c" | head -n 60 >&2
    exit 1
fi

if command -v shasum >/dev/null 2>&1; then
    HASH="$(shasum -a 256 "$TMP_DIR/stage3.c" | awk '{print $1}')"
elif command -v sha256sum >/dev/null 2>&1; then
    HASH="$(sha256sum "$TMP_DIR/stage3.c" | awk '{print $1}')"
else
    HASH="n/a"
fi

echo "[4/4] smoke-testing stage3 binary (mem.cxy tests + regex plugin build)"
"$TMP_DIR/stage3" test src/ir/mem.cxy
"$TMP_DIR/stage3" build --plugin plugins/regex.cxy -o "$TMP_DIR/regex"

echo "PASS: 3-stage fixpoint verified ($LINE_COUNT lines, $BYTE_COUNT bytes, 0 bytes diff, sha256:$HASH)"
