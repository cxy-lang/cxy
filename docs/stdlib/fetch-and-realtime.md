# HTTP Client (fetch), WebSockets, SSE & JSON-RPC

Cxy's standard library includes high-level HTTP client and real-time communication modules built on top of its non-blocking socket and coroutine runtime.

| Module | Purpose |
|---|---|
| `stdlib/fetch.cxy` | HTTP/1.1 & HTTPS client with one-shot `fetch`, persistent `Session`s, forms/uploads, Unix sockets, mTLS, and streaming responses |
| `stdlib/ws.cxy` | RFC 6455 WebSocket client (`wsConnect`, `WebSocketClient`) and HTTP server upgrade (`wssUpgrade`, `WebSocket`) |
| `stdlib/sse.cxy` | Server-Sent Events wire formatting (`SseEvent`), HTTP server streaming (`SseServer`, `SseConnection`), and client (`SseStream`, `SseClient`) |
| `stdlib/jsonrpc.cxy` | Compile-time-typed JSON-RPC 2.0 TCP client and async server powered by the `jsonrpc` compiler plugin |

---

## HTTP Client (`stdlib/fetch.cxy`)

`stdlib/fetch.cxy` supports `http://`, `https://`, and local `http+unix://` endpoints.

### One-Shot Requests (`fetch`)

By default, `fetch` issues a `GET` request. Prefix the URL with `@METHOD ` (e.g. `@POST `, `@PUT `, `@PATCH `, `@DELETE `) to select another HTTP method, and pass an optional `RequestBuilder` callback to set headers, query arguments, or a body.

```cxy
import { fetch, Request } from "stdlib/fetch.cxy"

func main(): !void {
    // Simple GET
    var resp = fetch("https://httpbin.org/get".s)
    if resp.ok() {
        println("Status: ", resp.statusCode())
        println(resp.body())
    }

    // POST with JSON body, custom header, and query parameter
    var created = fetch("@POST https://httpbin.org/post".s, (req: &Request): !void => {
        req.header("Authorization", "Bearer my-token")
        req.arg("source", "cxy")
        req.setContentType("application/json")
        req.body() << """{"name": "cxy", "fast": true}"""
    })
    println("POST status: ", created.statusCode())
}
```

> **Note:** `fetch` does not automatically follow HTTP redirects (`3xx`). `resp.ok()` returns `true` specifically for `200 OK`; check `resp.statusCode()` or `resp.status()` for other `2xx` codes such as `201 Created` or `204 No Content`.

### Persistent Sessions, TLS, and Unix Sockets

Use `Session` when making multiple requests to the same host to reuse the underlying TCP/TLS/Unix connection and default headers.

```cxy
import { Session, Request } from "stdlib/fetch.cxy"
import { Method } from "stdlib/http.cxy"
import { SslContext } from "stdlib/ssl.cxy"

func main(): !void {
    // Persistent HTTPS session with a custom CA or mTLS client cert
    var tls = SslContext.create()
    tls.trustFile("/etc/ssl/custom-ca.pem")

    var sess = Session.create("https://api.example.com", timeout: 10000)
    sess.tls(&&tls)
    sess.userAgent("my-app/1.0")
    sess.header("Accept", "application/json")

    var r1 = sess.perform(Method.Get, "/v1/users".s)
    var r2 = sess.perform(Method.Post, "/v1/users".s, (req: &Request): !void => {
        req.setContentType("application/json")
        req.body("""{"name":"alice"}""")
    })

    // HTTP over a Unix domain socket (e.g. Docker daemon)
    var docker = Session.createUnix("/var/run/docker.sock".s, timeout: 5000)
    var info = docker.perform(Method.Get, "/version".s)
    println(info.body())

    // Equivalent one-shot URL form (percent-encode `/` as `%2F`)
    var ping = fetch("http+unix://%2Fvar%2Frun%2Fdocker.sock/_ping".s)
    println("Ping: ", ping.body())
}
```

### Forms, File Uploads, Binary Bodies, and Streaming Responses

A `Request` accepts at most one body type: `body(...)`, `setBytes(...)`, `setForm(...)`, or `setFile(...)` (setting a second raises `HttpError`).

`Form` starts in `application/x-www-form-urlencoded` mode and automatically switches to `multipart/form-data` as soon as a typed text field, disk file upload, or in-memory blob part is added.

```cxy
import { fetch, Request, Form, Session } from "stdlib/fetch.cxy"
import { Method } from "stdlib/http.cxy"
import { Path } from "stdlib/path.cxy"

func uploadExample(): !void {
    var resp = fetch("@POST https://httpbin.org/post".s, (req: &Request): !void => {
        var form = Form(String("cxy-boundary-1234"))
        form.add(String("title"), String("Report"))
        form.add(String("meta"), String("""{"v":1}"""), "application/json".s)
        form.upload(String("doc"), Path("/tmp/report.pdf"), "application/pdf".s)
        req.setForm(&&form)
    })
    println("Upload status: ", resp.statusCode())
}

func streamDownload(sess: &Session): !void {
    var total = 0`u64
    // Streaming writer protocol:
    //   1. (null, contentLength) on headers complete -> return true to continue, false to abort
    //   2. (buf, len) per body chunk                 -> return false to continue, true to abort
    //   3. (null, 0) on message complete
    var resp = sess.perform(Method.Get, "/large-file.bin".s, null, (buf: ^const char, size: u64): bool => {
        if buf == null {
            return true   // accept response on headers complete
        }
        total += size
        return false      // keep receiving chunks
    })
    println("Streamed ", total, " bytes (status ", resp.statusCode(), ")")
}
```

### Automatic Compression & Decompression

`Session` automatically advertises `Accept-Encoding: gzip, deflate` and transparently inflates `gzip`, `x-gzip`, and `deflate` responses in a single streaming pass—working identically for buffered `resp.body()` and streaming `WriterFn` callbacks without double buffering. It skips sending `Accept-Encoding` when you set `Accept-Encoding` or `Range` manually, when `req.rawBody(true)` / `sess.autoDecompress(false)` is active, on `HEAD` and `CONNECT` requests, on protocol upgrades (`Upgrade` / `Connection: Upgrade`), and on Server-Sent Events (`Accept: text/event-stream`).

```cxy
import { Session, Request } from "stdlib/fetch.cxy"
import { Method } from "stdlib/http.cxy"
import { Format } from "stdlib/compress.cxy"

func compressionExample(): !void {
    var sess = Session.create("https://api.example.com")
    sess.maxDecompressedSize(32`u64 * 1024 * 1024) // bomb guard (default 64 MiB)

    // Auto-decompressed response
    var resp = sess.perform(Method.Get, "/v1/feed".s)
    println("Was compressed on wire: ", resp.wasDecompressed())

    // Keep raw compressed wire bytes for a single request
    var raw = sess.perform(Method.Get, "/archive.json".s, (req: &Request): !void => {
        req.rawBody(true)
    })

    // Compress an outgoing POST body with gzip (sets Content-Encoding: gzip)
    var pushed = sess.perform(Method.Post, "/v1/ingest".s, (req: &Request): !void => {
        req.setContentType("application/json")
        req.body("""{"events":[...]}""")
        req.compressBody(Format.Gzip)
    })
}
```

### HTTP Client API Reference

| Symbol / Method | Signature | Description |
|---|---|---|
| `fetch` | `func fetch(url: strview, builder: RequestBuilder = null, tls: SslContext = null): !Response` | One-shot HTTP/HTTPS/`http+unix://` request. Prefix `url` with `@METHOD ` for non-GET methods. |
| `RequestBuilder` | `type RequestBuilder = func(req: &Request) -> !void` | Callback invoked to populate headers, query parameters, and body before sending. |
| `Session.create` | `@static func create(url: strview, timeout: u64 = 20000.u64): !Session` | Creates a session for a base URL (`http://`, `https://`, or `http+unix://<encoded-path>`). `timeout` in ms. |
| `Session.createUnix` | `@static func createUnix(path: strview, timeout: u64 = 20000.u64): !Session` | Creates a session targeting a Unix domain socket (`Host: localhost`, no TLS). |
| `sess.tls` | `func tls(ctx: SslContext): void` | Configures a custom `SslContext` for subsequent HTTPS connections. |
| `sess.header` / `userAgent` / `language` | `func header(name: String, value: String)` | Sets default headers sent on every request in the session. |
| `sess.autoDecompress` / `maxDecompressedSize` | `autoDecompress(enabled: bool)` / `maxDecompressedSize(maxBytes: u64)` | Toggles automatic `Accept-Encoding` + response inflation (default `true`) and sets the bomb-guard byte cap (default `64 MiB`). |
| `sess.perform` | `func perform(method: Method, resource: strview, builder: RequestBuilder = null, @escaping writer: WriterFn = null): !Response` | Sends an HTTP request on the session (lazily connecting) and returns the parsed `Response`. |
| `sess.head` | `func head(resource: strview)` / `head(resource, hdrs)` | Convenience `HEAD` request. |
| `sess.connect` | `func connect()` / `connect(hdrs: &const HeaderMap): !void` | Sends `CONNECT /` and requires `200 OK`. |
| `sess.takeSocket` / `takeSocketAndPending` | `func takeSocket(): Socket` / `func takeSocketAndPending(): (Socket, String)` | Detaches the underlying socket (and any post-header unread bytes) for protocol upgrades or SSE. |
| `sess.resetConnection` | `func resetConnection()` | Closes the active socket so the next `perform` reconnects. |
| `req.header` / `setContentType` / `arg` | `header(k, v)`, `setContentType(v)`, `arg(k, v)` | Sets request headers, `Content-Type`, or percent-encoded URL query arguments. |
| `req.body` | `func body(value: String = null): !&String` | Initializes and returns a mutable `&String` body buffer. |
| `req.setBytes` | `func setBytes(data: [u8], contentType: String = null): !void` | Sets a binary-safe byte slice body (defaults to `application/octet-stream`). |
| `req.setForm` / `setFile` | `setForm(fm: Form): !void` / `setFile(path: Path, contentType: String): !void` | Sets a `Form` or streamed disk file as the request body. |
| `req.rawBody` / `maxDecompressedSize` | `rawBody(raw: bool)` / `maxDecompressedSize(maxBytes: u64)` | Per-request opt-out of automatic decompression or custom bomb-guard limit. |
| `req.compressBody` | `func compressBody(fmt: Format = Format.Gzip, level: i32 = LEVEL_DEFAULT)` | Compresses an in-memory request body and sets `Content-Encoding` (`gzip`/`deflate`). |
| `Form` | `Form(boundary: String)` | Builder with `add(k, v)`, `add(k, v, contentType)`, `upload(name, path, contentType)`, `upload(name, filename, bytes, contentType)`. |
| `resp.ok()` / `statusCode()` / `status()` | `const func ok()`, `statusCode()`, `status()` | Response status (`ok()` checks `200 OK`). |
| `resp.body()` / `bytes()` / `wasDecompressed()` | `body()`, `bytes(): [u8]`, `wasDecompressed(): bool` | Buffered body, binary-safe `[u8]` slice, and whether the body was transparently inflated. |
| `resp.header(name)` | `func header(name: String)` | Case-insensitive header lookup returning `&String?`. |

---

## WebSockets (`stdlib/ws.cxy`)

`stdlib/ws.cxy` implements RFC 6455 WebSocket framing, masking, fragmentation reassembly, automatic Ping/Pong handling, and close handshakes for both servers (upgrading `stdlib/http.cxy` requests) and clients (`ws://` and `wss://`).

### WebSocket Server (`wssUpgrade`)

Call `wssUpgrade` inside an `stdlib/http.cxy` route handler. `Application` must be a `class` implementing any subset of the lifecycle hooks (`onOpen`, `onConnect`, `onMessage`, `onBinary`, `onClose`), discovered at compile time.

```cxy
import { Server, Config, Request, Response, Address } from "stdlib/http.cxy"
import { wssUpgrade, WebSocket } from "stdlib/ws.cxy"

struct ClientCtx {
    room: String
}

class ChatApp {
    func `init`() {}

    func onOpen(ws: &WebSocket[ClientCtx]): bool {
        println("Joined room: ", ws.context().room)
        return true   // return false to close with 1008 Policy Violation
    }

    func onMessage(ws: &WebSocket[ClientCtx], msg: strview): void {
        ws.send(f"[{ws.context().room}] {msg}") catch discard
    }

    func onBinary(ws: &WebSocket[ClientCtx], data: ^const void, size: u64): void {
        ws.sendBinary(data, size) catch discard
    }

    func onClose(ws: &WebSocket[ClientCtx], code: u16, reason: strview): void {
        println("Disconnected (", code, "): ", reason)
    }
}

func main(): !void {
    var app = ChatApp()
    var server = Server[](Config{ address: Address("127.0.0.1", 8080) })

    server("GET /ws/{room}", |&app|(req: &const Request, resp: &Response) => {
        var room = req.param("room")
        var ctx = ClientCtx{ room: room ? String(*room) : String("general") }
        wssUpgrade(req, resp, &app, &&ctx)
    })

    server.start()
}
```

### WebSocket Client (`wsConnect`)

`wsConnect` performs the HTTP `101 Switching Protocols` handshake (over plain TCP for `ws://` or TLS for `wss://`) and returns a `WebSocketClient`. Call `client.listen()` to run the frame loop.

```cxy
import { wsConnect, WebSocketClient } from "stdlib/ws.cxy"
import { Session } from "stdlib/fetch.cxy"

class EchoClient {
    func `init`() {}

    // Optional: add auth headers or custom TLS before the upgrade handshake
    func configureSession(sess: &Session): void {
        sess.header("Authorization", "Bearer secret")
    }

    func onMessage(msg: strview): void {
        println("Received: ", msg)
    }

    func onPong(data: strview): void {
        println("Pong: ", data)
    }

    func onClose(code: u16, reason: strview): void {
        println("Closed (", code, "): ", reason)
    }
}

func main(): !void {
    var app = EchoClient()
    var client = wsConnect("ws://127.0.0.1:8080/ws/lobby".s, &app)
    client.send("hello world")
    client.ping("hb".s)
    client.listen()   // runs until closed; strview args are valid only during callbacks
}
```

### WebSocket API Reference

| Symbol / Method | Signature | Description |
|---|---|---|
| `Opcode` | `enum Opcode : u8 { Continuation, Text, Binary, Close, Ping, Pong }` | RFC 6455 frame opcodes. |
| `wssUpgrade` | `func wssUpgrade[Application, Context](req: &const Request, resp: &Response, app: &Application, ctx: Context): bool` | Upgrades an HTTP request to WebSocket via a `@scoped` `WebSocketConnection` adapter. Validates RFC 6455 headers (`400 Bad Request` on failure). Moves `ctx` into `WebSocket[Context]` (`&&`); `app` must outlive the connection. |
| `wsConnect` | `func wsConnect[Application](url: strview, app: &Application): !WebSocketClient` | Connects to `ws://` or `wss://` (backed by a `@scoped` `WebSocketStream[Application]`) and validates `Sec-WebSocket-Accept`. Returns `null` if `onOpen`/`onConnect` rejects. |
| `WebSocket[Context]` | `init(sock: Socket, context: Context, isClient: bool = false)`, `send(msg)`, `sendBinary(data, size)`, `ping(data)`, `pong(data)`, `close(code = 1000, reason = "")`, `context(): &Context`, `socket()`, `isClosed()` | Server-side connection handle owning both its `Socket` and `Context` (moved via `&&` into `init`). `ws.context()` returns `&Context`, allowing `@weak WebSocket[This]` back-references from `Context` without reference cycles. `send` accepts `strview`, `String`, or `string`. |
| `WebSocketClient` | `send(msg)`, `sendBinary(data, size)`, `ping(data)`, `pong(data)`, `close(code = 1000, reason = "")`, `listen()`, `socket()`, `isClosed()` | Client-side connection handle (always masks outgoing frames per RFC 6455). |
| `computeAcceptHeader` | `func computeAcceptHeader(key: strview): String` | Computes `Base64(SHA1(key + GUID))`. |
| `WebSocketError` | `exception WebSocketError(msg: String)` | Raised on handshake or frame send failures. |

> **Lifetime & `@scoped` note:** `WebSocketConnection` (server upgrade adapter) and `WebSocketStream` (client stream returned by `wsConnect`) are `@scoped` because they borrow `&Application`. Because `WebSocket[Context]` owns its `Context` by move (`&&`), if your `Context` needs a handle back to the socket, store `@weak WebSocket[MyContext]` to avoid reference cycles.

**Compile-time `Application` hooks:**
- **Server (`wssUpgrade`):** `onOpen(&WebSocket[Context]) -> bool`, `onConnect(&WebSocket[Context]) -> bool`, `onMessage(&WebSocket[Context], strview)`, `onBinary(&WebSocket[Context], ^const void, u64)`, `onClose(&WebSocket[Context], u16, strview)`.
- **Client (`wsConnect`):** `configureSession(&Session)`, `onOpen(WebSocketClient) -> bool`, `onConnect() -> bool`, `onMessage(strview)`, `onPong(strview)`, `onClose(u16, strview)`.

---

## Server-Sent Events (`stdlib/sse.cxy`)

`stdlib/sse.cxy` implements unidirectional text event streaming over HTTP (`text/event-stream`) for both servers and clients.

### SSE Server (`SseServer`)

`SseServer[Application, Context]` is an `stdlib/http.cxy` `Upgrade` handler. `Application` must be a `class` providing `createContext(): Context`, plus optional `onOpen`, `onConnect`, `onStream`, and `onClose` hooks.

```cxy
import { Server, Config, Request, Response, Address } from "stdlib/http.cxy"
import { SseServer, SseConnection, SseEvent } from "stdlib/sse.cxy"

struct StreamCtx {
    sentCount: u32 = 0
}

class TickerApp {
    func `init`() {}

    func createContext(): StreamCtx => StreamCtx{}

    func onStream(conn: &SseConnection[StreamCtx]): void {
        for const i in 0..5 {
            if conn.isClosed() {
                break
            }
            var ev = SseEvent(
                data: f"tick {i}\nline 2",
                event: String("tick"),
                id: f"{i}",
                retry: 3000
            )
            conn.sendEvent(&ev) catch break
            conn.context().sentCount += 1
            sleepAsync(1000)
        }
        conn.comment("bye".s) catch discard
    }
}

func main(): !void {
    var sse = SseServer[TickerApp, StreamCtx](TickerApp())
    var server = Server[](Config{ address: Address("127.0.0.1", 8080) })

    server("GET /events", |&sse|(req: &const Request, resp: &Response) => {
        sse.upgrade(req, resp)
    })

    server.start()
}
```

### SSE Client (`SseStream`)

`SseStream[Application].connect(url, app)` connects over HTTP or HTTPS, sends `Accept: text/event-stream`, preserves any events arriving in the same packet as the response headers, and dispatches parsed events in `listen()`.

```cxy
import { SseStream, SseClient } from "stdlib/sse.cxy"
import { HashMap } from "stdlib/hash.cxy"

class EventListener {
    - _headers = HashMap[String, String]()

    func `init`() {
        _headers.["Authorization"] = String("Bearer token")
    }

    // Optional: attach extra request headers (e.g. Authorization, Last-Event-ID)
    func headers(): &HashMap[String, String] => &_headers

    func onOpen(client: &SseClient): bool {
        println("SSE stream opened")
        return true
    }

    func onEvent(client: &SseClient, event: strview, data: strview, id: strview): void {
        println("[", event, " #", id, "] ", data)
    }

    func onComment(client: &SseClient, text: strview): void {
        println("heartbeat: ", text)
    }

    func onClose(client: &SseClient): void {
        println("SSE closed (last id: ", client.lastEventId(), ")")
    }
}

func main(): !void {
    var stream = SseStream[EventListener].connect("http://127.0.0.1:8080/events".s, EventListener())
    stream.listen()
}
```

### SSE API Reference

| Symbol / Method | Signature | Description |
|---|---|---|
| `SseEvent` | `SseEvent(data: String = null, event: String = null, id: String = null, retry: u32 = 0)` | SSE wire payload; splits multi-line `data` across multiple `data:` lines. `retry` is in ms (`0` omits `retry:`). |
| `SseServer[App, Ctx]` | `SseServer(app: App)` / `upgrade(req, resp): bool` | HTTP `Upgrade` handler (`App` must define `createContext(): Ctx`). Optional hooks: `onOpen`, `onConnect`, `onStream`, `onClose`. |
| `SseConnection[Ctx]` | `@scoped` — `send(data)`, `emit(event, data, id = "".s)`, `sendEvent(&ev)`, `comment(text)`, `close()`, `isClosed()`, `context()`, `socket()` | Scoped server-side stream handle borrowing `&Ctx` (cannot escape the connection lifecycle). All send helpers safely split multi-line `data`; use `sendEvent` when setting `retry`. |
| `SseStream[App]` | `@static func connect(url: strview, app: App): !SseStream[App]`, `listen(): void` | SSE HTTP/HTTPS client. Optional hooks on `App`: `headers()`, `onOpen`, `onEvent`, `onMessage`, `onComment`, `onClose`. |
| `SseClient` | `socket()`, `isClosed()`, `lastEventId()`, `close()` | Client handle passed to `SseStream` callbacks; tracks the latest `id:` received. |
| `SseError` | `exception SseError(msg: String)` | Raised on non-200 SSE responses or socket write failures. |

---

## JSON-RPC 2.0 (`stdlib/jsonrpc.cxy`)

`stdlib/jsonrpc.cxy` provides a coroutine-based JSON-RPC 2.0 server and client over TCP, backed by the built-in `jsonrpc` compiler plugin (`plugins/jsonrpc.cxy`).

Annotate non-static methods on a shared API `class` with `@api`. At compile time, the plugin generates:
- Typed proxy methods on `JSONRPCClient[T]` (returning `!ReturnType`).
- Parameter-unmarshaling dispatch wrappers on `JSONRPCServer[T]` supporting both named JSON objects and positional JSON arrays.

### Defining an API, Server, and Client

```cxy
import { Address } from "stdlib/net.cxy"
import { server, connect, JsonRpcError } from "stdlib/jsonrpc.cxy"

class CalculatorApi {
    func `init`() {}

    @api
    func add(a: i64, b: i64): i64 => a + b

    @api
    func divide(a: f64, b: f64): !f64 {
        if b == 0.0 {
            raise JsonRpcError(-32000, String("division by zero"))
        }
        return a / b
    }
}

func runServer(): void {
    var srv = server(Address("127.0.0.1", 9000), CalculatorApi())
    srv.start()   // spawns an async coroutine per client connection
}

func runClient(): !void {
    var client = connect[CalculatorApi](Address("127.0.0.1", 9000), timeout: 5000)

    // 1. Plugin-generated typed RPC methods
    var sum = client.add(20, 22)
    println("20 + 22 = ", sum)

    // 2. Dynamic single call via submit[R]
    var quotient = client.submit[f64]("divide", ("a", 10.0), ("b", 4.0))
    println("10 / 4 = ", quotient)

    // 3. Batch call (returns Vector[Response])
    var batchRes = client.batch(
        ("add", (("a", 1), ("b", 2))),
        ("add", (("a", 10), ("b", 5)))
    )
    println("Batch responses: ", batchRes.size())
}
```

### JSON-RPC API Reference

| Symbol / Method | Signature | Description |
|---|---|---|
| `server[T]` | `func server[T](addr: Address, api: T)` | Constructs a `JSONRPCServer[T]` taking ownership of `api` (`T` must be a `class`). |
| `JSONRPCServer[T].start` | `func start()` | Listens on `addr` (backlog 1024) and spawns an `async` coroutine per connection until closed. |
| `JSONRPCServer[T].handle` | `func handle(method: strview, params: &const Value): RpcError \| Value` | Dispatches a single `@api` method in-process, converting `JsonRpcError` and other exceptions into `RpcError`. |
| `JSONRPCServer[T].handleRequest` | `func handleRequest(obj: &const Value): Response` | Validates a parsed JSON-RPC `"2.0"` request object and dispatches it. |
| `connect[T]` | `func connect[T](address: Address, timeout: i64 = 0): !JSONRPCClient[T]` | Connects via TCP and returns a typed `JSONRPCClient[T]` (`timeout` in ms, `0` = wait indefinitely). |
| `JSONRPCClient[T].<method>` | Generated by `jsonrpc` plugin | One typed method per `@api` method on `T`, returning `!ReturnType`. |
| `JSONRPCClient[T].submit[R]` | `func submit[R](method: string, ...args: auto): !R` | Dynamic RPC call taking `(paramName, value)` tuples and casting the JSON result to `R`. |
| `JSONRPCClient[T].batch` | `func batch(...reqs: auto): !Vector[Response]` | Sends a JSON-RPC 2.0 batch array where each request is `(method,)` or `(method, ((name, val), ...))`. |
| `JsonRpcError` | `exception JsonRpcError(code: i32, msg: String)` | Protocol or remote API error carrying a numeric JSON-RPC error code. |
| `JsonRpcInternalError` | `exception JsonRpcInternalError(msg: String)` | Internal framework error exception. |

### Error Code & Limit Macros

| Macro | Value | Description |
|---|---|---|
| `CXY_JSON_RPC_VERSION!` | `"2.0"` | Protocol version string. |
| `MAX_PAYLOAD_SIZE!` | `1048576` (1 MiB) | Maximum incoming payload bytes accepted by `JSONRPCServer.receive()` (overridable via `#define`). |
| `CXY_JSON_RPC_PARSE_ERROR!` | `-32700` | Invalid JSON received. |
| `CXY_JSON_RPC_INVALID_REQUEST!` | `-32600` | Request object is not a valid JSON-RPC 2.0 request. |
| `CXY_JSON_RPC_METHOD_NOT_FOUND!` | `-32601` | No `@api` method matched `method`. |
| `CXY_JSON_RPC_INVALID_PARAMS!` | `-32002` | Missing, out-of-bounds, or type-mismatched parameter. |
| `CXY_JSON_RPC_INTERNAL_ERROR!` | `-32603` | Uncaught non-`JsonRpcError` exception or transport failure. |
| `CXY_JSON_RPC_API_ERROR!` | `-32000` | Application/API-defined error code base. |
