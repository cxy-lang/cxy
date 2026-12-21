# Crypto, Encoding, SQLite, Atomics & Testing

Security, encoding, persistence, lock-free concurrency, and test assertion utilities in the Cxy standard library:

- **`stdlib/crypto.cxy`** — OpenSSL-backed SHA-1/256/512, HMAC-SHA256/512, CSPRNG (`RAND_bytes`), and constant-time comparison.
- **`stdlib/base64.cxy`** — Standard Base64, URL-safe Base64, and `application/x-www-form-urlencoded` percent encoding/decoding.
- **`stdlib/jwt.cxy`** — HS256 JSON Web Token creation, verification, and decoding.
- **`stdlib/sqlite.cxy`** — Embedded SQLite3 driver with prepared statements, typed `@sql` struct mapping, and RAII transactions.
- **`stdlib/atomic.cxy`** — Lock-free `Atomic[T]`, `AtomicFlag`, `MemoryOrder`, and memory fences.
- **`stdlib/testing.cxy`** — Test-only assertion macros (`assertEq!`..`assertGte!`, `assertThrows!`).

---

## Cryptography (`stdlib/crypto.cxy`)

`stdlib/crypto.cxy` wraps OpenSSL (`libcrypto`, linked automatically via `@__cc:clib "crypto"`). All fallible operations raise `CryptoError(code: u64, msg: String = null)`, which formats the OpenSSL error code lazily on `what()`.

### Quick Start

```cxy
import {
    SHA256, SHA256Digest, HMAC_256, RAND_bytes, constantTimeEqual
} from "stdlib/crypto.cxy"

func main(): !void {
    // 1. SHA-256 hash
    var msg = "hello cxy".s
    var digest = SHA256Digest{}
    SHA256(&digest, msg.data(), msg.size())
    println("sha256 hex: ", digest.hex())
    println("sha256 b64: ", digest.b64())

    // 2. HMAC-SHA256 authentication tag + constant-time check
    var tag = SHA256Digest{}
    HMAC_256(&tag, "super-secret".s, msg.data(), msg.size())
    var expected = tag.hex()
    println("valid: ", constantTimeEqual(expected.s(), tag.hex().s()))

    // 3. Cryptographically secure random bytes
    var nonce = RAND_bytes(32)
    println("generated ", nonce.size(), " random bytes")
}
```

### API Reference

| Symbol | Signature / Fields | Description |
|---|---|---|
| `CryptoError` | `exception CryptoError(code: u64, msg: String = null)` | Raised on OpenSSL failures; formats `ERR_error_string_n(code)` when `msg == null`. |
| `SHA1Digest` / `SHA256Digest` / `SHA512Digest` | `hash: [u8, 20\|32\|64]`, `hex(): String`, `b64(): String`, `toString(os: &OutputStream, b64: bool)`, `str(os)` | Fixed-size digest structs (`str` formats as hex; note `SHA512Digest.toString` is non-`const`). |
| `SHA1` | `func SHA1(digest: &SHA1Digest, data: ^const void, len: u64): !void` | Computes 20-byte SHA-1 digest into `digest`. |
| `SHA256` | `func SHA256(digest: &SHA256Digest, data: ^const void, len: u64): !void` | Computes 32-byte SHA-256 digest into `digest`. |
| `SHA512` | `func SHA512(digest: &SHA512Digest, data: ^const void, len: u64): !void` | Computes 64-byte SHA-512 digest into `digest`. |
| `HMAC_256` | `func HMAC_256(digest: &SHA256Digest, key: strview, data: ^const void, len: u64): !void` | Computes 32-byte HMAC-SHA256 tag via OpenSSL EVP MAC. |
| `HMAC_512` | `func HMAC_512(digest: &SHA512Digest, key: strview, data: ^const void, len: u64): !void` | Computes 64-byte HMAC-SHA512 tag via OpenSSL EVP MAC. |
| `RAND_bytes` | `func RAND_bytes(len: u64): !Bytes` | Generates `len` CSPRNG bytes (`len` cast to `i32` for OpenSSL). |
| `constantTimeEqual` | `func constantTimeEqual(a: strview, b: strview): bool` | Constant-time byte comparison via `CRYPTO_memcmp` (returns `false` immediately if lengths differ). |

---

## Base64 & Percent Encoding (`stdlib/base64.cxy`)

`stdlib/base64.cxy` streams encoded/decoded bytes into any `&OutputStream` (such as `&String`). Generic string functions accept `string`, `strview`, or `String`; `*Buffer` variants accept raw `(^const void, u64)` slices.

### Quick Start

```cxy
import {
    encode, decode, urlEncode, percentEncode, percentDecode
} from "stdlib/base64.cxy"

func main(): !void {
    var raw = "hello world?".s
    var b64 = String()
    var back = String()
    encode(&b64, &raw)
    decode(&back, &b64)
    println(b64, " -> ", back)

    var qs = String()
    var decoded = String()
    var query = "q=hello world&lang=cxy".s
    percentEncode(&qs, &query)
    percentDecode(&decoded, &qs)
    println("form-encoded: ", qs, " -> ", decoded)
}
```

### API Reference

| Function | Signature | Description |
|---|---|---|
| `Base64Error` | `exception Base64Error(msg: string)` | Raised by `decode` / `decodeBuffer` / `urlDecode` / `urlDecodeBuffer` on invalid characters. |
| `encode` / `encodeBuffer` | `encode[T](os: &OutputStream, value: &const T)` / `encodeBuffer(os, data, size)` | Standard Base64 (`+`, `/`, `=` padding). |
| `decode` / `decodeBuffer` | `decode[T](os: &OutputStream, value: &const T): !void` / `decodeBuffer(os, data, size): !void` | Decodes standard Base64 (input should be a multiple of 4 bytes). |
| `urlEncode` / `urlEncodeBuffer` | `urlEncode[T](os, value)` / `urlEncodeBuffer(os, buf, size)` | URL-safe Base64 (`-`, `_`, no `=` padding). |
| `urlEncodeSize` | `func urlEncodeSize(size: u64): u64` | Upper-bound buffer size (`2 * size`) for URL-safe Base64 output. |
| `urlDecode` / `urlDecodeBuffer` | `urlDecode[T](os, value): !void` / `urlDecodeBuffer(os, buf, size): !void` | Decodes unpadded Base64. **Note:** currently uses the standard `+`/`/` lookup table rather than `-`/`_`. |
| `percentEncode` / `percentEncodeBuffer` | `percentEncode[T](os, value)` / `percentEncodeBuffer(os, buf, size)` | `application/x-www-form-urlencoded` encoding (space -> `+`, keeps `A-Za-z0-9-_.~`, others `%XX`). |
| `percentEncodeSize` / `percentEncodeSizeBuffer` | `percentEncodeSize[T](value): u64` / `percentEncodeSizeBuffer(buf, size): u64` | Exact byte count produced by `percentEncode`. |
| `percentDecode` / `percentDecodeBuffer` | `percentDecode[T](os, value)` / `percentDecodeBuffer(os, buf, size)` | Decodes `+` to space and `%XX` hex pairs (leaves malformed `%` sequences literal without raising). |

---

## JSON Web Tokens (`stdlib/jwt.cxy`)

`stdlib/jwt.cxy` encodes, verifies, and decodes HS256 (HMAC-SHA256) JWTs using `stdlib/crypto.cxy`, `stdlib/base64.cxy`, `stdlib/json.cxy`, and `stdlib/value.cxy`.

### Quick Start

```cxy
import { Jwt, verify, decode, JwtError } from "stdlib/jwt.cxy"
import Value from "stdlib/value.cxy"

func main(): !void {
    var secret = "my-signing-secret".s

    var tok = Jwt()
    tok.payload().iss = "api.example.com".S
    tok.payload().sub = "user-42".S
    tok.payload().exp = 1900000000
    tok.claim("role".S, Value("admin"))

    var encoded = tok.encode(secret)
    println("token: ", encoded)

    if verify(encoded.s(), secret) {
        var parsed = Jwt()
        if decode(&parsed, encoded.s(), secret) {
            println("sub:  ", parsed.payload().sub)
            println("role: ", parsed.claim("role".S)&.asString())
        }
    }
}
```

### API Reference

| Symbol | Signature / Members | Description |
|---|---|---|
| `JwtError` | `exception JwtError(msg: String)` | Raised when token structure is malformed (missing `.` or not 3 parts). |
| `Jwt.init` | `func init(typ: String = "JWT".S, alg: String = "HS256".S)` | Constructs a `Jwt` with header `typ` and `alg`. |
| `payload()` | `func payload()` / `const func payload()` | Accesses standard payload fields: `iss`, `sub`, `aud`, `jti` (`String`), `exp`, `nbf`, `iat` (`u64`), and `claims` (`Value`). |
| `header()` / `typ()` / `alg()` | `const` accessors | Borrowed const references to header fields. |
| `claim` | `func claim(key: String, value: Value)` / `func claim(key: String)` | Sets or retrieves a custom claim stored under `payload.claims`. |
| `claims()` | `func claims()` / `const func claims()` | Borrowed reference to the custom `claims` `Value` map. |
| `encode` | `func encode(secret: strview): !String` | Serializes header + payload and signs with HMAC-SHA256 using `secret`. |
| `verify` | `pub func verify(token: strview, secret: strview): !bool` | Constant-time HS256 signature verification; returns `false` on mismatch, raises `JwtError`/`CryptoError` on invalid input/HMAC error. |
| `decode` | `pub func decode(jwt: &Jwt, token: strview, secret: strview): !bool` | Verifies signature and decodes header + payload into `jwt`; returns `false` on signature mismatch (leaving `jwt` unchanged). |

> **Security notes:**
> - `encode`, `verify`, and `decode` always use HS256 regardless of `alg()`.
> - `verify` and `decode` do **not** check `exp`, `nbf`, or `alg` — validate timestamps and issuer/audience in your application code after decoding.
> - Custom claims added via `claim()` are serialized under a nested `"claims"` object inside the JWT payload.

---

## SQLite3 (`stdlib/sqlite.cxy`)

`stdlib/sqlite.cxy` wraps `libsqlite3` (linked via `@__cc:clib "sqlite3"`) with RAII `Database`, `Statement`, and `SqliteTransaction` handles, positional parameter binding, optional/NULL support, and compile-time `@sql(id: N)` struct row mapping.

### Quick Start

```cxy
import { Database, SqliteTransaction, SqliteError } from "stdlib/sqlite.cxy"
import { Vector } from "stdlib/vector.cxy"

struct Task {
    @sql(id: 0)
    id: i64 = 0
    @sql(id: 1)
    title: String = null
    @sql(id: 2)
    note: String? = null
}

func main(): !void {
    var db = Database.open(":memory:".s)
    db.exec("CREATE TABLE tasks (id INTEGER PRIMARY KEY, title TEXT NOT NULL, note TEXT)")

    // Explicit-commit transaction (autoCommit = false rolls back on drop if commit() is not reached)
    {
        var tx = SqliteTransaction(&db, autoCommit: false)
        var note: String? = "first release".S
        var noNote: String? = null
        tx.exec("INSERT INTO tasks (title, note) VALUES (?, ?)", "ship".S, note)
        tx.exec("INSERT INTO tasks (title, note) VALUES (?, ?)", "celebrate".S, noNote)
        tx.commit()
    }

    println("lastInsertId = ", db.lastInsertId(), ", changes = ", db.changes())

    // Reusable prepared statement + draining rows into a Vector[Task] with >>
    var query = db.stmt("SELECT id, title, note FROM tasks WHERE id >= ? ORDER BY id")
    query(1)

    var rows = Vector[Task]()
    query >> &rows
    for const row, _ in rows {
        println("#", row.id, " ", row.title, " (", row.note ? (*row.note).s() : "none".s, ")")
    }
}
```

### API Reference

#### `Database`

| Member | Signature | Description |
|---|---|---|
| `Database.open` | `@static func open(path: PathLike): !Database` | Opens/creates a SQLite database (or `":memory:".s`); closes automatically on `deinit`. |
| `stmt` | `func stmt(query: string): !Statement` | Prepares a reusable `Statement` without executing it. |
| `exec` | `func exec(query: string, ...args: auto): !Statement` | Prepares `query`, binds positional `args` (1-based), steps once, and returns the `Statement`. |
| `lastInsertId` | `const func lastInsertId(): i64` | Rowid of the most recent successful `INSERT` (`0` if none). |
| `changes` | `const func changes(): i32` | Rows affected by the most recent `INSERT`, `UPDATE`, or `DELETE`. |

#### `Statement`

| Member | Signature | Description |
|---|---|---|
| `bind[T]` | `func bind[T](i: i32, value: &const T): !void` | Binds `value` to 1-based parameter `i` (char, bool, enum, integer, float, string, or optional). Empty optionals and null `String` bind SQL `NULL`. |
| `()` | `func ()(...args: auto): !void` | Resets statement, binds positional `args` from index 1, and steps once. |
| `next` | `func next(): bool` | Advances to the next result row (`true` while a row is ready). |
| `column[T]` | `func column[T](index: i32 = 0): !T` | Reads 0-based column `index` as `T` (including `T?` for nullable columns). |
| `read[T]` | `func read[T](): !T` | Reads current row into a tuple (positional), default-constructible struct with `@sql(id: N)` fields, or scalar column 0. |
| `>>` | `func >>[T](vec: &T): !void` | Drains all remaining rows into a `Vector` via `next()` + `read[T.ElementType]()`. |

> **Lifetime notes:** Bound strings use `SQLITE_STATIC` and must stay alive while stepping. Reading a column as raw `string` borrows SQLite's internal buffer (invalidated on the next `next()` or `deinit()`); prefer `String` for owned copies.

#### `SqliteTransaction`

| Member | Signature | Description |
|---|---|---|
| `init` | `func init(db: &Database, autoCommit: bool = true)` | Runs `BEGIN`; on `deinit`, commits if `autoCommit == true` or rolls back if `autoCommit == false`. Check `isActive()` since `init` logs and swallows `BEGIN` failures. |
| `begin` / `commit` | `func begin(): !void` / `func commit(): !void` | Explicitly starts or commits the transaction. |
| `rollback` | `func rollback(savepoint: string = null): !void` | Rolls back to `savepoint` (keeping transaction active) or rolls back the whole transaction when `null`. |
| `savepoint` / `release` | `func savepoint(name: string): !void` / `func release(name: string): !void` | Creates or releases a named SQL savepoint (pass only trusted identifier names; interpolated directly into SQL). |
| `exec` | `func exec(sql: string, ...args: auto): !Statement` | Executes `sql` while the transaction is active. |
| `isActive` | `func isActive(): bool` | `true` while the transaction is open. |

---

## Atomics & Memory Fences (`stdlib/atomic.cxy`)

`stdlib/atomic.cxy` exposes compiler-backed lock-free atomics for integers, booleans, and pointers (`Atomic[T]`), a spin-friendly `AtomicFlag`, `MemoryOrder`, and thread/signal memory fences. All operations default to `MemoryOrder.SeqCst`.

### Quick Start

```cxy
import { Atomic, AtomicFlag, MemoryOrder, fence } from "stdlib/atomic.cxy"

func main() {
    var counter = Atomic[i32](0`i32)
    var prev = counter.fetchAdd(10, MemoryOrder.AcqRel) // prev == 0, now 10
    counter.increment()                                 // now 11

    // Lock-free CAS loop (compareAndSwapWeak takes `expected` by value, so reload each iteration)
    while true {
        var expected = counter.load(MemoryOrder.Relaxed)
        var desired = expected * 2
        if counter.compareAndSwapWeak(expected, desired, MemoryOrder.AcqRel) {
            break
        }
    }
    println("counter = ", counter.load(MemoryOrder.Acquire)) // 22

    // Simple spinlock flag
    var lock = AtomicFlag(false)
    while lock.testAndSet(MemoryOrder.Acquire) {}
    fence(MemoryOrder.SeqCst)
    lock.clear(MemoryOrder.Release)
}
```

### API Reference

| Symbol | Signature / Values | Description |
|---|---|---|
| `MemoryOrder` | `Relaxed = 0`, `Acquire = 2`, `Release = 3`, `AcqRel = 4`, `SeqCst = 5` | Ordering constraints matching `__ATOMIC_*`. |
| `Atomic[T]` (`T`: int, `bool`, or pointer) | `init()`, `init(value: T)` | Zero-initialized (`0`/`false`/`null`) or initialized to `value` (non-atomic init). |
| `load` / `store` / `exchange` | `load(order)`, `store(val, order)`, `exchange(val, order): T` | Atomic read, write, and swap returning previous value. |
| `compareAndSwap` / `compareAndSwapWeak` | `compareAndSwap[Weak](expected: T, desired: T, order = SeqCst): bool` | Strong/weak CAS (`expected` is passed by value; does not write back on failure). |
| `fetchAdd` / `fetchSub` / `fetchOr` / `fetchAnd` / `fetchXor` | `func fetch...(value: T, order = SeqCst): T` | Atomic RMW returning previous value (integers and `bool` only). |
| `increment` / `decrement` | `func increment(order = SeqCst): T` / `func decrement(order = SeqCst): T` | Post-increment / post-decrement by `1`, returning previous value (integers only). |
| `AtomicFlag` | `init(initial = false)`, `testAndSet(order): bool`, `clear(order)`, `isSet(order): bool` | Boolean flag backed by `Atomic[bool]`. |
| `fence` / `signalFence` | `func fence(order = SeqCst)` / `func signalFence(order = SeqCst)` | Cross-thread hardware/compiler fence or same-thread signal-handler compiler fence. |

---

## Testing Assertions (`stdlib/testing.cxy`)

`stdlib/testing.cxy` defines expressive test-only assertion macros that raise `TestFailed` with file/line location and formatted values on mismatch. Always import it with `import test`:

```cxy
import test "stdlib/testing.cxy"

exception BadInput(msg: string) => msg

func divide(a: i32, b: i32): !i32 {
    if b == 0 {
        raise BadInput("division by zero")
    }
    return a / b
}

test "arithmetic and assertions" {
    assertEq!(2 + 2, 4)
    assertNe!(2 + 2, 5)
    assertLt!(1, 2)
    assertLte!(2, 2)
    assertGt!(5, 3)
    assertGte!(5, 5)
    assertTrue!(true)
    assertFalse!(false)

    var opt: i32? = null
    assertNull!(opt)
    opt = 42
    assertNotNull!(opt)

    assertThrows!(divide(10, 0), #BadInput)
}
```

### Assertion Macro Reference

| Macro | Condition Checked | Failure Behavior |
|---|---|---|
| `assertEq!(a, b)` | `a == b` | Raises `TestFailed` with both values. |
| `assertNe!(a, b)` | `a != b` | Raises `TestFailed`. |
| `assertTrue!(a)` | truthy (`!!a`) | Raises `TestFailed`. |
| `assertFalse!(a)` | falsy (`!a`) | Raises `TestFailed`. |
| `assertNull!(a)` | `a == null` | Raises `TestFailed`. |
| `assertNotNull!(a)` | `a != null` | Raises `TestFailed`. |
| `assertLt!(a, b)` | `a < b` | Raises `TestFailed`. |
| `assertLte!(a, b)` | `a <= b` | Raises `TestFailed`. |
| `assertGt!(a, b)` | `a > b` | Raises `TestFailed`. |
| `assertGte!(a, b)` | `a >= b` | Raises `TestFailed`. |
| `assertThrows!(expr, #ExType)` | Caught exception is `#ExType` | Asserts via `ok!(ex! is EX!, ...)`. **Note:** does not fail if `expr` completes without raising — assert explicitly if you must guarantee a throw occurred. |
