# regex-test-suite

Conformance and regression suite for `stdlib/regex.cxy` (Pike VM engine).

- `cases/<ID>/name`: the case title.
- `cases/<ID>/case.json`: test specification (`pattern`, optional `flags`, optional `error: true`, and `tests` assertions).
- `runner.cxy`: runs every case and prints `PASS <id>: <name>` / `FAIL <id>: <name>`.
- `__snapshots/runner.out`: expected snapshot output (`tests/runner.sh -u` to update).

Run from the build directory:

    ../tests/runner.sh -f regex-suite
    # or directly
    ./cxy dev --stdlib ../src/cxy -o /tmp/regex-suite ../tests/regex-suite/runner.cxy && /tmp/regex-suite ../tests/regex-suite/cases -v
