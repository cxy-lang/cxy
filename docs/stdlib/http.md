# HTTP Server

The Cxy standard library provides a high-performance HTTP/1.1 server through `stdlib/http.cxy`. Built on non-blocking coroutines and an integrated routing trie, it supports middleware pipelines, dependency injection, streaming responses, and staged security hardening.

## Overview

The HTTP module features:

- **Coroutine-based non-blocking I/O** - Powered by Cxy's asynchronous coroutine runtime.
- **Trie-based router** - Fast route matching with static, dynamic (`{id}`), and wildcard parameters.
- **Composable middlewares** - Strongly-typed `before` and `after` lifecycle hooks with context passing.
- **Staged request ingestion** - Headers are ingested and verified before request bodies are read from the socket.
- **Security hardening & limits** - Configurable header size caps (`maxHeaderSize`) and payload caps (`maxBodySize`).
- **Early request filtering** - Intercept requests right after headers complete (even on 404s) to close connections or silently terminate abusive crawlers.

---

## Getting Started

### Basic Server

```cxy
import { Server, Config, Request, Response, Address } from "stdlib/http.cxy"

func main(): !void {
    var server = Server[](Config{
        address: Address("0.0.0.0", 8080)
    })

    server("GET /hello", (@unused req: &const Request, resp: &Response) => {
        resp.body() << "Hello, World!"
    })

    server("GET /users/{id}", (req: &const Request, resp: &Response) => {
        var id = req.param("id")
        if id {
            resp.header("Content-Type", "text/plain")
            resp.body() << "User ID: " << *id
        }
    })

    println("Listening on http://0.0.0.0:8080")
    server.start()
}
```

---

## Server Configuration (`Config`)

Pass `Config` when creating a `Server` instance:

```cxy
@json
pub struct Config {
    address = Address("0.0.0.0", 8100);
    serverName = String("cxy");
    hstsEnable = 5000`u64;
    keepAliveTime = 5000`i64;
    maxHeaderSize = 8192`u64;
    maxBodySize = 10485760`u64;
    filter: RequestFilter = null;
}
```

| Field | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `address` | `Address` | `0.0.0.0:8100` | Network interface and port to bind |
| `serverName` | `String` | `"cxy"` | Value sent in the `Server:` response header |
| `hstsEnable` | `u64` | `5000` | `Strict-Transport-Security` max-age in seconds (`0` disables) |
| `keepAliveTime` | `i64` | `5000` | Persistent keep-alive timeout in milliseconds |
| `maxHeaderSize` | `u64` | `8192` (8 KB) | Maximum cumulative header bytes allowed before responding with `431` |
| `maxBodySize` | `u64` | `10485760` (10 MB) | Maximum request body bytes allowed before responding with `413` |
| `filter` | `RequestFilter` | `null` | Early security filter evaluated after headers complete |

---

## Security Hardening & Request Filtering

By default, standard servers buffer incoming request bodies before inspecting the URI or finding routes. On public servers, automated crawlers and vulnerability scanners hitting non-existent paths (e.g. `POST /wp-login.php`, `.env` probes) waste CPU, memory, and bandwidth reading request payloads for routes that yield 404.

Cxy addresses this with **Staged Ingestion** and **Early Request Filtering**:

```
[Incoming Connection]
       │
       ▼
 1. Ingest Headers  ──────────► Exceeds maxHeaderSize? ──► Return 431 & Close
       │
       ▼
 2. Route Lookup & Filter Hook (Before Reading Body)
       │
       ├─► FilterAction.Terminate ──► Silently drop socket (0 bytes sent)
       ├─► FilterAction.Close     ──► Send 404/Error with Connection: close
       └─► FilterAction.Continue  ──► If 404: Send 404 & Close (skip body)
                                      If Static route + Body: Return 400 & Close (no file I/O)
                                      If Static route (no body): Serve Asset
                                      If Dynamic route: Ingest Body ──► Invoke Route
```

### Implementing `RequestFilter`

Subclass `RequestFilter` and pass it to `Config.filter`:

```cxy
import { RequestFilter, FilterAction, Request, Route } from "stdlib/http.cxy"

class SecurityFilter : RequestFilter {
    func `init`() {
        super()
    }

    @override
    func filter(req: &const Request, route: &const Route?): FilterAction {
        var path = req.path().s()

        // 1. Terminate: drop malicious scans silently without sending any response
        if path.contains("..") || path.endswith(".php") || path.contains("/.env") {
            return FilterAction.Terminate
        }

        // 2. Close: on 404s, send 404 with Connection: close and bypass body reading
        if !route {
            return FilterAction.Close
        }

        // 3. Continue: proceed to read body and invoke route handler
        return FilterAction.Continue
    }
}
```

### Automated Threat Defense (`PathThreatDetector`)

The `PathThreatDetector` class provides out-of-the-box protection against traversal attacks (`..`, `\`, `/.`, `%2e`, `%00`), common vulnerability probes (`/wp-admin`, `/.env`, `/.git`, `/phpmyadmin`, `/actuator`), dangerous file extensions (`.php`, `.asp`, `.sql`, `.bak`), and automated exploit scanners (`sqlmap`, `nikto`, `masscan`, `nmap`):

```cxy
import { RequestFilter, FilterAction, PathThreatDetector, ThreatDetectorConfig, Request, Route } from "stdlib/http.cxy"

class AppSecurityFilter : RequestFilter {
    - detector: PathThreatDetector;

    func `init`() {
        super()
        // Optional custom patterns added to defaults
        var extraProbes = Vector[strview]()
        extraProbes.push("/secret-api".s)

        var config = ThreatDetectorConfig{
            additionalProbes: extraProbes
        }
        this.detector = PathThreatDetector(config)
    }

    @override
    func filter(req: &const Request, route: &const Route?): FilterAction {
        // Drop any detected threat silently (0 bytes sent)
        if detector.isThreat(req) {
            return FilterAction.Terminate;
        }

        // Close connection on 404
        if !route {
            return FilterAction.Close;
        }

        return FilterAction.Continue;
    }
}
```

### Threat Configuration Options (`ThreatDetectorConfig`)

| Field | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `blockTraversal` | `bool` | `true` | Detects `..`, `\`, `/.`, `%2e`, `%00` |
| `additionalTraversal` | `Vector[strview]` | `null` | Additional path traversal patterns to check |
| `blockCommonProbes` | `bool` | `true` | Detects `/wp-`, `/.env`, `/.git`, `/phpmyadmin`, etc. |
| `additionalProbes` | `Vector[strview]` | `null` | Additional probed path prefixes to block |
| `blockDangerousExtensions` | `bool` | `true` | Detects `.php`, `.asp`, `.sql`, `.bak`, `.env`, etc. |
| `additionalExtensions` | `Vector[strview]` | `null` | Additional file extensions to block |
| `blockScanners` | `bool` | `true` | Detects User-Agents: `sqlmap`, `nikto`, `masscan`, etc. |
| `additionalScanners` | `Vector[strview]` | `null` | Additional scanner User-Agent signatures to block |

### Filter Actions (`FilterAction`)

* **`FilterAction.Terminate`**: Immediately closes the socket without writing any bytes. Drops connection scanners with zero outbound network bandwidth.
* **`FilterAction.Close`**: Sends the response (e.g. 404), appends `Connection: close`, bypasses body ingestion, and tears down the connection.
* **`FilterAction.Continue`**: If a route matched, proceeds to ingest the body (enforcing `maxBodySize`) and runs the route handler. If no route matched (404), sends 404 and terminates without body ingestion.

---

## Routing

Register routes using HTTP method prefixes:

```cxy
// Exact static path
server("GET /items", (req: &const Request, resp: &Response) => { ... })

// Named dynamic parameters
server("GET /users/{userId}/posts/{postId}", (req: &const Request, resp: &Response) => {
    var userId = req.param("userId")
    var postId = req.param("postId")
    ...
})

// Multiple methods on the same route
server("POST /items", handler)
server("DELETE /items/{id}", handler)

// Custom 404 Not Found handler
server.notFound((req: &const Request, resp: &Response) => {
    resp.status(.NotFound)
    resp.header("Content-Type", "application/json")
    resp.body() << """{"error": "Resource not found"}"""
})
```

### Request Helpers

```cxy
// Query parameters: /search?query=cxy&page=2
req.parseQParams()
var q = req.qparam("query")

// Cookies
req.parseCookies()
var session = req.cookie("session_id")

// Headers & Client Metadata
var userAgent = req.header("User-Agent")
var clientIp  = req.ip()
var method    = req.method()
var bodyStr   = req.body()
var encoding  = req.negotiateEncoding() // HttpEncoding.Gzip, .Deflate, or .Identity
resp.appendVary("Accept-Encoding")      // idempotent, case-insensitive Vary merge
```

---

## Middleware Pipeline

Middlewares implement `before` and `after` hooks and can inject scoped request context:

```cxy
class RequestLogger {
    func `init`() {}

    func before(req: &const Request, resp: &Response) {
        println("--> ", methodName(req.method()), " ", req.path())
    }

    func after(req: &const Request, resp: &Response) {
        println("<-- Status: ", resp.status())
    }
}

class AuthContext {
    userId: String = null
    role: String = null
}

class AuthMiddleware {
    type Context = AuthContext

    func `init`() {}

    func before(req: &const Request, resp: &Response, ctx: &AuthContext) {
        var authHeader = req.header("Authorization")
        if !authHeader {
            resp.status(.Unauthorized)
            resp.end()
            return
        }
        ctx.userId = String("user_123")
    }

    func after(req: &const Request, resp: &Response, ctx: &AuthContext) {}
}

func main(): !void {
    // Pass middleware classes as type parameters to Server
    var server = Server[RequestLogger, AuthMiddleware](Config{})

    server("GET /dashboard", |&server|(req: &const Request, resp: &Response) => {
        var auth = server.context[AuthMiddleware](req)
        resp.body() << "Welcome, " << auth.userId
    })

    server.start()
}
```

---

## CORS Middleware

The built-in `Cors` middleware handles preflight `OPTIONS` requests, credentials, origin reflection, allowed headers/methods, max-age caching, and exposed headers:

```cxy
import { Server, Config, Cors } from "stdlib/http.cxy"

func main(): !void {
    var server = Server[Cors](Config{})

    // Configure CORS settings on the middleware instance
    server.middleware[Cors]().configure({
        allowOrigin: "https://app.example.com",
        allowCredentials: true,
        allowMethods: "GET, POST, PUT, DELETE, OPTIONS",
        allowHeaders: "Origin, Content-Type, Accept, Authorization",
        exposeHeaders: "X-Total-Count, ETag",
        maxAge: 86400`u64 // 24 hours preflight cache
    })

    server("GET /api/data", (req: &const Request, resp: &Response) => {
        resp.body() << """{"status": "ok"}"""
    })

    server.start()
}
```

### Supported CORS Options in `configure(...)`

| Option | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `allowOrigin` | `string` / `String` | `"*"` | Allowed origin(s), or comma-separated list |
| `allowHeaders` | `string` / `String` | `"Origin, X-Requested-With, ..."` | Permitted request headers |
| `allowMethods` | `string` / `String` | `"GET, POST, PUT, ..."` | Permitted HTTP methods |
| `exposeHeaders` | `string` / `String` | `null` | Response headers exposed to client JavaScript |
| `allowCredentials` | `bool` | `false` | Sets `Access-Control-Allow-Credentials: true` and mirrors client origin |
| `maxAge` | `u64` | `86400` | Preflight cache lifetime in seconds (`Access-Control-Max-Age`) |

---

## Compression Middleware (`stdlib/http-compress.cxy`)

Response and request HTTP compression lives in the opt-in `stdlib/http-compress.cxy` module so servers that do not need compression avoid linking `miniz`.

```cxy
import { Server, Config, Cors, Request, Response } from "stdlib/http.cxy"
import { Compress } from "stdlib/http-compress.cxy"

func main(): !void {
    var server = Server[Cors, Compress](Config{})

    server.middleware[Compress]().configure({
        minSize: 1024`u64,
        level: 6,
        allowDeflate: true,
        decompressRequests: true,
        maxRequestSize: 16777216`u64
    })

    server("GET /api/items", (req: &const Request, resp: &Response) => {
        resp.header("Content-Type", "application/json")
        resp.body() << """{"items":[...]}"""
    })

    server.start()
}
```

### Supported Compression Options in `configure(...)`

| Option | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `minSize` | `u64` | `1024` | Minimum uncompressed body size in bytes before compressing |
| `level` | `i32` | `6` | Compression level (`0..9`) |
| `allowDeflate` | `bool` | `true` | Allow `deflate` fallback when the client does not accept `gzip` |
| `decompressRequests` | `bool` | `false` | Inflate incoming `Content-Encoding: gzip\|deflate` request bodies in `before()` |
| `maxRequestSize` | `u64` | `16 MiB` | Max inflated request size (`413 Payload Too Large` on limit breach, `400` on corrupt input) |

`Compress` automatically skips `HEAD`, `1xx`/`204`/`304`, `text/event-stream` (SSE), `SendFile`, `Cache-Control: no-transform`, non-compressible MIME types (images, video, archives), and already-encoded responses. When compressing, it merges `Vary: Accept-Encoding` (preserving `Vary: Origin` from `Cors`), updates strong `ETag`s with a `-gzip`/`-deflate` suffix, and drops the compressed payload if it does not shrink the body.

---

## Static File Server (`stdlib/fserver.cxy`)

`FileServer` mounts a static directory onto an `http.Server` (or sub-endpoint) with MIME type mapping, path-traversal/symlink-escape containment (`realpath`), in-memory/`mmap`/`SendFile` LRU caching, `ETag`/`Last-Modified` (`304 Not Modified`), RFC 9110 byte-`Range` (`206 Partial Content` / `416`), and lazy cached gzip compression.

```cxy
import { Server, Config as HttpConfig, Address } from "stdlib/http.cxy"
import { FileServer, Config as FsConfig } from "stdlib/fserver.cxy"

func main(): !void {
    var server = Server[](HttpConfig{ address: Address("0.0.0.0", 8080) })

    var fs = FileServer(&server, FsConfig{
        root: "./public".S,
        route: "/static".S,
        enableSendFile: false,
        maxCacheEntries: 1024`u64,
        maxCacheBytes: 134217728`u64
    })
    fs.alias("/", "/index.html")
    fs.mime(".webp", "image/webp", { allowCaching: true, allowCompress: false })
    fs.updateMime(".css", { cacheExpires: 3600`i64 })

    server.start()
}
```

### `fserver.Config` Options

| Field | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `root` | `String` | `"./www/"` | Filesystem root resolved via `realpath` at construction time (fails closed if invalid) |
| `route` | `String` | `"/www"` | Route prefix registered on the endpoint (`CXY_FILE_SERVER_ROUTE!`) for `GET`, `HEAD`, `OPTIONS` |
| `enableSendFile` | `bool` | `false` | Serve via `SendFile` using cached FDs instead of buffering/`mmap` in memory |
| `mappedMin` | `u64` | `2048` | Minimum file size (bytes) at which `readFile()` uses `mmap` instead of `malloc` + `read` |
| `compressMin` | `u64` | `2048` | Minimum file size (bytes) eligible for lazy cached gzip compression |
| `compressMax` | `u64` | `16777216` (16 MiB) | Maximum file size (bytes) eligible for cached gzip compression (`0` = unlimited) |
| `compressLevel` | `i32` | `6` (`LEVEL_DEFAULT`) | Gzip compression level (`0..9`) |
| `allowRange` | `bool` | `true` | Globally enable/disable HTTP `Range` requests across MIME types |
| `cacheExpires` | `i64` | `86400` | Default cache lifetime in seconds (set per-MIME `cacheExpires` via `updateMime` to emit `Cache-Control: public, max-age=...`) |
| `maxCacheEntries` | `u64` | `1024` | LRU cache entry limit (`0` = unlimited) |
| `maxCacheBytes` | `u64` | `134217728` (128 MiB) | LRU total cached payload byte limit (`0` = unlimited) |

### `FileServer` API Summary

| Method | Signature | Description |
| :--- | :--- | :--- |
| `FileServer(...)` | `func init[Endpoint](ep: &Endpoint, config: Config = Config{})` | Pre-registers common web MIME types, resolves `config.root`, and mounts `GET`/`HEAD`/`OPTIONS` under `config.route`. |
| `alias` | `func alias(src: String, dst: String): void` | Maps a virtual path (e.g. `"/"`) to a file path containing an extension (e.g. `"/index.html"`). |
| `mime` | `func mime[T](ext: String, mm: string, config: T)` | Registers MIME type `mm` for case-insensitive extension `ext` (if absent) and applies `MimeConfig` fields (`allowCompress`, `allowCaching`, `allowRange`, `cacheExpires`). |
| `updateMime` | `func updateMime[T](ext: String, config: T): void` | Updates `MimeConfig` fields on an already-registered extension (clamping `allowRange` to `config.allowRange`). |
| `fileExists` | `func fileExists(rel: &const String): String?` | Resolves `rel` under `root` via `realpath` and verifies it is a regular file strictly inside `root`. |
| `loadFile` | `func loadFile(path: String): CachedFile` | Loads or refreshes an immutable refcounted `CachedFile` snapshot (concurrency-safe for in-flight responses; thread-safe under `-D__CXY_THREADS_ENABLED__`). |
| `head` | `func head(req: &const Request, resp: &Response, path: String, ext: String)` | Handles `HEAD` validation, caching, and headers without attaching a body. |
| `prepareResponse` | `func prepareResponse(req: &const Request, resp: &Response, cf: CachedFile, mm: &const MimeType, gzBody: String = null): Status` | Attaches a byte-range slice, cached gzip body, `SendFile`, or `OwnedChunk` payload. |
| `cacheControl` | `func cacheControl(_: &const Request, resp: &Response, cf: &const CachedFile, mm: &const MimeType, useGzip: bool = false): void` | Emits `Last-Modified`, representation-specific `ETag`, and optional `Cache-Control`. |

`FileServer` lazily caches gzip-compressed representations of compressible MIME types (`text/*`, JS, CSS, JSON, HTML, SVG, XML, WASM) whose size falls within `[compressMin, compressMax]`. Compressed static responses emit representation-specific ETags (`"<mtime>-<len>-gzip"`), handle `If-None-Match` (`304 Not Modified`) and `HEAD`, merge `Vary: Accept-Encoding`, and serve byte-`Range` requests uncompressed.
