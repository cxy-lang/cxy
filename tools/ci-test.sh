#!/usr/bin/env bash
set -euo pipefail

# Run the full self-hosted compiler verification suite in CI.
# Expects .cxy/build/cxy (stage1) to already exist (via tools/bootstrap.sh).

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
cd "$ROOT_DIR"

STAGE1="${1:-.cxy/build/cxy}"
STAGE0_DIR="${STAGE0_DIR:-../cxy}"
STAGE0_ABS="$(cd "$STAGE0_DIR" && pwd)"
export CXY_STDLIB_DIR="${CXY_STDLIB_DIR:-$STAGE0_ABS/src/cxy}"

if [ -f /etc/alpine-release ] && [ -z "${CXY_OS:-}" ]; then
    export CXY_OS="__ALPINE__"
fi

if [ ! -x "$STAGE1" ]; then
    echo "ci-test: stage1 compiler not found: $STAGE1" >&2
    exit 1
fi

echo "=== 1. Build cxy-lsp ==="
"$STAGE1" build -O 0 tools/cxy-lsp.cxy -o .cxy/build/cxy-lsp

echo "=== 2. Build compiler plugins (regex, jsonrpc) ==="
mkdir -p .cxy/build/plugins
"$STAGE1" build --plugin plugins/regex.cxy -o .cxy/build/plugins/regex
"$STAGE1" build --plugin plugins/jsonrpc.cxy -o .cxy/build/plugins/jsonrpc

echo "=== 3. 3-stage self-hosting fixpoint verification ==="
./tools/fixpoint.sh "$STAGE1"

echo "=== 4. IR lower / codegen / runtime spec (lower.spec.cxy) ==="
if [ ! -f .cxy/build/libcxy-trace.a ] && [ -f "$STAGE0_ABS/src/cxy/stdlib/trace/mem.c" ]; then
    cc -std=gnu11 -O2 -c "$STAGE0_ABS/src/cxy/stdlib/trace/coro.c" -o .cxy/build/trace_coro.o
    cc -std=gnu11 -O2 -c "$STAGE0_ABS/src/cxy/stdlib/trace/mem.c" -o .cxy/build/trace_mem.o
    ar rcs .cxy/build/libcxy-trace.a .cxy/build/trace_coro.o .cxy/build/trace_mem.o
    rm -f .cxy/build/trace_coro.o .cxy/build/trace_mem.o
fi
"$STAGE1" test src/ir/lower.spec.cxy

echo "=== 5. Unit test suites ==="
for spec in \
    src/ir/mem.cxy \
    src/package/cxyfile.cxy \
    src/ai/packages.cxy \
    src/ai/scan.cxy \
    src/driver/log.cxy \
    src/driver/ai-output.spec.cxy \
    src/plugin/host.cxy \
    src/utils/async-cmd.cxy \
    src/utils/wait-lock.cxy \
    src/utils/mem-client.cxy \
    src/utils/mem-snapshot.cxy \
    src/utils/mem-report.cxy \
    src/lint/lint.spec.cxy \
    src/fmt/fmt.spec.cxy \
    tools/snap-test.cxy
do
    echo "--- $spec ---"
    "$STAGE1" test "$spec"
done

echo "=== 6. Snapshot test suite (tests/) ==="
"$STAGE1" build -O 0 tools/snap-test.cxy -o .cxy/build/snap-test
.cxy/build/snap-test --cxy "$STAGE1" --stdlib "$CXY_STDLIB_DIR" -j 4

echo "=== 7. Differential test suite (when Stage 0 is available) ==="
if command -v cxy >/dev/null 2>&1; then
    cxy package build diff-test
    .cxy/build/diff-test
else
    echo "Skipping diff-test (no Stage 0 'cxy' on PATH; bootstrapped from C seed)"
fi

echo "=== ALL CI CHECKS PASSED ==="
