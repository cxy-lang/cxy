# Time, Paths, Logging & Dotenv

Everyday system and application utilities in the Cxy standard library:

- **`stdlib/time.cxy`** — UTC timestamps (`Time`), typed duration units (`Years`..`Millis`), calendar helpers, and `strftime`/`strptime` formatting.
- **`stdlib/path.cxy`** — Owned `Path` type with `/` joining, polymorphic `PathLike`, filesystem queries, directory traversal, and recursive creation/removal.
- **`stdlib/log.cxy`** — Timestamped leveled logging macros (`TRC!`..`ERR!`, `TRC1!`..`TRC3!`) with runtime level and output stream control.
- **`stdlib/dotenv.cxy`** — `.env` parser and typed configuration store with `${VAR}` / `${VAR:-default}` expansion and OS environment fallback.

---

## Time & Durations (`stdlib/time.cxy`)

`stdlib/time.cxy` models UTC timestamps at 1-second resolution (`Time`) backed by `time_t` and `gmtime_r`/`timegm`, alongside strongly typed duration structs (`Years`, `Months`, `Days`, `Hours`, `Minutes`, `Seconds`, `Millis`).

### Quick Start

```cxy
import {
    Time, Days, Hours, Minutes, FmtTime,
    DATE_FMT, now, today, tomorrow
} from "stdlib/time.cxy"

func main() {
    var meeting = Time.fromDateTime(2026, 12, 16, 10, 30, 0)
    var reminder = meeting - Minutes{value: 15}
    var followUp = meeting + Days{value: 2} + Hours{value: 1}

    println("ISO date:  ", meeting.formatDate())
    println("DateTime:  ", meeting.formatDateTime())
    println("Custom:    ", f"{FmtTime(&reminder, DATE_FMT!)}")
    println("HTTP/str:  ", followUp)

    var elapsed = now() - today()
    println("Seconds since midnight UTC: ", elapsed.value)
    println("Hours until tomorrow UTC:   ", ((tomorrow() - now()) as Hours).value)
}
```

### Format Macros, Enums & Module Helpers

| Symbol | Definition / Signature | Description |
|---|---|---|
| `HTTP_TIME_FMT!` | `"%a, %d %b %Y %T GMT"` | Default format for `Time.str` and `Time(str, fmt)`. |
| `LOG_TIME_FMT!` | `"%Y-%m-%d %H:%M:%S"` | Format used by `stdlib/log.cxy`. |
| `DATE_FMT!` / `TIME_FMT!` / `DATETIME_FMT!` | `"%Y-%m-%d"` / `"%H:%M:%S"` / `"%Y-%m-%d %H:%M:%S"` | ISO-like date and time formats. |
| `time_t` | `pub type time_t` | Platform Unix timestamp type (seconds since 1970-01-01 00:00:00 UTC). |
| `DayOfWeek` | `Sunday = 0` .. `Saturday = 6` | Enum matching C `tm.tm_wday` (streams as English day name). |
| `Month` | `January = 1` .. `December = 12` | 1-based calendar month enum (streams as English month name). |
| `now()` / `today()` | `func now(): Time` / `func today(): Time` | Current UTC time, or `00:00:00` UTC today. |
| `yesterday()` / `tomorrow()` | `func yesterday(): Time` / `func tomorrow(): Time` | `00:00:00` UTC of the previous or next calendar day. |
| `FmtTime` | `struct FmtTime { time: &Time, fmt: string }` | Stream-formatting wrapper for `f"{FmtTime(&t, fmt)}"` (`time` must outlive wrapper). |

### Duration Types

All seven duration structs — `Years`, `Months`, `Days`, `Hours`, `Minutes`, `Seconds`, and `Millis` — store `value: i64` and provide identical conversions, formatting (`"<value> <unit>(s)"`), and comparison operators (`==`, `!=`, `<`, `>`, `<=`, `>=`) against `i64` or any other duration unit:

```cxy
var d = Days{value: 2}
var hrs = d as Hours          // Hours{value: 48}
var raw = hrs as i64          // 48
var same = Hours{value: 24} == Days{value: 1} // true
```

> **Conversion rules:** Duration math uses fixed ratios (`1 year = 12 months = 365 days`, `1 month = 30 days`). Conversions to coarser units truncate toward zero (`Millis{value: 1500} as Seconds` is `Seconds{value: 1}`), and cross-unit comparisons convert the left operand to the right operand's unit.

### `Time` API Reference

| Category | Members |
|---|---|
| **Constructors** | `Time()` (current UTC), `Time(t: time_t)`, `Time(str: string, fmt: string = HTTP_TIME_FMT!)` |
| **Static factories** | `Time.fromDate(year, month, day)`, `Time.fromDateTime(year, month, day, hour, minute, second)`, `Time.daysInMonth(month, year)` |
| **Components (UTC)** | `timestamp(): time_t`, `year()`, `month(): Month`, `monthValue()` (`1..12`), `dayOfMonth()` (`1..31`), `dayOfWeek(): DayOfWeek`, `dayOfWeekValue()` (`0..6`), `hour()` (`0..23`), `minute()` (`0..59`), `second()` (`0..60`), `dayOfYear()` (`1..366`) |
| **Predicates** | `isWeekend()`, `isWeekday()`, `isLeapYear()`, `isToday()`, `isFuture()`, `isPast()`, `isSameDay(other: &const Time)` |
| **Boundaries** | `startOfDay()`, `endOfDay()`, `startOfMonth()`, `endOfMonth()`, `startOfYear()`, `endOfYear()` |
| **Formatting** | `format(fmt: string, os: &OutputStream)` (512-byte max), `formatDate()`, `formatTime()`, `formatDateTime()`, `str(os)` |
| **Arithmetic & Casts** | `t + Duration`, `t - Duration` (`Millis` truncates `value / 1000`), `t2 - t1 -> Seconds`, `t as Unit` (`Years`..`Millis` or `i64`), `<`, `>`, `<=`, `>=`, `==`, `!=` |

> **Note:** `Time(str, fmt)` parses via `strptime` + `timegm` without checking parse errors or zeroing unspecified `tm` fields.

---

## Filesystem Paths (`stdlib/path.cxy`)

`stdlib/path.cxy` provides an owned `Path` struct with `/` path joining and a `PathLike` union (`string | strview | String | Path`) accepted by all filesystem helper functions.

### Quick Start

```cxy
import {
    Path, PathLike, cwd, homedir, expand,
    exists, isfile, isdir, mkdirs, ls, getFileSize, absolute, remove
} from "stdlib/path.cxy"

func main(): !void {
    var base = cwd()
    var outDir = base / "build" / "artifacts"
    mkdirs(outDir)

    var cfg = expand("~/.config/myapp".s)
    println("config path: ", cfg, " (name: ", cfg.name(), ")")

    // Traverse directory entries; return false from callback to stop early
    ls(base, (entry: PathLike): bool => {
        if isfile(entry) {
            var size = getFileSize(entry) catch 0`u64
            println(entry, " (", size, " bytes)")
        }
        return true
    }, recursive: false)

    var canon = absolute(outDir)
    println("canonical: ", canon)
    remove(base / "build", recursive: true)
}
```

### `Path` Methods & Operators

| Member | Signature | Description |
|---|---|---|
| `DIR_SEPARATOR!` | `macro` (`"/"` on Unix, `"\\"` on Windows) | Platform directory separator. |
| `init` | `Path()`, `Path(string)`, `Path(String)`, `Path(strview)` | Constructs empty or initialized `Path` (`String` overload moves). |
| `/` | `const func /(suffix: strview \| string \| String): Path` | Joins `suffix` with `DIR_SEPARATOR!` (if not already trailing) and returns a new `Path`. |
| `s()` / `str()` | `const func s(): strview` / `const func str(): string` | Borrowed `strview` or NUL-terminated C `string` (bind temporary `Path`s to a `var` first!). |
| `name()` | `const func name(): strview` | Borrowed `strview` of the final component after the last separator. |
| `exists()` | `const func exists(): bool` | Checks `access(F_OK)` on the filesystem. |
| `empty()` / `size()` / `!!` | `const` queries | Empty check, byte length, and non-empty truthiness. |
| `==` / `!=` / `hash` / `str` | Operators | Compares against `Path`, `String`, `strview`, or `string`; FNV-1a hash; stream formatting. |

### Module Functions

| Function | Signature | Description |
|---|---|---|
| `PathLike` | `type PathLike = string \| strview \| String \| Path` | Union accepted by path utilities. |
| `cast[T]` | `func cast[T](path: &PathLike): T` | Converts `&PathLike` to `strview`, `String`, `Path`, or `string`. |
| `cwd` / `homedir` / `current` | `func cwd(): Path`, `func homedir(): Path`, `func current(): Path` | Working directory (up to 1024 B), user home (`HOME` / `getpwuid`), or call-site source path (`file!`). |
| `expand` | `func expand(path: PathLike): Path` | Expands leading `~` or `~/` to `homedir()`. |
| `exists` / `isfile` / `isdir` | `func ...(path: PathLike): bool` | Existence, regular-file, and directory checks (follows symlinks via `stat`). |
| `islink` | `func islink(path: PathLike): bool` | Intended symlink check — **note:** currently calls `stat` instead of `lstat` (always returns `false` on symlinks; use `os.lstat` directly). |
| `dirname` / `basename` | `func dirname(path: PathLike): PathLike` / `func basename(path: PathLike): PathLike` | Parent directory or final component (returns `Path` when a separator is found, else `path` unchanged). |
| `mkdir` | `func mkdir(path: PathLike, mode: u16 = 0o777): !void` | Creates one directory (expands `~`); raises `IOError` on failure. |
| `mkdirs` | `func mkdirs(path: PathLike, mode: u16 = 0o777): !void` | Creates directory and missing parents (`mkdir -p`, expands `~`); no-op if already exists. |
| `ls` | `func ls(path: PathLike, cb: func(path: PathLike) -> bool, recursive: bool = false): !void` | Iterates entries (skipping `.` and `..`); depth-first when `recursive == true`; return `false` to stop. |
| `isDirEmpty` | `func isDirEmpty(path: PathLike): !bool` | `true` if directory contains no entries other than `.` and `..`. |
| `remove` | `func remove(path: PathLike, recursive: bool = false): !void` | Removes file or directory (set `recursive: true` for non-empty directories); no-op if missing. |
| `getFileSize` | `func getFileSize(path: PathLike): !u64` | File size in bytes via `stat`; raises `IOError` on failure. |
| `absolute` | `func absolute(path: PathLike): !String` | Canonical absolute path via POSIX `realpath` (max 2048 bytes); path must exist on disk. |
| `withNullTermination` | `func withNullTermination[T](s: &const strview, fn: func(p: ^const char) -> T): T` | Calls `fn` with a NUL-terminated C pointer (copies into a 1024-byte stack buffer only when needed). |

---

## Leveled Logging (`stdlib/log.cxy`)

`stdlib/log.cxy` (module `logger`) provides timestamped, tagged logging macros writing to `stdout` by default in the format:

```text
2026-12-20 14:30:05 INF SERVER     listening on port 8080
```

Each line includes a UTC `LOG_TIME_FMT!` timestamp, 3-letter severity (`TRC`, `DBG`, `INF`, `WRN`, `ERR`), a 10-character fixed-width tag from `LOG_TAG`, and the streamed message.

### Quick Start

```cxy
import "stdlib/log.cxy"
import { FileOutputStream } from "stdlib/os.cxy"

const LOG_TAG = "SERVER" // required in caller scope (or @static field on a class)

func main(): !void {
    setLogLevel(Level.INFO)

    DBG!("hidden because level is INFO")
    INF!("listening on port " << 8080)
    WRN!("high latency: " << 420 << "ms")
    ERR!("request failed")

    // Optional: redirect log output to a file
    var logFile = FileOutputStream.open("app.log")
    setOutputStream(&&logFile)
    INF!("switched to file logging")
}
```

### API Reference

| Symbol | Kind / Signature | Description |
|---|---|---|
| `Level` | `enum Level { TRACE, DEBUG, INFO, WARNING, ERROR }` | Severity levels ordered from most verbose to most severe (`TRC`, `DBG`, `INF`, `WRN`, `ERR`). |
| `TRC!` / `DBG!` / `INF!` / `WRN!` / `ERR!` | `macro ...(MSG)` | Logs `MSG` (chainable with `<<`) if severity `>=` current runtime level. Requires `LOG_TAG` in scope. |
| `TRC1!` / `TRC2!` / `TRC3!` | `macro ...(MSG)` | Compile-time gated trace macros enabled when `CXY_TRACE_LEVEL` is `>= 1`, `>= 2`, or `3` (otherwise compile to no-ops). |
| `CXY_LOG_LEVEL` | compile-time macro (default `.TRACE`) | Default initial runtime log level before `setLogLevel` is called. |
| `setLogLevel` | `pub func setLogLevel(lvl: Level)` | Sets the global logger's minimum runtime severity level. |
| `setOutputStream` | `pub func setOutputStream(os: OutputStream)` | Replaces the global logger's output stream (takes ownership; defaults to `stdout`). |

---

## Dotenv Configuration (`stdlib/dotenv.cxy`)

`stdlib/dotenv.cxy` parses `.env` files into a typed key-value store (`DotEnv`) with `${VAR}` / `${VAR:-default}` variable expansion and transparent fallback to OS environment variables.

### Quick Start

```cxy
import { DotEnv, DotEnvError } from "stdlib/dotenv.cxy"

func main(): !void {
    // Load from a file (auto-resolves if path is omitted) or directly from a string
    var env = DotEnv.fromString(
        "# App settings\n"
        "HOST=localhost\n"
        "PORT=${APP_PORT:-8080}\n"
        "DEBUG=true\n"
        "API_URL=\"http://${HOST}:${PORT}/api\"\n"
        "RAW='${HOST}'\n".s
    )

    var host = env.get[strview]("HOST") ?: "127.0.0.1".s
    var port = env.get[i32]("PORT") ?: 3000
    var debug = env.get[bool]("DEBUG") ?: false
    var url = env.required("API_URL")

    println(url, " (debug=", debug, ", raw=", *env.get[strview]("RAW"), ")")
}
```

### `.env` Syntax & Path Resolution

- **Comments & whitespace:** Blank lines and lines starting with `#` are skipped; whitespace around `=` is trimmed. Lines missing `=` raise `DotEnvError`.
- **Quotes & expansion:** Unquoted and double-quoted (`"..."`) values expand `${VAR}` and `${VAR:-default}` by checking previously loaded keys first, then the OS environment. Single-quoted (`'...'`) values are kept literal without expansion.
- **Automatic file resolution** when `DotEnv.fromFile()` is called with `path == null` or `""`:
  1. Path in the `DOT_ENV` OS environment variable (if non-empty).
  2. `.env.<ENV>` if compile-time `ENV` is defined and the file exists.
  3. `.env.test` if compile-time `__CXY_TEST__` is defined and the file exists.
  4. `.env`.

### `DotEnv` API Reference

| Member | Signature | Description |
|---|---|---|
| `DotEnvError` | `exception DotEnvError(msg: String)` | Raised on file open/read failure or malformed `.env` syntax. |
| `init` | `func init()` | Constructs an empty `DotEnv` store. |
| `DotEnv.fromFile` | `@[static] func fromFile(path: string = null): !DotEnv` | Resolves, reads, and parses a `.env` file; raises `DotEnvError` on failure. |
| `DotEnv.fromString` | `@[static] func fromString(str: strview): !DotEnv` | Parses a `.env` string into a new `DotEnv`; raises `DotEnvError` on malformed lines. |
| `load` | `func load(str: strview): !void` | Parses and merges additional `KEY=VALUE` entries into an existing `DotEnv`. |
| `get[T]` | `func get[T](key: string): T?` | Returns `key` parsed as `string`, `strview`, `String`, `bool`, integer, or float, or `null` if absent. Falls back to `os.getenv` and caches found OS values in `this`. `string`/`strview` borrow internal storage; `String` returns an owned copy. |
| `required` | `func required(key: string): !String` | Returns an owned `String` for `key`, falling back to `os.getenv`. **Note:** raises `OSError` (from `os.getenv`, not `DotEnvError`) if missing everywhere. |
| `has` | `const func has(key: string): bool` | `true` if `key` is loaded or cached in this `DotEnv` (does not query the OS environment). |
| `size` | `const func size(): u64` | Number of keys currently stored (including cached OS fallbacks). |
