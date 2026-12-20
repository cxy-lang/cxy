# Cxy Standard Library Documentation

API references and practical guides for the Cxy standard library (`stdlib/`).

## Modules

| Module | Guide | Description |
|---|---|---|
| `stdlib/ahocorasick.cxy` | [ahocorasick.md](ahocorasick.md) | Cache-optimized Aho-Corasick multi-pattern string search. |
| `stdlib/args.cxy` | [args.md](args.md) | Command-line argument, flag, and subcommand parser. |
| `stdlib/http.cxy` | [http.md](http.md) | Coroutine-based HTTP/1.1 server with routing, middleware, and streaming. |
| `stdlib/json.cxy` | [json.md](json.md) | Flexible `Value` and direct type-safe JSON parser and serializer. |
| `stdlib/os.cxy` | [os.md](os.md) | POSIX file I/O streams, environment variables, temp files, signals, and child processes. |
| `stdlib/parallel.cxy` | [parallel.md](parallel.md) | Multi-core data-parallel loops (`@parallel for`, `parallelFor`, `parallelForChunked`). |
| `stdlib/redis.cxy` | [redis.md](redis.md) | Full-featured Redis client with pooling, pipelines, and transactions. |
| `stdlib/regex.cxy` | [regex.md](regex.md) | Linear-time Pike VM regular expression engine and compile-time plugin. |
| `stdlib/simd.cxy` | [simd.md](simd.md) | Portable `Simd[T, N]` CPU vector operations, math intrinsics, and numeric kernels. |
| `stdlib/thread.cxy` | [thread.md](thread.md) | Native OS threads (`launch`, `Thread`), coroutine-aware `ThreadPool`, and cross-thread sync primitives. |
| `stdlib/value.cxy` | [value.md](value.md) | Universal dynamically typed `Value` container for structured data. |
| `stdlib/yaml.cxy` | [yaml.md](yaml.md) | YAML 1.2 parser and serializer with direct type casting, anchors, and merge keys. |
