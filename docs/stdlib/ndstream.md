# Newline-Delimited Streams & NDJSON (`stdlib/ndstream.cxy`)

`stdlib/ndstream.cxy` provides a pure, non-blocking newline-delimited framing and NDJSON parser (`NdStream`) decoupled from I/O. Callers own their transport (sockets, pipes, files, or coroutine loops) and push raw byte chunks into `feed(...)`.

## Overview

- **Pure state machine** — No sockets or file descriptors; works identically over async coroutines, `FileInputStream`, TCP/Unix sockets, or in-memory buffers.
- **O(N) incremental scanning** — Tracks an advancing scan cursor across arbitrary chunk splits so every byte is scanned at most once.
- **In-place compaction** — Reclaims consumed prefix bytes without reallocating capacity.
- **Safe resource caps** — Enforces `maxLineBytes` (default 1 MiB) and optional `maxBufferBytes` with rollback on oversized `feed(...)`, plus split-`\r\n` boundary handling.
- **Typed & dynamic NDJSON** — Parses lines directly into `@json` structs via `nextJson[T]()` / `finishJson[T]()` or dynamic `Value` via `nextValue()` / `finishValue()`.

---

## Quick Start

```cxy
import { NdStream, writeJson, writeLine } from "stdlib/ndstream.cxy"

@json
struct Event {
    kind: String = String("")
    seq: i64 = 0
}

func main(): !void {
    // 1. Write newline-delimited JSON
    var wire = String()
    var e1 = Event{ kind: String("start"), seq: 1 }
    var e2 = Event{ kind: String("done"), seq: 2 }
    writeJson(&wire, &e1)
    writeJson(&wire, &e2)

    // 2. Feed arbitrary chunks and drain complete records
    var stream = NdStream()
    var v = wire.view()
    var pos = 0`u64
    while pos < v.size() {
        var step = pos + 7 < v.size() ? 7`u64 : (v.size() - pos)
        stream.feed(v.substr(pos, <i64>step))
        pos += step

        while true {
            var ev = stream.nextJson[Event]()
            if !ev { break }
            println((*ev).kind, " #", (*ev).seq)
        }
    }

    // 3. Flush any trailing unterminated record at EOF
    if var tail = stream.finishJson[Event]() {
        println("tail: ", (*tail).kind)
    }
}
```

### Preserving Blank Lines (SSE / Raw Text Protocols)

Pass `skipEmpty: false` when blank lines are significant (such as Server-Sent Events event boundaries or raw line protocols):

```cxy
import { NdStream, DEFAULT_MAX_LINE_BYTES } from "stdlib/ndstream.cxy"

var stream = NdStream(DEFAULT_MAX_LINE_BYTES, skipEmpty: false, maxBufferBytes: 65536)
stream.feed("data: hello\n\n".s)

var line1 = stream.nextLine() // "data: hello"
var line2 = stream.nextLine() // "" (preserved blank separator)
```

---

## API Reference

### Constants & Exceptions

| Symbol | Signature / Value | Description |
|---|---|---|
| `DEFAULT_MAX_LINE_BYTES` | `pub const DEFAULT_MAX_LINE_BYTES: u64 = 1048576` | Default maximum single line length (1 MiB). |
| `NdStreamError` | `pub exception NdStreamError(msg: String)` | Raised when a line exceeds `maxLineBytes` or buffered data would exceed `maxBufferBytes`. |

### `NdStream`

| Method | Signature | Description |
|---|---|---|
| `NdStream(...)` | `func init(maxLineBytes: u64 = DEFAULT_MAX_LINE_BYTES, skipEmpty: bool = true, maxBufferBytes: u64 = 0)` | Constructs a stream buffer. Set `maxLineBytes = 0` for unlimited line length, `skipEmpty = false` to preserve blank lines, and `maxBufferBytes > 0` to cap total unconsumed bytes. |
| `feed` | `func feed(chunk: strview): !void` | Appends bytes from `chunk`. Raises `NdStreamError` without mutating prior buffered state if `maxBufferBytes` or `maxLineBytes` is exceeded. |
| `nextLineView` | `func nextLineView(): !strview?` | Returns a zero-copy `strview` of the next complete line (stripping `\r\n` / `\n`), or `null` if incomplete. **Invalidated by the next `feed`, `nextLine*`, `reset`, or `clear`.** |
| `nextLine` | `func nextLine(): !String?` | Returns an owned `String` for the next complete line, or `null` if incomplete. |
| `finishLineView` | `func finishLineView(): !strview?` | Flushes any trailing unterminated line at EOF as a zero-copy `strview`, or `null` if empty. |
| `finishLine` | `func finishLine(): !String?` | Flushes any trailing unterminated line at EOF as an owned `String`, or `null` if empty. |
| `nextJson[T]` | `func nextJson[T](): !T?` | Parses the next complete line as JSON of type `T`, returning `null` if incomplete. |
| `nextValue` | `func nextValue(): !Value?` | Parses the next complete line as a dynamic `Value`, returning `null` if incomplete. |
| `finishJson[T]` | `func finishJson[T](): !T?` | Parses any trailing unterminated EOF line as JSON of type `T`, or `null` if empty. |
| `finishValue` | `func finishValue(): !Value?` | Parses any trailing unterminated EOF line as a dynamic `Value`, or `null` if empty. |
| `bufferedBytes` | `const func bufferedBytes(): u64` | Number of unconsumed bytes currently held in the internal buffer. |
| `reset` | `func reset(): void` | Clears logical contents and cursors while retaining allocated buffer capacity. |
| `clear` | `func clear(): void` | Releases internal buffer memory and resets all cursors. |

### Output Helpers

| Function | Signature | Description |
|---|---|---|
| `writeLine` | `pub func writeLine(os: &OutputStream, line: strview): void` | Writes `line` followed by `"\n"` to `os`. |
| `writeJson[T]` | `pub func writeJson[T](os: &OutputStream, val: &const T): void` | Serializes `val` as compact single-line JSON followed by `"\n"` to `os`. |
