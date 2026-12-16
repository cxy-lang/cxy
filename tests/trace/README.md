# Memory trace tests

Build each program with `--memory-trace`, query it over the trace socket with
`cxy utils mem`, and compare the normalized output with a snapshot.

Through the pure-Cxy snapshot runner ([tools/snap-test.cxy](../../tools/snap-test.cxy),
configured by `suite.yaml` with `trace: true`):

```
.cxy/build/snap-test --cxy .cxy/build/cxy --filter trace/ tests           # all trace tests
.cxy/build/snap-test --cxy .cxy/build/cxy --filter trace/programs/threads tests
.cxy/build/snap-test --cxy .cxy/build/cxy -u --filter trace/ tests        # rewrite snapshots
```

## Layout

- `programs/<name>.cxy`: workload. Calls `waitForHarness()` (from `_harness.cxy`)
  when the state to inspect is reached. It prints `READY`, then blocks on stdin.
- `programs/<name>.cmds`: one query per line, sent in order. `@next` releases the
  program to its next `waitForHarness()`. `@release` does the same without waiting,
  so the next query runs while the program works (a worker that starts at the
  release, for `analyze --watch`). `@mask` makes every number in the output of the
  next query `N`, for output that depends on timing. `#` starts a comment. In a query,
  `<live:N>` is replaced by the address of the Nth allocation of `list` (1 is the
  most recent), so commands that take a pointer can be tested.
- No `.cmds` file: the program runs to completion and its output (the exit leak
  report) is snapshotted.
- `programs/__snapshots/<name>.txt`: normalized output. Addresses become `PTR`, stack
  frames and repository paths are removed or replaced.

Files starting with `_` are helpers, not tests (`snap-test` skips every `_*.cxy` file).
