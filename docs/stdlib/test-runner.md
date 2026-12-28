# Pluggable Test Runner & Reporters (`stdlib/test-runner.cxy`)

`stdlib/test-runner.cxy` implements Cxy's pluggable standard library test runner with five built-in reporters (`default`, `tap`, `ndjson`, `json`, and `junit`) plus the `TestReporter` interface and `BaseTestReporter` base class for building custom test runners.

## CLI Usage

The compiler activates `stdlib/test-runner.cxy` automatically when you pass `--reporter` or `--runner` to `cxy test`:

```sh
# Built-in reporters
cxy test --reporter=tap my_tests.cxy
cxy test --reporter=ndjson my_tests.cxy
cxy test --reporter=json my_tests.cxy
cxy test --reporter=junit my_tests.cxy

# Custom test runner module exporting runTests(...)
cxy test --runner ./my-runner.cxy my_tests.cxy
```

When running a compiled test binary directly, `runTests` selects the reporter from the `CXY_TEST_REPORTER` environment variable (`tap`, `ndjson` / `jsonl`, `json`, `junit`, or human-readable default if unset).

---

## Built-in Reporters

| Class | `CXY_TEST_REPORTER` | Output Format & Behavior |
|---|---|---|
| `DefaultReporter` | *(default)* | Human-readable checkmarks (`✓`/`✗`) and summary. Automatically disables ANSI colors when `NO_COLOR` or `CXY_AI` (non-`0`) is set; toggleable via `useColor: bool`. |
| `TapReporter` | `tap` | TAP version 14 (`TAP version 14`, `1..N`, `ok`/`not ok`, YAML failure diagnostics, `Bail out!` on fixture failure). Flushes after each event. |
| `NdjsonReporter` | `ndjson`, `jsonl` | Live streaming JSON Lines (`suite_start`, `case_start`, `case_pass`, `case_fail`, `fixture_fail`, `suite_end`) flushed immediately for IDE/tooling integration (parsable with [`stdlib/ndstream.cxy`](ndstream.md)). |
| `JsonReporter` | `json` | Single JSON suite object on stdout (`file`, `passed`, `failed`, `total`, `duration_ms`, `cases`, plus `fixture_error` / `fixture_errors` on fixture failures). |
| `JunitReporter` | `junit` | JUnit `<testsuite>` XML document with `<testcase>` and `<failure>` elements, stripping illegal XML 1.0 control characters. |

> **Stdout isolation:** Structured reporters (`TapReporter`, `NdjsonReporter`, `JsonReporter`, `JunitReporter`) capture `stdout` during test execution so debug prints inside test cases do not corrupt machine-readable output, and restore `stdout` in both `onSuiteEnd` and `deinit`.

---

## Writing a Custom Reporter / Runner

Subclass `BaseTestReporter` (or implement `TestReporter`) and call `runTestsWith` from an `@used pub func runTests(...)` entry point:

```cxy
import { BaseTestReporter, runTestsWith } from "stdlib/test-runner.cxy"

class SummaryReporter : BaseTestReporter {
    func `init`() { super() }

    @override
    func onCaseFail(
        index: u64,
        name: strview,
        durationMs: u64,
        errorName: strview,
        errorMsg: strview
    ): void {
        stderr << "[FAIL #" << index << "] " << name << " (" << durationMs << "ms): "
               << errorName << ": " << errorMsg << "\n"
    }

    @override
    func onSuiteEnd(file: strview, passed: u64, failed: u64, total: u64, durationMs: u64): void {
        println(file, ": ", passed, "/", total, " passed in ", durationMs, "ms")
    }
}

@used
pub func runTests(
    args: [string],
    testFile: string,
    tests: [(string, func() -> !void, u8)]
): i32 {
    var reporter = SummaryReporter()
    return runTestsWith(args, testFile, tests, reporter)
}
```

---

## API Reference

### `TestReporter` Interface & `BaseTestReporter`

`BaseTestReporter :: TestReporter` provides empty `virtual` implementations of every hook so subclasses only override what they need.

| Method | Signature | Description |
|---|---|---|
| `onSuiteStart` | `func onSuiteStart(file: strview, total: u64): void` | Called once before fixtures and cases run (`total` counts test cases, excluding fixtures). |
| `onCaseStart` | `func onCaseStart(index: u64, name: strview): void` | Called immediately before each test case (`index` is 1-based). |
| `onCasePass` | `func onCasePass(index: u64, name: strview, durationMs: u64): void` | Called when a test case succeeds. |
| `onCaseFail` | `func onCaseFail(index: u64, name: strview, durationMs: u64, errorName: strview, errorMsg: strview): void` | Called when a test case raises an exception or failed assertion. |
| `onFixtureFail` | `func onFixtureFail(phase: strview, errorName: strview, errorMsg: strview): void` | Called when a `before-all` or `after-all` fixture fails. |
| `onSuiteEnd` | `func onSuiteEnd(file: strview, passed: u64, failed: u64, total: u64, durationMs: u64): void` | Called once after all cases and teardown fixtures finish. |

### Runner Functions

| Function | Signature | Description |
|---|---|---|
| `runTestsWith[R]` | `pub func runTestsWith[R](args: [string], testFile: string, tests: [(string, func() -> !void, u8)], reporter: R): i32` | Executes `before-all` fixtures (`kind == 0x1`), test cases (`kind == 0`), and `after-all` fixtures (`kind == 0x2`) with `reporter`. Skips test cases if `before-all` fails, always runs `after-all`, and returns `0` on full success or `-1` on any failure. |
| `runTests` | `@used pub func runTests(args: [string], testFile: string, tests: [(string, func() -> !void, u8)]): i32` | Compiler test-runner entry point; selects a built-in reporter via `CXY_TEST_REPORTER` and delegates to `runTestsWith`. |
