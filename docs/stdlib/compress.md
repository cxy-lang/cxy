# Compression & Archives (`stdlib/compress.cxy`)

`stdlib/compress.cxy` provides zero-dependency **Raw Deflate**, **Zlib**, and **Gzip** compression/decompression, **CRC-32 / Adler-32** checksums, streaming `OutputStream` codecs, and safe **ZIP** and **TAR.GZ** archive extraction.

It is backed by vendored [miniz](https://github.com/richgel999/miniz) 3.1.2 (MIT) routed through Cxy's own memory allocator (`__alloc_buffer` / `__calloc_buffer` / `__realloc_buffer` / `__free_buffer`), so there is no external `libz` system dependency and every allocation is tracked by `--memory-trace`.

---

## Quick Start

### One-Shot Compress & Decompress

```cxy
import { compress, decompress, Format, LEVEL_DEFAULT } from "stdlib/compress.cxy"

func main(): !void {
    var gz = compress("hello compressed world!".s)
    var plain = decompress(gz.view())
    println(plain) // hello compressed world!

    // Choose Zlib or Raw Deflate explicitly
    var zl = compress("payload".s, LEVEL_DEFAULT, Format.Zlib)
    var back = decompress(zl.view(), Format.Zlib)
    println(back)
}
```

### Streaming Through `OutputStream`

Both `Compressor` and `Decompressor` inherit `OutputStream`, so they compose naturally with `<<`, `String`, `FileOutputStream`, sockets, or each other:

```cxy
import { Compressor, Decompressor, Format, LEVEL_FAST } from "stdlib/compress.cxy"

func main(): !void {
    var compressed = String()
    var comp = Compressor(compressed, LEVEL_FAST, Format.Gzip)
    comp << "chunk one, "
    comp.flush() // emit sync-flush boundary
    comp << "chunk two!"
    comp.finish()

    var plain = String()
    var dec = Decompressor(plain, Format.Gzip)
    dec << compressed.view()
    dec.finish()
    println(plain) // chunk one, chunk two!
}
```

### Decompression Bomb Protection (`maxSize`)

Decompression enforces a default limit of **`DEFAULT_MAX_SIZE = 64 MiB`** and stops immediately with `CompressError` as soon as output would exceed `maxSize` — without expanding the full payload into memory. Pass `maxSize: 0` explicitly when streaming trusted multi-gigabyte files.

```cxy
// Reject any payload expanding past 1 MiB
var data = decompress(untrustedBytes, Format.Gzip, 1024 * 1024)
```

---

## Checksums (`crc32`, `adler32`)

Both functions support incremental streaming by passing the previous checksum as `seed`:

```cxy
import { crc32, adler32 } from "stdlib/compress.cxy"

var c = crc32("1234".s)
c = crc32("56789".s, c)       // 0xCBF43926

var a = adler32("1234".s)
a = adler32("56789".s, a)     // 0x091E01DE
```

---

## Streaming File Helpers & Archives

### `.gz` Files (Constant Memory)

Stream arbitrarily large `.gz` files directly between disk paths using a 64 KiB stack buffer:

```cxy
import { compressGzipFile, decompressGzipFile, LEVEL_FAST } from "stdlib/compress.cxy"

var gzBytes = compressGzipFile("weights.bin".s, "weights.bin.gz".s, LEVEL_FAST)
var rawBytes = decompressGzipFile("weights.bin.gz".s, "weights_out.bin".s)
```

### `.tar.gz` / `.tgz` Streaming Extraction

`TarExtractor` implements `OutputStream` and plugs directly into `Decompressor` — extracting multi-gigabyte `.tar.gz` archives straight to disk without creating an intermediate `.tar` file or buffering the archive in RAM. All entry paths are validated with `isSafeArchivePath` to prevent path traversal (`..`, leading `/`, `\`).

```cxy
import { extractTarGzFile } from "stdlib/compress.cxy"

var extracted = extractTarGzFile("bundle.tar.gz".s, "./out_dir".s)
for const relPath in extracted {
    println("Extracted: ", relPath)
}
```

### `.zip` Archive Inspection & Extraction (`ZipReader`)

```cxy
import { ZipReader } from "stdlib/compress.cxy"

var zip = ZipReader.open("archive.zip".s)
for i in 0.u32..zip.count {
    var info = zip.entry(i)
    println(info.name, " (", info.size, " bytes)")
}

// Extract a single entry into memory or directly to a file
var text = zip.extractBytes(0)
zip.extractToFile(0, "/tmp/entry.bin".s)

// Or safely extract every entry into a directory (rejects unsafe paths)
var files = zip.extractAll("./extracted".s)
```

---

## API Reference

### Formats & Constants

| Symbol | Value / Type | Description |
|---|---|---|
| `Format.Raw` | `0` | Raw RFC 1951 deflate stream |
| `Format.Zlib` | `1` | RFC 1950 zlib stream (2-byte header + Adler-32 trailer) |
| `Format.Gzip` | `2` | RFC 1952 gzip stream (reproducible mtime=0/OS=255 header + CRC-32/ISIZE trailer; supports multi-member concatenated streams on decode) |
| `LEVEL_NONE` | `0` | Stored (uncompressed) blocks |
| `LEVEL_FAST` | `1` | Fastest compression |
| `LEVEL_DEFAULT` | `6` | Balanced default compression |
| `LEVEL_BEST` | `9` | Highest compression ratio |
| `DEFAULT_MAX_SIZE` | `64 MiB` | Default decompression limit (`0` = unlimited) |
| `CompressError` | `exception` | Raised on invalid arguments, corrupt data, checksum mismatch, truncation, unsafe archive paths, or `maxSize` overflow |

### Functions & Classes

- `crc32(data: strview, seed: u32 = 0): u32`
- `adler32(data: strview, seed: u32 = 1): u32`
- `compress(data: strview, level: i32 = LEVEL_DEFAULT, format: Format = Format.Gzip): !String`
- `decompress(data: strview, format: Format = Format.Gzip, maxSize: u64 = DEFAULT_MAX_SIZE): !String`
- `compressTo(out: OutputStream, data: strview, level: i32 = LEVEL_DEFAULT, format: Format = Format.Gzip): !void`
- `decompressTo(out: OutputStream, data: strview, format: Format = Format.Gzip, maxSize: u64 = DEFAULT_MAX_SIZE): !void`
- `Compressor(out: OutputStream, level: i32 = LEVEL_DEFAULT, format: Format = Format.Gzip)` — `: OutputStream` with `flush()`, `finish()`, `bytesIn`, `bytesOut`, `finished`
- `Decompressor(out: OutputStream, format: Format = Format.Gzip, maxSize: u64 = DEFAULT_MAX_SIZE)` — `: OutputStream` with `finish()`, `done`, `bytesOut`
- `compressGzipFile(srcPath: strview, dstPath: strview, level: i32 = LEVEL_DEFAULT): !u64`
- `decompressGzipFile(srcPath: strview, dstPath: strview, maxSize: u64 = 0): !u64`
- `isSafeArchivePath(entryName: strview): bool`
- `ZipReader.open(path)` / `ZipReader.fromBytes(data)` — `count`, `entry(i)`, `extractTo(i, out, maxSize)`, `extractBytes(i, maxSize)`, `extractToFile(i, dstPath, maxSize)`, `extractAll(dstDir, maxTotalSize)`
- `TarExtractor(dstDir, maxTotalSize = 0)` — `: OutputStream` with `finish()`, `totalWritten`, `extractedFiles()`
- `extractTarGzFile(srcPath: strview, dstDir: strview, maxTotalSize: u64 = 0): !Vector[String]`
