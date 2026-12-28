# Networking (TCP, TLS & Unix Sockets)

Cxy's networking stack is built on non-blocking file descriptors integrated with the coroutine runtime (`fdWaitRead` / `fdWaitWrite`). Every blocking I/O call suspends only the current coroutine, allowing thousands of concurrent connections on a single event loop.

| Module | Purpose |
|---|---|
| `stdlib/net.cxy` | Addresses (`Address`, `IPVersion`, `unixAddress`), local/async DNS resolution, base `Socket`, `StreamSocket`, and socket output streams |
| `stdlib/tcp.cxy` | Non-blocking TCP client/server (`TcpSocket`, `TcpListener`, `tcpConnect`, `TcpError`) |
| `stdlib/ssl.cxy` | OpenSSL TLS client & server sockets (`SslContext`, `SslSocket`, `SslError`) |
| `stdlib/unix.cxy` | Unix domain stream sockets with automatic stale-socket cleanup (`UnixSocket`, `UnixListener`, `unixConnect`, `UnixError`) |

All timeouts across these modules are specified in **milliseconds**, where `0` means wait indefinitely.

---

## Core Networking (`stdlib/net.cxy`)

### Addresses & DNS Resolution

`Address` is a fixed-size value type holding an IPv4 (`sockaddr_in`), IPv6 (`sockaddr_in6`), or Unix domain (`sockaddr_un`) socket address. It evaluates truthy (`!!addr`) when valid (`family() != AF_UNSPEC!`).

```cxy
import { Address, IPVersion, unixAddress, getLocalAddress, getRemoteAddress } from "stdlib/net.cxy"

func main(): !void {
    // Parse numeric IP literals (use port 0 with TcpListener for an ephemeral port)
    var loopback = Address("127.0.0.1", 8080)
    var wildcard = Address(8080, IPVersion.V4)      // 0.0.0.0:8080
    var ipc      = unixAddress("/tmp/app.sock")

    // Resolve a local network interface by name (e.g. "lo0", "eth0") or IP literal
    var local = getLocalAddress("127.0.0.1", 9000, IPVersion.V4)

    // Non-blocking async DNS lookup (must run inside a coroutine)
    var remote = getRemoteAddress("example.com", 443, IPVersion.Any)
    if remote {
        println("Resolved: ", remote)   // e.g. 93.184.216.34:443
    }
}
```

#### `IPVersion` & `Address` API

| Symbol / Method | Signature | Description |
|---|---|---|
| `IPVersion` | `enum IPVersion { Any, V4, V6 }` | Address family filter for parsing and DNS resolution. |
| `Address()` | `func init()` | Unspecified/invalid address (`!addr`). |
| `Address(port, mode)` | `func init(port: u16, mode: IPVersion)` | Wildcard bind address (`0.0.0.0` for `Any`/`V4`, `::` for `V6`). |
| `Address(ip, port, mode)` | `func init(ip: string, port: u16, mode: IPVersion = IPVersion.Any)` | Parses a numeric IPv4/IPv6 literal. Evaluates falsy if parsing fails. |
| `unixAddress` | `func unixAddress(path: string): Address` | Builds an `AF_UNIX!` address. Evaluates falsy if `path` is null, empty, or exceeds `sun_path` (104 B on macOS, 108 B on Linux). |
| `getLocalAddress` | `func getLocalAddress(name: string, port: u16, mode: IPVersion = IPVersion.Any)` | Resolves `""` (wildcard), an IP literal, or a local interface name via `getifaddrs`. |
| `getRemoteAddress` | `async func getRemoteAddress(name: string, port: u16, mode: IPVersion = IPVersion.Any)` | Asynchronous non-blocking DNS lookup (also accepts IP literals). Prefers IPv4 under `IPVersion.Any`; falsy on failure. |
| `addr.family()` | `const func family()` | Returns `AF_INET!`, `AF_INET6!`, `AF_UNIX!`, or `AF_UNSPEC!`. |
| `addr.isUnix()` | `const func isUnix()` | Returns `true` for Unix domain addresses. |
| `addr.path()` | `const func path(): string` | Borrowed filesystem path for Unix addresses, or `""` otherwise. |
| `addr.port()` | `const func port()` | Port in host byte order (`u16`), or `0` for Unix addresses. |
| `addr.len()` | `const func len(): u64` | `sockaddr` byte length suitable for `bind` / `connect`. |
| `addr.nativeAddr()` | `func nativeAddr()` / `const func nativeAddr()` | Raw `^sockaddr` / `^const sockaddr` pointer. |
| `addr.toString(os, includePort)` | `const func toString(os: &OutputStream, includePort: bool = true)` | Formats as `ip:port` (or `ip`), or the Unix path (`"(unnamed)"` for unnamed peers). |
| `!!addr` | `const func !!()` | `true` if `family() != AF_UNSPEC!`. |

### `Socket`, `StreamSocket`, and Output Streams

`Socket` (`@nocopy`) is the base class for `StreamSocket`, `TcpSocket`, `UnixSocket`, and `SslSocket`. It owns its OS file descriptor and automatically closes it in `deinit`.

| Symbol / Method | Signature | Description |
|---|---|---|
| `configureSocket` | `func configureSocket(fd: i32)` | Enables `O_NONBLOCK` and `SO_REUSEADDR` on `fd`. |
| `sock.receive` | `func receive(buffer: ^void, size: u64, timeout: u64 = 0): u64?` | Reads up to `size` bytes, yielding if no data is ready. Returns partial byte count on `EAGAIN`/EOF, or `null` on immediate EOF, reset, timeout, or error. |
| `sock.sendBuffer` | `func sendBuffer(buffer: ^const void, size: u64, timeout: u64 = 0): u64?` | Loops until all `size` bytes are sent, yielding on `EAGAIN`. Returns total bytes written or `null` on error/timeout (`EPIPE` closes socket and sets `errno! = ECONNRESET!`). |
| `sock.send[T]` | `func send[T](data: T, timeout: u64 = 0)` | Convenience wrapper over `sendBuffer` for `string`, `strview`, `String`, and 1-byte element slices (e.g. `[u8]`). |
| `sock.sendFile` | `func sendFile(fd: i32, offset: u64, count: u64, timeout: u64 = 0): u64?` | Zero-copy OS `sendfile` on `StreamSocket` (`mmap` + `sendBuffer` on `SslSocket`). |
| `sock.wait` | `func wait(timeout: u64, state: State)` | Suspends the current coroutine until `State.AE_READABLE` or `State.AE_WRITABLE`. |
| `sock.isConnected` | `const func isConnected(): bool` | Non-blocking `MSG_PEEK \| MSG_DONTWAIT` probe returning `false` on EOF or error. |
| `sock.address()` / `sock.raw()` | `const func address()` / `const func raw()` | Borrowed `&Address` and raw `i32` descriptor (`-1` when closed). |
| `sock.close()` / `!!sock` | `virtual func close(): void` / `const func !!()` | Idempotent virtual close; truthy while non-null and open. |
| `SocketOutputStream` | `SocketOutputStream(sock: Socket, timeout: u64 = 0)` | Unbuffered `OutputStream` taking ownership of `sock` (`&&sock`); supports `<<` and `sendFile`. |
| `BufferedSocketOutputStream` | `@scoped BufferedSocketOutputStream(sock: &Socket, timeout: u64 = 0)` | Scoped buffered `OutputStream` borrowing `&Socket` (cannot outlive `sock`); flushes automatically on drop or `sync()`, and supports `sendFile`. |

```cxy
import { BufferedSocketOutputStream } from "stdlib/net.cxy"

func writeGreeting(sock: &Socket): void {
    var out = BufferedSocketOutputStream(sock, 5000)
    out << "HELLO " << 200 << "\r\n"
    out.sync()
}
```

---

## TCP Sockets (`stdlib/tcp.cxy`)

`TcpListener` accepts incoming TCP connections inside coroutines, and `tcpConnect` + `TcpSocket` establish outbound client connections.

### Echo Server & Client

```cxy
import { Address } from "stdlib/net.cxy"
import { TcpListener, TcpSocket, tcpConnect } from "stdlib/tcp.cxy"

func handleClient(conn: TcpSocket): void {
    var buf: [char, 1024] = []
    while conn {
        var n = conn.receive(buf, sizeof!(buf), 5000)
        if !n || *n == 0 {
            break
        }
        if !conn.sendBuffer(buf, *n, 5000) {
            break
        }
    }
}

func runServer(listener: &TcpListener): void {
    while listener {
        var conn = listener.accept(5000)
        if !conn {
            continue
        }
        async { handleClient(&&*conn) }
    }
}

func main(): !void {
    // Port 0 binds an OS-assigned ephemeral port
    var listener = TcpListener(Address("127.0.0.1", 0))
    if !listener.listen() {
        println("listen failed: ", strerr())
        return
    }

    var port = listener.address().port()
    async { runServer(&listener) }

    // Connect as a client
    var addr = Address("127.0.0.1", port)
    var fd = tcpConnect(addr, 5000)
    var sock = TcpSocket(fd, &&addr)

    var sent = sock.send("hello tcp".s, 5000)
    var reply: [char, 64] = []
    var n = sock.receive(reply, sizeof!(reply), 5000)
    if n {
        println("Echoed: ", strview(reply !: string, *n))
    }

    // Wakes any coroutine blocked in listener.accept()
    listener.close()
}
```

### TCP API Reference

| Symbol / Method | Signature | Description |
|---|---|---|
| `TcpSocket` | `TcpSocket(fd: i32, addr: Address)` / `TcpSocket()` | Non-blocking TCP stream socket inheriting all `StreamSocket` / `Socket` I/O methods. |
| `TcpListener` | `TcpListener(addr: Address)` | Unbound TCP server listener (`deinit` closes automatically). |
| `listener.listen` | `func listen(backlog: i32 = 127)` | Creates, configures non-blocking, binds, and listens. Updates `address()` with the assigned port when binding port `0`. Returns `false` on failure (`errno!` set). |
| `listener.accept` | `func accept(timeout: u64 = 0): TcpSocket?` | Coroutine-friendly accept. Returns `TcpSocket` or `null` on timeout (`ETIMEDOUT!`), shutdown, or error. |
| `listener.address()` | `const func address()` | Borrowed `&Address` of the bound endpoint. |
| `listener.shutdown` | `func shutdown(how: i32 = <i32>SHUT_RDWR!): void` | Shuts down and closes the listening socket, waking any coroutines blocked in `accept()`. |
| `listener.close()` | `func close(): void` | Alias for `shutdown()`. |
| `tcpConnect` | `func tcpConnect(addr: Address, timeout: u64 = 0): !i32` | Connects to `addr`, configures the socket non-blocking, and returns the owned raw `fd`. Raises `TcpError` on failure or timeout. |
| `TcpError` | `exception TcpError(msg: String)` | Raised on TCP connection/socket failures. |

---

## TLS / SSL Sockets (`stdlib/ssl.cxy`)

`stdlib/ssl.cxy` wraps OpenSSL's SSL BIO layer for non-blocking, coroutine-friendly encrypted I/O. By default, client connections verify the server's certificate chain and hostname (or IP SAN) against the system's default root CAs (honoring `SSL_CERT_FILE` and `SSL_CERT_DIR`).

### TLS Client (Default Roots, Custom CA, and mTLS)

```cxy
import { getRemoteAddress } from "stdlib/net.cxy"
import { tcpConnect } from "stdlib/tcp.cxy"
import { SslContext, SslSocket } from "stdlib/ssl.cxy"

func main(): !void {
    // Optional: customize trust store or configure mutual TLS (mTLS)
    var ctx = SslContext.create()
    // ctx.trustFile("/path/to/custom-ca.pem")
    // ctx.clientCert("/path/to/client.crt", "/path/to/client.key")

    var addr = getRemoteAddress("example.com", 443)
    var fd = tcpConnect(addr, 5000)

    // Performs async TLS handshake, sets SNI, and verifies certificate for "example.com"
    // Omit ctx.raw() to use the default thread-local client context
    var sock = SslSocket.create(fd, &&addr, "example.com", ctx.raw())

    var req = "HEAD / HTTP/1.1\r\nHost: example.com\r\nConnection: close\r\n\r\n"
    var _ = sock.send(req.s, 5000)

    var buf: [char, 1024] = []
    var n = sock.receive(buf, sizeof!(buf), 5000)
    if n && *n > 0 {
        println(strview(buf !: string, *n))
    }
}
```

> **Ownership note:** `SslSocket.create` takes ownership of `fd` and closes it automatically if the handshake or setup fails. Do not close `fd` separately after calling `SslSocket.create`.

### TLS Server Socket

`SslSocket.create` supports server-side TLS when `server: true` is passed alongside an OpenSSL server `SSL_CTX*` configured with your server certificate and private key (wrapping the raw `SSL_CTX*` in `SslContext` ensures automatic `SSL_CTX_free` on drop):

```cxy
import { Address } from "stdlib/net.cxy"
import { TcpListener } from "stdlib/tcp.cxy"
import { SslContext, SslSocket, SslError } from "stdlib/ssl.cxy"
import "openssl/ssl.h" as SSL
import "unistd.h" as unistd

func createServerContext(certFile: string, keyFile: string): !SslContext {
    var raw = SSL.SSL_CTX_new(SSL.TLS_server_method())
    if raw == null {
        raise SslError("SSL_CTX_new(TLS_server_method) failed")
    }
    var ctx = SslContext(raw)
    ctx.clientCert(certFile, keyFile)   // loads PEM cert chain + private key & checks match
    return &&ctx
}

func serveTls(listener: &TcpListener, ctx: &SslContext): void {
    while listener {
        var conn = listener.accept(5000)
        if !conn {
            continue
        }
        // Duplicate/transfer the accepted fd into SslSocket in server mode
        var fd = unistd.dup((*conn).raw())
        var peer = *((*conn).address())
        (*conn).close()

        var tls = SslSocket.create(fd, &&peer, null, ctx.raw(), server: true) catch {
            continue
        }
        var _ = tls.send("HTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nOK".s, 5000)
    }
}
```

### TLS / SSL API Reference

| Symbol / Method | Signature | Description |
|---|---|---|
| `SslContext.create()` | `@static func create(): !SslContext` | Allocates a TLS client `SSL_CTX` with `SSL_VERIFY_PEER` and system default roots. |
| `SslContext(ctx)` | `func init(ctx: ^TYPES.ssl_ctx_st)` | Wraps an existing raw OpenSSL `SSL_CTX*` (freed in `deinit`). |
| `ctx.trustFile(path)` | `func trustFile(path: string): !void` | Trusts additional CA certificates from a PEM file. |
| `ctx.trustDir(path)` | `func trustDir(path: string): !void` | Trusts additional CA certificates from a hashed CA directory (`c_rehash`). |
| `ctx.clientCert(cert, key)` | `func clientCert(certFile: string, keyFile: string): !void` | Loads a PEM certificate chain and matching PEM private key, verifying that they match. |
| `ctx.verify(on)` | `func verify(on: bool): void` | Enables (`SSL_VERIFY_PEER`) or disables (`SSL_VERIFY_NONE`) peer certificate verification. |
| `ctx.raw()` | `func raw()` | Returns the underlying `SSL_CTX*` (borrowed; valid while `ctx` is alive). |
| `SslSocket.create` | `@static func create(fd: i32, addr: Address, hostname: string = null, ctx: ^TYPES.ssl_ctx_st = sslClientCtx, server: bool = false): !SslSocket` | Wraps connected `fd` in TLS and performs the async handshake. Sets SNI + host/IP verification in client mode when `hostname != null`. |
| `sock.receive` | `func receive(buf: ^void, size: u64, timeout: u64 = 0): u64?` | Reads decrypted bytes (`0` on clean TLS EOF, `null` on timeout or error). |
| `sock.sendBuffer` | `func sendBuffer(buf: ^const void, size: u64, timeout: u64 = 0): u64?` | Encrypts and writes all `size` bytes. Passing `(null, 0)` flushes the BIO. |
| `sock.sendFile` | `func sendFile(fd: i32, offset: u64, count: u64, timeout: u64 = 0): u64?` | Sends file bytes over TLS via `mmap` + `sendBuffer` (`offset` must be page-aligned). |
| `SslError` | `exception SslError(msg: String)` | Raised on context setup, cert loading, or TLS handshake failures (includes X.509 verify reason). |

---

## Unix Domain Sockets (`stdlib/unix.cxy`)

`stdlib/unix.cxy` provides local IPC over stream Unix domain sockets (`AF_UNIX`), with safe lifecycle management:

- **Stale socket cleanup:** `UnixListener.listen()` probes the target path. If a stale socket file was left behind by a crashed process (`ECONNREFUSED`), it unlinks and replaces it automatically.
- **Safe refusal:** If another live server is listening on the path, or if the path is a regular file/directory (not a socket), `listen()` fails with `errno! = EADDRINUSE!` and leaves the existing file untouched.
- **Automatic unlink:** `close()` / `shutdown()` / `deinit` removes the socket file only if this listener created it.

### Unix Socket Server & Client

```cxy
import { unixAddress } from "stdlib/net.cxy"
import { UnixListener, UnixSocket, unixConnect } from "stdlib/unix.cxy"

func main(): !void {
    var addr = unixAddress("/tmp/cxy-ipc-demo.sock")
    var listener = UnixListener(addr)
    if !listener.listen() {
        println("UnixListener.listen failed: ", strerr())
        return
    }

    async {
        var conn = listener.accept(5000)
        if conn {
            var buf: [char, 64] = []
            var n = (*conn).receive(buf, sizeof!(buf), 5000)
            if n {
                var _ = (*conn).sendBuffer(buf, *n, 5000)
            }
        }
    }

    var fd = unixConnect(addr, 5000)
    var client = UnixSocket(fd, &&addr)
    var _ = client.send("ping".s, 5000)

    var reply: [char, 64] = []
    var n = client.receive(reply, sizeof!(reply), 5000)
    if n {
        println("Received: ", strview(reply !: string, *n))
    }

    listener.close()   // closes fd and unlinks /tmp/cxy-ipc-demo.sock
}
```

### Unix Socket API Reference

| Symbol / Method | Signature | Description |
|---|---|---|
| `UnixSocket` | `UnixSocket(fd: i32, addr: Address)` / `UnixSocket()` | Non-blocking Unix stream socket inheriting `StreamSocket` I/O (`receive`, `send`, `sendBuffer`, `sendFile`, `close`). |
| `UnixListener` | `UnixListener(addr: Address)` | Unbound Unix stream listener (`deinit` closes and unlinks its socket file). |
| `listener.listen` | `func listen(backlog: i32 = 127)` | Binds and listens on `addr`, replacing stale sockets. Returns `false` with `EINVAL!` (non-Unix address) or `EADDRINUSE!` (live listener or non-socket). |
| `listener.accept` | `func accept(timeout: u64 = 0): UnixSocket?` | Coroutine-friendly accept returning `UnixSocket` or `null` on timeout/close/error. |
| `listener.address()` | `const func address()` | Borrowed `&Address` of the bound socket path. |
| `listener.shutdown` / `close` | `func shutdown(how: i32 = <i32>SHUT_RDWR!): void` | Shuts down, closes the fd, and unlinks the socket file if created by this listener. |
| `unixConnect` | `func unixConnect(addr: Address, timeout: u64 = 0): !i32` | Connects non-blocking to a Unix socket (retrying every 10 ms on `EAGAIN` backlog full up to `timeout` ms). Raises `UnixError` on failure. |
| `UnixError` | `exception UnixError(msg: String)` | Raised on Unix socket connect or validation failures. |
