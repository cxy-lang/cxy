# Utilities, Tables, Tries, Endianness & System Info

This guide covers five focused standard library utility modules:

| Module | Purpose |
|---|---|
| `stdlib/utils.cxy` | ASCII character predicates, hex escape parsing, string splitting, ASCII case conversion, and HTML escaping |
| `stdlib/table.cxy` | Buffered ASCII table formatter (`TablePrinter`, `TableConfig`, `ColumnConfig`, `Align`) |
| `stdlib/trie.cxy` | Byte-indexed prefix tree (`Trie[Data]`) with exact and longest-prefix lookup |
| `stdlib/endian.cxy` | Host/network big-endian integer byte-order conversions (`htons`..`ntohll`) |
| `stdlib/sysinfo.cxy` | Cross-platform (Linux & macOS) host, process, disk, network, and Linux cgroup metrics |

---

## String, Character & HTML Utilities (`stdlib/utils.cxy`)

```cxy
import { split, toLower, toUpper, escapeHtml, readHexEscape } from "stdlib/utils.cxy"

func main(): !void {
    var parts = split("one;two,three", ",;")   // ["one", "two", "three"]
    println(toLower("Hello, CXY!"))            // "hello, cxy!"
    println(toUpper("Hello, CXY!"))            // "HELLO, CXY!"

    var safe = String()
    escapeHtml(&safe, "<a href=\"/\">A & B</a>")
    println(safe)                              // &lt;a href=&quot;/&quot;&gt;A &amp; B&lt;/a&gt;

    var (codepoint, nextPos) = readHexEscape("prefix00FF", 6, 4)
    println(codepoint, " next=", nextPos)      // 255 next=10
}
```

### API Reference

| Function | Signature | Description |
|---|---|---|
| `isAsciiDigit` | `func isAsciiDigit(b: u8): bool` | `true` for ASCII `'0'`–`'9'`. |
| `isAsciiAlpha` | `func isAsciiAlpha(b: u8): bool` | `true` for ASCII `'a'`–`'z'` or `'A'`–`'Z'`. |
| `isAsciiAlnum` | `func isAsciiAlnum(b: u8): bool` | `true` for ASCII letters or digits. |
| `asciiToLower` | `func asciiToLower(b: u8): u8` | Lowercases ASCII `'A'`–`'Z'`; returns other bytes unchanged. |
| `hexCharToValue` | `func hexCharToValue(c: char): i8` | Converts `'0'-'9'`, `'a'-'f'`, `'A'-'F'` to `0..15`, or `-1` if invalid. |
| `readHexEscape` | `func readHexEscape(s: strview, start: u64, digits: u32): !(u32, u64)` | Parses `digits` (`1..=8`) hex chars starting at `start`, returning `(value, nextPos)`. Raises `InvalidArgumentError` on out-of-range `digits`, truncation, or invalid hex digit. |
| `split` | `func split(s: strview, delims: strview): Vector[strview]` | Splits `s` on any single character in `delims`, returning borrowed `strview` slices (consecutive delimiters yield empty slices; trailing delimiter does not append an empty slice). |
| `toLower` | `func toLower(s: strview): String` | Returns a new `String` with ASCII uppercase letters converted to lowercase. |
| `toUpper` | `func toUpper(s: strview): String` | Returns a new `String` with ASCII lowercase letters converted to uppercase. |
| `escapeHtml` | `func escapeHtml(os: &OutputStream, s: strview)` | Writes `s` to `os`, escaping `&`, `<`, `>`, `"`, and `'` as HTML entities in bulk spans. |

---

## ASCII Table Formatter (`stdlib/table.cxy`)

`TablePrinter` (`@scoped`) formats aligned ASCII tables into a borrowed `&OutputStream` with configurable column alignment, min/max widths (truncating with `"..."` when `maxWidth >= 3`), padding, and borders.

```cxy
import { TablePrinter, TableConfig, ColumnConfig, Align } from "stdlib/table.cxy"

func main(): void {
    var out = String()
    var t = TablePrinter(&out, TableConfig{ padding: 1, rowSeparators: false })
    t.addColumn("Name", ColumnConfig{ align: Align.Left, minWidth: 8 })
    t.addColumn("Score", ColumnConfig{ align: Align.Right })
    t.addColumn("Notes", ColumnConfig{ maxWidth: 12 })

    t.row()
    t.cell("Alice")
    t.cell(98)
    t.cell("Top performer this quarter")

    t.row()
    t.cell("Bob")
    t.cell(85)
    t.cell("Steady")

    t.render()
    stdout << out
}
```

### API Reference

| Symbol / Method | Signature / Fields | Description |
|---|---|---|
| `Align` | `enum Align { Left, Right, Center }` | Horizontal column text alignment. |
| `ColumnConfig` | `align: Align = Align.Left`, `minWidth: u64 = 0`, `maxWidth: u64 = 0` | Per-column layout (`maxWidth == 0` is unlimited; widths measured in bytes). |
| `TableConfig` | `padding: u64 = 1`, `columnSeparators: bool = true`, `outerBorder: bool = true`, `rowSeparators: bool = false` | Table-wide border and spacing configuration. Header separator rule is always drawn. |
| `TablePrinter` | `@scoped class TablePrinter` — `init(out: &OutputStream, config: TableConfig = TableConfig{})` | Scoped formatter borrowing `out` (cannot outlive `out`). |
| `t.addColumn` | `func addColumn(name: strview, config: ColumnConfig = ColumnConfig{}): void` | Declares a column (declare columns before adding cells so `maxWidth` applies). |
| `t.row` | `func row(): void` | Starts a new data row. |
| `t.cell[T]` | `func cell[T](value: T): void` | Formats `value` via `<<`, applies `maxWidth` truncation, and appends to the current row (starts a row implicitly if none exists). |
| `t.render` | `func render(): void` | Writes the formatted table to `out` (no-op if no columns exist; pads short rows with blanks; non-destructive so it may be called repeatedly). |

---

## Prefix Tree (`stdlib/trie.cxy`)

`Trie[Data]` is a byte-indexed prefix tree mapping string keys (including the empty string `""`) to owned `Data` values, with both exact lookup and longest-prefix matching. Its `deinit` destroys nodes iteratively (`O(1)` call-stack depth), so arbitrarily deep keys never overflow the stack.

```cxy
import { Trie } from "stdlib/trie.cxy"

func main(): void {
    var routes = Trie[String]()
    routes.add("/api", String("api-root"))
    routes.add("/api/v1", String("api-v1"))

    if var exact = routes.find("/api") {
        println("Exact: ", *exact)
    }

    var path = "/api/v1/users"
    if var match = routes.find(path, len!(path)) {
        println("Longest prefix len=", match.0, " -> ", match.1) // len=7 -> api-v1
    }
}
```

### API Reference

| Method | Signature | Description |
|---|---|---|
| `Trie[Data]()` | `func init()` | Constructs an empty trie. |
| `add` (`string`) | `func add(key: string, data: Data, replace: bool = false): bool` | Inserts `data` (moved via `&&`) under `key`. Returns `false` if `key == null` or duplicate when `replace == false`. |
| `add` (`strview`) | `func add(key: strview, data: Data, replace: bool = false): &Data?` | Inserts `data` under `key` and returns a borrowed `&Data` reference, or `null` if duplicate (`replace == false`) or null key. |
| `find` (exact) | `func find(key: string): &Data?` | Exact key lookup returning `&Data`, or `null` if absent or `key == null` (does not match proper prefixes). |
| `find` (prefix) | `func find(prefix: string, len: u64): (i64, &Data)?` | Longest matching prefix of `prefix[0..len]`, returning `(consumedBytes, &Data)` or `null`. |

---

## Byte-Order Conversions (`stdlib/endian.cxy`)

Compile-time byte-order conversions between host endianness and big-endian network byte order (no-op on big-endian hosts, intrinsic byte swap on little-endian hosts):

```cxy
import { htons, htonl, htonll, ntohs, ntohl, ntohll } from "stdlib/endian.cxy"

var netPort = htons(8080`u16)
var hostPort = ntohs(netPort)
```

| Function | Signature | Description |
|---|---|---|
| `htons` / `ntohs` | `func htons(x: u16): u16` / `func ntohs(x: u16): u16` | Host ↔ network byte order for 16-bit unsigned integers. |
| `htonl` / `ntohl` | `func htonl(x: u32): u32` / `func ntohl(x: u32): u32` | Host ↔ network byte order for 32-bit unsigned integers. |
| `htonll` / `ntohll` | `func htonll(x: u64): u64` / `func ntohll(x: u64): u64` | Host ↔ network byte order for 64-bit unsigned integers. |

---

## System, Process & Cgroup Metrics (`stdlib/sysinfo.cxy`)

`stdlib/sysinfo.cxy` collects host, process, filesystem, network, block I/O, and Linux cgroup v1/v2 metrics on **Linux** and **macOS**. All data structs are annotated `@json` for direct JSON serialization.

### Quick Start

```cxy
import { snapshot, CpuSampler, NetSampler, diskUsage, mounts, isPseudoFs } from "stdlib/sysinfo.cxy"

func main(): !void {
    // 1. Capture a full host + process + cgroup snapshot over a 200ms window
    var sampler = CpuSampler.create()
    sleepAsync(200)
    var snap = snapshot(&sampler)
    println("Host: ", snap.host.hostname, " (", snap.host.os, "/", snap.host.arch, ")")
    println("Effective CPUs: ", snap.effective.cpus, " busy: ", snap.effective.cpuPercent, "%")
    println("Memory used: ", snap.effective.memory.used(), " / ", snap.effective.memory.total)
    println("Process RSS: ", snap.process.memory.rss, " FDs: ", snap.process.fds)

    // 2. Filesystem usage & non-pseudo mounts
    var root = diskUsage("/")
    println("/ used: ", root.usedPercent(), "%")
    for m, _ in mounts() {
        if !isPseudoFs(m.fsType.s()) {
            println("Mount: ", m.mountPoint, " (", m.fsType, ")")
        }
    }

    // 3. Per-second network throughput sampling
    var net = NetSampler.create()
    sleepAsync(500)
    for r, _ in net.rates() {
        println(r.name, " rx=", r.rxBytesPerSec, " B/s tx=", r.txBytesPerSec, " B/s")
    }
}
```

### Live Probes & Samplers

All live probes raise `SysInfoError` on OS query failure or unsupported platforms.

| Symbol / Method | Signature | Description |
|---|---|---|
| `supported` / `unsupportedMessage` | `func supported(): bool` / `func unsupportedMessage(sysname: strview): String` | Checks whether the current OS is supported (Linux/macOS). |
| `snapshot` | `func snapshot(): !Snapshot` / `func snapshot(sampler: &CpuSampler): !Snapshot` | Collects host, memory, load, process, cgroup, effective limits, and CPU %. Zero-arg overload sleeps 200 ms via `sleepAsync`. |
| `cpuUsage` | `func cpuUsage(sampleMs: i64 = 200): !f64` | Measures aggregate host busy CPU % (0–100) over `sampleMs` ms (`sleepAsync`). |
| `host` | `func host(): !HostInfo` | Hostname, OS name, kernel release, CPU arch, online CPU count, and uptime seconds. |
| `memory` | `func memory(): !MemInfo` | Host RAM (`total`, `available`, `used()`) and swap (`swapTotal`, `swapFree`) in bytes. |
| `loadAverage` | `func loadAverage(): !LoadAvg` | 1-, 5-, and 15-minute load averages (`one`, `five`, `fifteen`). |
| `cpuTimes` / `cpuCores` | `func cpuTimes(): !CpuTimes` / `func cpuCores(): !Vector[CpuTimes]` | Cumulative aggregate or per-core CPU tick counters since boot. |
| `selfInfo` | `func selfInfo(): !ProcessInfo` | Combined current-process memory, CPU time, open FD count, and OS thread count. |
| `selfMemory` / `selfCpu` | `func selfMemory(): !SelfMemory` / `func selfCpu(): !SelfCpu` | Current process `rss`/`virtualSize`/`peakRss` (bytes) and `userUs`/`systemUs`/`total()` (µs). |
| `openFds` / `threadCount` | `func openFds(): !u64` / `func threadCount(): !u64` | Current process open file descriptor and active OS thread counts. |
| `cgroup` | `func cgroup(): !CgroupInfo` | Linux cgroup v2/v1 memory and CPU quota/usage (`version == 0` outside a cgroup or on macOS). Provides `workingSet()` and `cpuLimit()`. |
| `diskUsage` | `func diskUsage(path: string): !DiskUsage` | Filesystem capacity and inodes via `statvfs` (`used()`, `usedPercent()` matching `df`). |
| `mounts` / `isPseudoFs` | `func mounts(): !Vector[Mount]` / `func isPseudoFs(fsType: strview): bool` | Lists mounted filesystems and filters kernel/virtual pseudo-filesystems. |
| `networkStats` | `func networkStats(): !Vector[NetStats]` | Cumulative rx/tx byte, packet, error, and drop counters per interface. |
| `diskIo` | `func diskIo(): !Vector[DiskIo]` | Cumulative block device I/O counters (**Linux only**; raises `SysInfoError` on macOS). |
| `CpuSampler` | `CpuSampler.create(): !CpuSampler`, `usage(): !f64`, `coreUsage(): !Vector[f64]`, `cgroupUsage(now: CgroupInfo): !f64` | Stateful CPU utilization sampler with independent baselines for host, per-core, and cgroup usage. |
| `NetSampler` | `NetSampler.create(): !NetSampler`, `rates(): !Vector[NetRate]` | Stateful per-second network throughput sampler (`rxBytesPerSec`, `txBytesPerSec`, packet rates). |
| `DiskSampler` | `DiskSampler.create(): !DiskSampler`, `rates(): !Vector[DiskRate]` | Stateful per-second block device throughput and `busyPercent` sampler (**Linux only**). |
| `SysInfoError` | `exception SysInfoError(msg: String)` | Raised when OS queries or metric parsing fail. |

### Pure Data Structs & Calculation Helpers

All metric structs (`Snapshot`, `HostInfo`, `MemInfo`, `LoadAvg`, `CpuTimes`, `ProcessInfo`, `SelfMemory`, `SelfCpu`, `CgroupInfo`, `CpuQuota`, `EffectiveInfo`, `DiskUsage`, `Mount`, `NetStats`, `NetRate`, `DiskIo`, `DiskRate`) are `@json`-annotated.

For offline testing or custom collectors, `stdlib/sysinfo.cxy` also exports pure parsers and calculators:
- **Linux `/proc` & cgroup parsers:** `parseMeminfo`, `parseCpuStat`, `parseCpuCores`, `parseUptime`, `parseStatm`, `parseNetDev`, `parseDiskStats`, `parseMounts`, `parseCgroupLimit`, `parseCpuMax`, `parseCpuStatUsage`, `parseCgroupV2Path`, `parseCgroupV1Path`, `parseStatField`.
- **Rate & effective-limit calculators:** `cpuPercent`, `cpuPercents`, `cgroupCpuPercent`, `effectiveMemory`, `effectiveCpus`, `netRates`, `diskRates`.
