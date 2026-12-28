# Cxy Standard Library Documentation

API references and practical guides for the Cxy standard library (`stdlib/`).

## Core Data Structures & Utilities

| Module(s) | Guide | Description |
|---|---|---|
| `vector`, `hash`, `list`, `buffer`, `sort` | [collections.md](collections.md) | `Vector[T]`, `HashMap`, `HashSet`, `List`/`LinkedList`, `CircularBuffer`, and sorting. |
| `time`, `path`, `log`, `dotenv` | [time-and-path.md](time-and-path.md) | Date/time formatting, filesystem paths, leveled logging, and `.env` loading. |
| `crypto`, `base64`, `jwt`, `sqlite`, `atomic`, `testing` | [crypto-and-data.md](crypto-and-data.md) | SHA/HMAC hashing, Base64/URL encoding, HS256 JWTs, SQLite ORM/queries, atomics, and test assertions. |
| `stdlib/test-runner.cxy` | [test-runner.md](test-runner.md) | Pluggable test runner with `default`, `tap`, `ndjson`, `json`, and `junit` reporters. |
| `stdlib/compress.cxy` | [compress.md](compress.md) | Zero-dependency Deflate, Zlib, Gzip, CRC-32/Adler-32, streaming codecs, and ZIP/TAR.GZ archive extraction. |
| `stdlib/os.cxy` | [os.md](os.md) | POSIX file I/O streams, environment variables, temp files, signals, and child processes. |
| `stdlib/args.cxy` | [args.md](args.md) | Command-line argument, flag, subcommand, and shell-completion parser. |
| `utils`, `table`, `trie`, `endian`, `sysinfo` | [utilities.md](utilities.md) | ASCII/hex/HTML helpers, ASCII tables, prefix tries, byte-order conversions, and host/process/cgroup metrics. |

## Parsing, Serialization & Search

| Module | Guide | Description |
|---|---|---|
| `stdlib/json.cxy` | [json.md](json.md) | Flexible `Value` and direct type-safe JSON parser and serializer. |
| `stdlib/ndstream.cxy` | [ndstream.md](ndstream.md) | Pure, non-blocking newline-delimited stream framing and NDJSON parser (`NdStream`). |
| `stdlib/yaml.cxy` | [yaml.md](yaml.md) | YAML 1.2 parser and serializer with direct type casting, anchors, and merge keys. |
| `stdlib/value.cxy` | [value.md](value.md) | Universal dynamically typed `Value` container for structured data. |
| `stdlib/regex.cxy` | [regex.md](regex.md) | Linear-time Pike VM regular expression engine and compile-time plugin. |
| `stdlib/ahocorasick.cxy` | [ahocorasick.md](ahocorasick.md) | Cache-optimized Aho-Corasick multi-pattern string search. |

## Networking, Web & Services

| Module(s) | Guide | Description |
|---|---|---|
| `net`, `tcp`, `ssl`, `unix` | [net.md](net.md) | Coroutine-based TCP, OpenSSL TLS, and Unix domain sockets. |
| `http`, `http-compress`, `fserver` | [http.md](http.md) | Coroutine-based HTTP/1.1 server with routing, middleware, compression (`stdlib/http-compress.cxy`), and static file serving (`stdlib/fserver.cxy`). |
| `fetch`, `ws`, `sse`, `jsonrpc` | [fetch-and-realtime.md](fetch-and-realtime.md) | High-level HTTP/HTTPS client, WebSockets, Server-Sent Events, and JSON-RPC 2.0. |
| `stdlib/redis.cxy` | [redis.md](redis.md) | Full-featured Redis client with pooling, pipelines, and transactions. |

## Concurrency & High-Performance Computing

| Module(s) | Guide | Description |
|---|---|---|
| `stdlib/simd.cxy` | [simd.md](simd.md) | Portable `Simd[T, N]` CPU vector operations, math intrinsics, and numeric kernels. |
| `thread`, `coro` | [thread.md](thread.md) | Native OS threads (`launch`, `Thread`), coroutine-aware `ThreadPool`, and `stdlib/coro.cxy` coroutine/cross-thread sync primitives. |
| `stdlib/parallel.cxy` | [parallel.md](parallel.md) | Multi-core data-parallel loops (`@parallel for`, `parallelFor`, `parallelForChunked`). |
