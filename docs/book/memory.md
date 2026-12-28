# Memory Management

Cxy has no garbage collector and no `free`. Memory is released at a **known
point in your code**: when the last variable that owns an object goes out of
scope. This chapter explains the rules, how to write code that follows them, what
the compiler tells you when you don't, and how to find leaks in a running program.

If you only remember one thing: **a class variable is an owner. When the last
owner goes away, the object is destroyed.**

## Values and objects

Cxy has two kinds of types:

| Kind | Examples | What a variable holds |
| --- | --- | --- |
| **Value types** | numbers, `bool`, `char`, tuples, `struct`s | the data itself |
| **Classes** | every `class` | a handle to an object on the heap |

Copying a value copies the data. Copying a class variable does **not** copy the
object, it adds another owner of the same object. The object keeps a count of its
owners and is destroyed when the count reaches zero.

```cxy
class Node {
    id: i32
    func `init`(id: i32) { this.id = id }
    func `deinit`() { println("node ", this.id, " destroyed") }
}

func scope() {
    var a = Node(1)
    var b = Node(2)
    println("end of scope")
}
```

```
end of scope
node 2 destroyed
node 1 destroyed
```

`deinit` runs when the object is destroyed, then the object's own fields are
released. Variables are released in **reverse order of declaration**, when their
scope ends. Assigning to a variable releases the old object first:

```cxy
var a = Node(40)
a = Node(41)          // node 40 is destroyed here
```

A `struct` that has class fields owns them: when the struct goes away, so do its
references.

## Several owners: copying

`var b = a` makes `b` a second owner of the object `a` refers to. Nothing is
copied:

```cxy
func shared() {
    var a = Node(10)
    var b = a                 // same object, two owners
    println("a and b: ", a.id, " ", b.id)
}                             // destroyed once, after both are gone
```

When you want a **new object** with the same contents, ask for one. Types that
support it have a `clone()` method:

```cxy
var s = "hello".S
var t = s.clone()             // a new String
s << " world"
println(s.str(), " / ", t.str())      // hello world / hello
```

| You write | You get |
| --- | --- |
| `var b = a` | a second owner of the same object |
| `a.clone()` | a new object with the same contents |

## Moving: `&&`

`&&x` hands your ownership to someone else. The object is not touched and no count
changes, but `x` can no longer be used:

```cxy
func take(n: Node): i32 => n.id

func moving() {
    var a = Node(20)
    println(take(&&a))        // a's ownership goes into take
    println(a.id)             // warning: `a` is used after it was moved
}
```

Prefer a move when you are done with a variable: it is free, while a copy costs a
count change. Moving works out of fields and into containers too:

```cxy
var v = Vector[Node]()
v.push(Node(30))              // a temporary moves into the vector
v.push(&&named)               // so does a variable you give up
var n = &&holder.node         // takes the field, leaving it empty
```

Returning a local variable moves it, you never write `&&` there:

```cxy
func make(): Node {
    var n = Node(1)
    return n                  // n moves to the caller
}
```

## Borrowing: `&T`

A parameter of type `&T` **borrows** the object. The caller keeps ownership, no
count changes and nothing can be destroyed by the call:

```cxy
func peek(n: &Node): i32 => n.id
func take(n: Node): i32 => n.id

func passing() {
    var a = Node(20)
    peek(a)                   // borrow
    take(a)                   // a copy goes in, a is still valid
    take(&&a)                 // a goes in, a is dead afterwards
}
```

The rule for parameters is simple:

- A parameter that is **not** a reference is **owned by the function**. It is
  released when the function returns, unless the function moves it, stores it or
  returns it.
- A `&T` parameter is borrowed.
- A return value is always owned by the caller.

So make a parameter `&T` when the function only **reads** the object. That is the
common case, and it avoids a count change on every call. Keep `T` when the
function keeps the object (stores it in a field, returns it, passes it to another
thread).

## From a reference to an owner: `@copy`

A `&T` is not an owner, so it cannot be stored where an owner is expected. The
compiler does not guess, it asks you to write `@copy`:

```cxy
func keep(r: &Node): Node {
    var n: Node = r           // error
    return n
}
```

```
error: variable initializer of type '&class Node' is not assignable to variable type 'class Node'
note: a reference is not an owner, write `@copy x` to take an owner of the referenced value
```

```cxy
func keep(r: &Node): Node {
    var n = @copy r           // an owner, the object stays alive as long as n does
    return n
}
```

`@copy x` always means "a new owner of the object `x` refers to". On a variable
that already owns the object it is allowed but not needed.

| Written | Type of the result |
| --- | --- |
| `var b = a` (`a` an owner) | owner |
| `var k = &a` | reference |
| `var l = @copy k` (`k` a reference) | owner |

## Temporaries live until the end of the statement

A value that is not stored anywhere (a function result you only read from) is
destroyed when the statement that made it ends:

```cxy
println(make().id)            // the Node is destroyed after this line
```

This matters when you keep something that points into it:

```cxy
var v = f().view()            // bug: f()'s result is gone, v points into it
var s = f()                   // fine: s owns it
var v = s.view()
```

## Borrows can dangle (and `@scoped` types)

A `&T` carries no reference count, so nothing at runtime stops its owner from
being reassigned, moved, or destroyed while a plain borrow is still in use:

```cxy
@scoped
class View {
    src: &Node
    func `init`(n: &Node) { this.src = n }
    func read(): i32 => src.id
}

func main() {
    var n = Node(1)
    var v = View(&n)
    println(v.read())         // 1
    n = Node(2)               // warning W0707: `n` reassigned while `v` borrows it
    println(v.read())         // dangling borrow
}
```

Any `struct` or `class` that stores a `&T` field should be annotated **`@scoped`**
(omitting `@scoped` emits warning `W0713`). Marking a type `@scoped` tells the
compiler to enforce statically that instances never escape their owner's lexical
scope (`E0713`): a `@scoped` value cannot be stored inside a non-`@scoped` type,
a container (`Vector`, `HashMap`), a global variable, an `async`/`launch` block,
or returned while borrowing a local variable.

Rules of thumb:

- A `&T` is valid until its owner is reassigned, moved, cleared or destroyed.
- To keep a value across an operation that might do that, take an owner:
  `var f = @copy c.first()`.
- Annotate borrowing wrapper/view types with `@scoped` so the compiler prevents
  them from escaping. Use a weak reference (`@weak T`) when a target's lifetime
  cannot be guaranteed to outlive the holder.
- Never store a borrow of a local variable in an object or container that lives
  longer than the variable (flagged by `W0714` and `E0709`/`E0710`).

Debug builds (`-g`, which `cxy dev` and `--memory-trace` use) also run runtime
liveness checks (`__mm_check_live`): using a `&T` after its object was destroyed
— including a *zombie* object that has entered destruction (`__MM_F_DYING`)
while weak references remain — stops the program immediately with a message that
names the line:

```
panic: borrowed reference used after its owner was destroyed
  @ dangling.cxy:8:0
```

Release builds omit `__mm_check_live`, so compile-time borrow checks and the
rules above are what keep you safe there. The memory trace (see below) can also
list dangling borrows in a running program.

## Cycles and weak references

Reference counting has one weakness: two objects that own each other are never
released, because each one keeps the other's count above zero.

The compiler catches the common structural cycle patterns **at compile time**:

- **Mutual strong class field cycles** (`class A` holding a strong `B` field and
  `class B` holding a strong `A` field) and **unchecked `&This` back-references**
  are rejected with hard error **`E0712`**.
- **Closure `this` cycles** — assigning a closure that strongly captures `this`
  to a field on `this` (`this.cb = () => this.onTick()`) — are rejected with
  hard error **`E0711`**.

Self-referential links on the same class (such as `next: Node` in a linked list
or graph) remain legal so trees and lists work, though linking two instances to
each other at runtime will still form a cycle:

```cxy
func leakCycle() {
    var a = Node(1)
    var b = Node(2)
    a.next = @copy b
    b.next = @copy a
}                             // both objects are leaked at runtime
```

The fix for both compile-time (`E0712`/`E0711`) and runtime cycles is a **weak
reference**, which points at an object without keeping it alive. It is written
`Weak[T]`, or `@weak T`, and `T` must be a class:

```cxy
class Parent {
    child: Child
    func `init`() {}
    func `deinit`() { println("parent gone") }
}

class Child {
    parent: @weak Parent                       // breaks the cycle (avoids E0712)
    func `init`(p: &Parent) { this.parent = Weak[Parent](p) }
    func `deinit`() { println("child gone") }
}

func main() {
    var p = Parent()
    p.child = Child(p)
    if const up = p.child.parent.upgrade() {   // Parent?
        println("the parent is still alive")
    }
}
```

| Operation | Meaning |
| --- | --- |
| `Weak[T](obj)` | a weak reference to `obj` (`obj` can be an owner or a `&T`) |
| `Weak[T]()` | a weak reference to nothing |
| `w.upgrade()` | a `T?`: a new owner while the object is alive, empty once the last owner is gone |
| `@copy w` | a second weak reference to the same object |

When the last owner of an object goes away the object is destroyed, `deinit` runs
and its fields are released, even if weak references are left. Only the object's
memory block stays around until the last weak reference is gone (the trace calls
such a block a *zombie*). `upgrade()` on it gives an empty optional, and in debug
builds `__mm_check_live` rejects any remaining `&T` borrow pointing at a
`__MM_F_DYING` zombie object immediately.

Use a weak reference for parent pointers, observers, stored callbacks capturing
`this`, and caches — anywhere the relation is "I know about you, but you don't
depend on me". `Weak[T]` works in every build, also with `--without-builtins`.

## Types that must not be copied

Some things must have exactly one owner: a mutex, a socket, a file handle. Mark
the type `@nocopy` and the compiler rejects every copy of it. It can still be
moved and borrowed:

```cxy
@nocopy
class Handle {
    fd: i32
    func `init`(fd: i32) { this.fd = fd }
    func `deinit`() { /* close the file */ }
}

var a = Handle(1)
var b = a                     // error: `Handle` cannot be copied
var c = &&a                   // fine
peek(&c)                      // fine: a borrow
```

A struct or class that contains a `@nocopy` value is `@nocopy` too, and so are the
classes that inherit from one.

## Constructor first-init safety

Inside ``func `init`(...)``, fields without a default initializer start
uninitialized. The compiler tracks non-defaulted RAII fields (such as `String`,
class handles, or structs with a `deinit`) across straight-line code and
`if`/`else` branches so that the **first assignment** to each field initializes
it directly without running a destructor on uninitialized memory:

```cxy
struct Entry {
    name: String
    tag: String

    func `init`(name: String, urgent: bool) {
        this.name = &&name               // direct init (no drop of uninit memory)
        if urgent {
            this.tag = "urgent".S        // direct init
        } else {
            this.tag = "normal".S        // direct init
        }
        this.tag = "final".S             // subsequent assign: drops previous `tag`
    }
}
```

Subsequent assignments to an already-initialized field (as well as assignments
after a loop or a method call that passes `this`) drop the previous value
normally before storing the new one.

## Ownership and lifetime ergonomics

A few language features work alongside Cxy's ownership rules to keep cleanup
local, lifetimes tight, and closures free of accidental copies or cycles.

### Scope-bound cleanup: `defer` and `defer!`

`defer` registers a statement or block to run whenever the enclosing scope exits
(normal return, `break`, or `raise`), in reverse order of declaration. Use it to
pair resource acquisition with cleanup right next to each other:

```cxy
func withLock(mtx: &Mutex) {
    mtx.lock()
    defer mtx.unlock()
    // ... early returns or raised errors still unlock mtx
}
```

In a throwing (`!T`) function, `defer!` runs **only** when exiting via an error.
This makes partial-initialization rollback clean when you return a handle on
success:

```cxy
func openConfig(path: strview): !File {
    var fd = openFile(path)
    defer! close(fd)              // runs only if readHeader raises
    var hdr = readHeader(fd)
    return File{ fd, hdr }
}
```

### Scoped optional binding: `if var` and `if const`

When checking an optional (such as `Weak[T].upgrade()` or a map lookup),
binding it in the `if` header limits the owner's lifetime to the `if` block:

```cxy
if const up = p.child.parent.upgrade() {
    println("parent alive: ", up&.id)
}                                 // the upgraded owner is released right here
```

Note that `if var x = opt` and `if const x = opt` keep `x` as `T?` — they do
**not** auto-unwrap the optional. Inside the branch, use `*x` to read the
wrapped value or `x&.field` / `x&.method()` to borrow it in place without
taking another owner. (For nullable class handles, use `x` directly.)

### Controlling captures in closures and threads

By default, closures capture what they need, which can take an extra owner of a
class or keep an object alive longer than expected. Use an explicit capture list
`|...|` on closures and `launch` blocks to state the ownership you want:

- `|&&x|` **moves** `x` into the closure (no count change; `x` is consumed).
- `|&x|` and `|&this|` **borrow** a variable or the enclosing class instance
  without adding an owner (useful when the closure will not outlive the object,
  and avoids `this` reference cycles).
- `|alias: expr|` evaluates `expr` once in the enclosing scope and binds the
  result under `alias` inside the closure — handy for borrowing under a new name
  (`|self: &pool|`), moving under a new name (`|msg: &&s|`), or snapshotting a
  value (`|total: a + b|`).

```cxy
class Worker {
    value = 0.i64

    func makeReader(): func() -> i64 {
        return |&this|(): i64 => this.value   // borrows `this`, no extra owner
    }
}

var msg = "hello".S
var task = |payload: &&msg|(): u64 => payload.size()  // moves `msg` in
```

As with any borrow, make sure a closure using `|&x|` or `|&this|` does not
outlive the borrowed owner. See [Syntax and Ergonomics](./syntax-and-sugar.md)
for more examples.

## Threads

Counts are atomic, so a class object can be shared between threads (and
coroutines) and is still destroyed exactly once. That only protects the counts: if
several threads change the **contents** of an object, you need a lock or atomic
fields as usual.

## What the compiler checks

Ownership and borrow analysis is **always on** in `cxy` — no special compiler
flag is needed. Run `cxy ai explain <code>` at any time for a summary and fix
example for any diagnostic code.

### Compile-time ownership errors

These always stop the build:

| Code | What it catches |
| --- | --- |
| `E0704` | Copying a `@nocopy` value (use `&&x` or `&x`), mutating through a `const` receiver, or assigning `&T` to an owned `T` without `@copy` |
| `E0709` | Returning a borrow (`&T`), `strview`, or stack-array slice pointing into a local variable that dies on function return |
| `E0710` | Escaping borrow (`&local`, locally-borrowed `strview`, or struct `&this`) captured by `async`, `launch`, or an escaping/returned closure |
| `E0711` | Closure stored on a field of `this` that strongly captures `this` (reference cycle; capture a `@weak` alias or `|&this|` instead) |
| `E0712` | Mutual strong class field cycle (`class A <-> class B`) or unchecked `&This` back-reference on a class (use `@weak` to break the cycle) |
| `E0713` | `@scoped` value escaping its lexical scope (stored in a non-`@scoped` type, container, global, `async`/`launch`, or returned while borrowing a local) |

### Always-on borrow & lifetime warnings

These are reported automatically during type-checking (use `--warning-as-error`
to treat them as errors in CI):

| Code | What it catches |
| --- | --- |
| `W0704` | View (`.view()`, `.str()`, `.s()`) or `for` iterator outliving a temporary `String` or collection (bind the temporary to a `var` first) |
| `W0705` | Assigning over a `String` while a `strview` on the RHS still points into its old buffer (build into a new `var`, then move with `&&`) |
| `W0707` | Mutating, reassigning, or moving (`&&`) a local while a borrow, `strview`, or `for`-loop reference into it is still live. Analysis is **NLL-aware** (non-lexical last-use tracking), understands **disjoint struct fields** (mutating `p.b` while borrowing `p.a` is allowed), and understands mutually exclusive `if`/`else` branches |
| `W0708` | Conflicting borrows of the same local in a single call where at least one access is mutable (e.g. `s.append(s.view())` or `swap(&a, &a)`) |
| `W0713` | A `struct` or `class` holds a `&T` reference field without being annotated `@scoped` |
| `W0714` | Locally-borrowed `strview`, `&T`, or slice stored into a longer-lived container, struct field, or global |

## Signal crash handler and RC memory introspection

Cxy binaries install an **async-signal-safe crash handler** for `SIGSEGV`,
`SIGBUS`, `SIGABRT`, `SIGFPE`, and `SIGILL`. The handler runs on a static
**64 KiB alternate signal stack (`sigaltstack`)**, performs zero heap or stdio
allocations inside signal context, and cleanly diagnoses even stack overflows
without double-faulting.

When a fatal signal occurs, the handler prints:

- The signal name, faulting address, and a **Cxy stack trace**.
- **RC heap and quarantine introspection** via non-faulting kernel memory reads,
  identifying whether the faulting address belongs to a live reference-counted
  object, a recently freed/quarantined object, or a dangling borrow.

After printing the report, it restores `SIG_DFL` and re-raises the original
signal so exit codes (`128 + sig`), debuggers, and OS crash reports remain
intact.

Environment variables:

| Variable | Effect |
| --- | --- |
| `CXY_CRASH_HANDLER=0` | Disable signal crash handler installation |
| `CXY_CRASH_SYMBOLIZE=1` | Also invoke `atos` / `addr2line` to resolve exact intra-function source line numbers |

## Finding leaks and memory problems

A leak is an object that nobody can reach any more but that is still alive. Cxy
has a built-in tracer for finding them. It is a special build of your program that
records every object and every container buffer, and a tool that asks the running
program questions.

### Building a traced program

Add `--memory-trace` to the build:

```
cxy build --memory-trace -o app app.cxy
```

This implies `-g`, links the trace library (`libcxy-trace`, installed with the
compiler; set `CXY_MEMORY_TRACE_LIB_DIR` if it is somewhere else) and makes the
program a little slower and bigger. Use it for debugging, not for releases.

### The exit report

Run the program. When it ends, it prints every object that is still alive:

```
=== CXY Memory Leak Summary ===
[LEAK] ptr=0x7bc6c04d10 size=16 refs=1 @ app.cxy:21  <- cycle of 2 nodes, held by 0x7bc6c04cb0
  Allocation callstack:
    #0  Node_op__initCover (in app) (app.cxy:7)
    #1  leakCycle (in app) (app.cxy:21)
    #2  _main (in app) (app.cxy:33)
    #3  main (in app) (app.cxy:39)
[LEAK] ptr=0x7bc6c04cb0 size=16 refs=1 @ app.cxy:20  <- cycle of 2 nodes, held by 0x7bc6c04d10
  ...
Total: 2 active allocations (32 bytes leaked)
```

Every line says what leaked, how big it is, how many owners it still has
(`refs`), and **the line that created it**: that is the line of the `Node(...)`
call in your code. For an object that is part of a cycle, the note says so. An
object owned by a named global variable is not reported as a leak, since a global
lives as long as the program does.

If weak references are keeping a destroyed object's memory block, a second section
lists those, see [zombies](#zombies).

### Asking a running program

For a server or any long-running program, the exit report comes too late. When a
traced program starts it prints the path of a socket:

```
[cxy-mem] query socket: /tmp/cxy-mem-57915.sock
```

While it runs, ask it questions from another terminal with `cxy utils mem`:

```
cxy utils mem summary
cxy utils mem --pid 57915 sites 5
```

If exactly one traced program is running the tool finds it on its own, otherwise
name it with `--pid` or `--socket`. Add `nosym` to a command to skip looking up
function names (faster, and the stacks are addresses). `--timeout` sets how long
to wait for an answer, in milliseconds.

If you do not know what to ask, start with [`analyze`](#is-the-memory-normal-analyze):
it runs the questions for you and says what it found.

Add `json` to a command for the answer as one line of JSON, for scripts and editors
(`cxy utils mem sites 5 json`). Every command has a JSON form except `ring`, `leaks`
and `help`.

The examples below use this program: it keeps 50 nodes in a cache, and leaks one
pair of nodes that own each other.

```cxy
class Node {
    id: i32
    next: Node
    func `init`(id: i32) { this.id = id }
}

class Cache {
    items: Vector[Node]
    func `init`() { items = Vector[Node]() }
    func add(n: Node) { items.push(&&n) }
}

var cache: Cache

func leakCycle() {
    var a = Node(1)           // line 20
    var b = Node(2)           // line 21
    a.next = @copy b
    b.next = @copy a
}

func main() {
    cache = Cache()
    for i in 0..50 {
        cache.add(Node(i))    // line 30
    }
    leakCycle()
    var lonely = Node(100)    // line 33
    sleepAsync(60000)
}
```

### How much is alive, and what

`summary` is the quick look:

```
$ cxy utils mem summary
live: 56 allocations, 1280 bytes
buffers: 1 live, 432 bytes
allocations since start: 56
trace events: 62
mark: 0
```

Objects and **container buffers** (the storage of a `Vector`, a `HashMap`, a
`String`) are counted separately and both are attributed to the line that made or
grew them. `types` groups by class and `sites` by line:

```
$ cxy utils mem types
    allocs      frees       live        bytes  type
        53          0         53          848  Node
         1          0          1          400  coro.CoroutineScheduler
         1          0          1           24  vector.Vector[Node]
         1          0          1            8  Cache

$ cxy utils mem sites 3
       bytes    count  site
         800       50  app.cxy:30
         432        1  app.cxy:13
         400        1  stdlib/coro.cxy:781
```

`types` shows the lifetime of a class (`allocs` and `frees` count over the whole
run, `live` is what is alive now). A class whose `live` keeps growing is your
leak. `sites` tells you where it is made. Here 50 nodes come from line 30 and the
vector buffer (432 bytes) was grown by `push` on line 13.

`list [n]` shows the most recent live objects with the stack that created each:

```
$ cxy utils mem list 2
ptr=0x79ed004d10 size=16 refs=1 @ app.cxy:33
  Allocation callstack:
    #0  Node_op__initCover (in app) (app.cxy:7)
    #1  _main (in app) (app.cxy:33)
    #2  main (in app) (app.cxy:39)
    ...
```

(The first entry, the one before this, is the scheduler the `sleepAsync` call
created.) The stack names the function and the line of every call that led to the
allocation, from `Node(...)` at the top down to `main`.

`sitecounts [n]` is the cumulative version of `sites`: how many allocations each
line has made over the whole run, alive or not. It is the way to find a line that
allocates and frees heavily.

### Is it growing? `mark` and `diff`

To find what a piece of work leaves behind, take a mark before it and compare
after:

```
$ cxy utils mem mark
mark 60
  ... run the request, the action, the test ...
$ cxy utils mem diff
```

`diff` lists the lines of the objects made since the mark that are **still
alive**, `difflist` shows them like `list`. If a request frees everything it
made, `diff` says `no live allocations`.

### Who is holding it? the ownership graph

A leaked object is held by something. These commands follow the owners. They look
at a copy of your program made for the question, so they are exact, and the
program is paused for a moment while it is taken (if a thread does not stop in
time the answer says it is approximate).

`holders` lists what owns an object, and `path` shows the chain from a named
global down to it:

```
$ cxy utils mem path 0x79c6c00bf0
retention path (4 holders deep):
  global cache (0x10423d6b0, 8 bytes)
    -> 0x104ac1810 size=8 refs=1 @ app.cxy:28
      -> 0x104ac1a90 size=24 refs=1 @ app.cxy:12
        -> 0x104ac2490 size=432 buffer @ app.cxy:13
          -> 0x79c6c00bf0 size=16 refs=1 @ app.cxy:30

$ cxy utils mem holders 0x79c6c00bf0
0x79c6c00bf0 size=16 refs=1 @ app.cxy:30
  held by 0x104ac2490 size=432 buffer @ app.cxy:13
```

Read it from the top: the global `cache` owns a `Cache`, which owns a `Vector`,
which owns the buffer, which holds the node. That is why the node is alive. To
free it, remove it from the cache.

Other graph commands:

| Command | Answers |
| --- | --- |
| `edges <ptr>` | what this one object owns |
| `tree <ptr> [depth]` | what it owns, level by level |
| `contains <y> <x>` | is `x` owned, directly or not, by `y` |
| `roots` | the global variables that own something, and what they own |
| `retained [n]` | which roots keep the most memory alive, with the lines that made it |

```
$ cxy utils mem roots
global cache (0x104f8d6b0, 8 bytes)
  cache -> 0x1056d1810 object size=8 @ app.cxy:28
Total: 3 roots, 1 edges

$ cxy utils mem retained 2
  excl.bytes  excl.objs  reach.bytes reach.objs  root
        1264         53         1264         53  global cache (0x104f8d6b0, 8 bytes)
               800 bytes       50 objs  app.cxy:30
               432 bytes        1 objs  app.cxy:13
                24 bytes        1 objs  app.cxy:12
```

`retained` is the answer to "why is the program using so much memory": the cache
alone keeps 1264 bytes alive, nearly all of it nodes from line 30.

### Cycles

Objects that only own each other can never be released. `cycles` finds them:

```
$ cxy utils mem cycles
cycle: 2 nodes, 32 bytes
  0x7481004cb0 size=16 refs=1 @ app.cxy:21
  0x7481004c50 size=16 refs=1 @ app.cxy:20
Total: 1 leaked cycles, 32 bytes
```

`path` on one of them says `no root: every chain of holders ends in a cycle`. The
fix is to make one side of the relation a [weak reference](#cycles-and-weak-references).
Once it is, the cycle is gone from `cycles` and the objects from the exit report.

### Dangling borrows

`dangling` finds `&T` fields that point at an object which no longer exists, even
in a build where nothing has crashed yet. For each one it prints the owner, and
the timeline of the destroyed object: where it was allocated and where it died.

Run on the `View` program from [Borrows can dangle](#borrows-can-dangle), after
`n = Node(2)` (`var n = Node(1)` is line 14, `View(&n)` line 15, `n = Node(2)`
line 16):

```
$ cxy utils mem dangling
dangling: View 0x1056ada30 @ dangling.cxy:15 borrows 0x1056ad810, which is no longer live

--- Lifecycle Timeline for 0x1056ad810 in __cxy_mem_ring ---
  [1] alloc refs=1   @ dangling.cxy:14
    #0  0x104d835dc
    ...
  [2] drop  refs=1   @ dangling.cxy:16
    #0  0x104d8355c
    ...
---------------------------------------------------

Total: 1 dangling borrows
```

The first node was created on line 14 and destroyed on line 16 when `n` was
assigned, while the `View` made on line 15 still points at it. (The frames under
each event are raw addresses, the lines are what you read.)

### Zombies

When weak references outlive their object, the memory block stays until the last
one goes. `zombies` lists them, with how many weak references are left:

```cxy
var n = Node(1)                   // line 9
var w = Weak[Node](n)
var w2 = @copy w
n = Node(2)                       // the first node is destroyed
```

```
$ cxy utils mem zombies
ptr=0x100a01810 size=4 weak=2 @ app.cxy:9
Total: 1 zombies (4 bytes)

$ cxy utils mem summary
live: 2 allocations, 404 bytes
buffers: 0 live, 0 bytes
zombies: 1 destroyed, 4 bytes
...
```

`summary` shows the `zombies:` line only when there is one.

A zombie is not a live object, it does not show in `list`, `sites` or the graph
commands. A few are normal. A zombie that stays forever means a weak reference
that is never released, usually one held by a leaked object, and the exit report
lists those under `Weak references keep destroyed objects alive`.

### Is the memory normal? `analyze`

The commands above answer exact questions, you have to know which one to ask and
how to read the numbers. `analyze` asks them for you and says whether the memory of
the program looks normal, is worth watching, or is probably a problem, with the
evidence and the next command to run.

It works in two steps. The first call takes a **baseline** in the running program.
Then you do the thing you want to check (handle a request, run an action, wait a
while), and call it again:

```
$ cxy utils mem analyze
baseline taken (mark 3). Run the workload, then run `cxy utils mem analyze` again.

  ... the program works ...

$ cxy utils mem analyze
```

The baseline belongs to the program and goes away with it, nothing is written to
disk. Calling `analyze` again compares with the **same** baseline, so the window
gets longer. `cxy utils mem analyze --reset` (or `cxy utils mem mark`) starts a new
one.

The example is a program that keeps 200 nodes in a global cache after the baseline,
and leaks one pair of nodes that own each other:

```cxy
import { Vector } from "stdlib/vector.cxy"
import "unistd.h" as unistd

class Node {
    id: i32
    next: Node
    func `init`(id: i32) { this.id = id }
}

class Cache {
    items: Vector[Node]
    func `init`() { items = Vector[Node]() }
    func add(n: Node) { items.push(&&n) }       // line 13
}

var cache: Cache

func leakCycle() {
    var a = Node(1)                              // line 19
    var b = Node(2)                              // line 20
    a.next = @copy b
    b.next = @copy a
}

func main() {
    cache = Cache()
    unistd.sleep(8)                              // the baseline is taken here
    for i in 0..200 {
        cache.add(Node(i))                       // line 29
    }
    leakCycle()
    unistd.sleep(120)
}
```

```
$ cxy utils mem analyze
verdict: DEFINITE PROBLEM                window: 9s, 1 sample

memory       live 3.2 KB in 204 objects (+202 objects since the baseline)
             buffers 2.1 KB   zombies 0   process 1.4 MB
growth       +5.1 KB (objects and buffers), +22.2 objects/s, +580 B/s

[definite] C1 Leaked cycle: 2 Node objects, 32 bytes
    at: app.cxy:20 app.cxy:19
    fix: make one side a weak reference (@weak Node)
    see: cxy utils mem cycles

[watch]    G1 `Node` objects made at app.cxy:29 are not freed: 200 of 200 made since the baseline are alive
    held by: global cache -> Cache -> vector.Vector[Node] -> buffer app.cxy:13 (8 of 8 sampled objects)
    this is a cache that only grows. Intended? If not, evict entries or bound it.
    fix: evict entries, or bound the size of what the global holds
    see: cxy utils mem path 0x75fec083b0

[watch]    G3 No Node object was freed since the baseline: 202 made
    fix: check who owns them with `cxy utils mem sites`
    see: cxy utils mem types

ok: no dangling borrows, no growing zombies, no root holding most of what was made, no large number of new objects held from outside the heap, no buffer allocated again and again, no object with a growing reference count, process memory grew with the traced heap
```

#### Reading the report

- **The verdict** is the worst finding: `OK`, `WATCH`, `LIKELY PROBLEM` or `DEFINITE
  PROBLEM`. When too little happened to tell (fewer than 100 objects were made since
  the baseline) it says `NOT ENOUGH ACTIVITY` and does not say `OK`: run the workload,
  then ask again.
- **The first lines** are the totals, how much changed since the baseline, and how
  fast. `process` is what the whole program holds in memory, traced or not.
- **Each finding** has a severity (`info`, `watch`, `likely`, `definite`), an id, a
  sentence, a `fix` to try and a `see` command that shows more. The cycle is
  `definite`: a cycle that nothing else owns can never be freed.
- **`held by`** is the answer to "who keeps these alive". `analyze` takes a few of the
  objects of the growing line, follows their owners with `path`, and reports the chain
  most of them share. Here a global cache holds all eight it looked at, so this is a
  cache that grows, not an object nobody can reach. If the chain were only cycles the
  finding would say so and be a leak.
- **`ok:`** lists what was checked and found nothing, `not checked:` what could not run
  (for example the graph checks with `--no-graph`), so "nothing found" never means
  "not looked at".

The checks:

| Id | Looks for |
| --- | --- |
| `G1` | a line whose objects, made since the baseline, are almost all still alive |
| `G2` | growth that is slowing down: probably a cache filling up, not a leak |
| `G3` | a class that was made again and again since the baseline and never freed |
| `C1` | cycles that were leaked since the baseline |
| `D1` | `&T` fields that point at destroyed objects (a bug whenever it happened) |
| `Z1` | weak references that keep destroyed objects alive, and more of them |
| `K1` | one global holding most of what was made since the baseline |
| `X1` | many objects made since the baseline that are kept alive from outside the heap: a stack, a thread, a coroutine |
| `B1` | a buffer allocated again and again: a container that grows by reallocation |
| `H1` | one object whose count of owners went up since the baseline to far more than the others |
| `M1` | the process grew by much more than the traced heap did |
| `A1` | the growth is recent: work still in flight, not a leak |

Every check is about what happened since the baseline (the last mark): memory the
program already held when you marked is not reported as growth. Mark, run the
workload, then run `analyze`. `D1` is the one exception, a dangling borrow is a bug
whenever it happened.

They are heuristics. A finding says how sure it is, and why. `B1` cannot tell a
container that regrows from a new one made for each piece of work, the advice (reserve
the capacity or reuse it) fits both. A program that is still busy when you ask can
look like it is leaking, which is what `A1` and `--watch` are for.

#### Watching for a while

Two snapshots cannot tell a leak from a warm-up. With three or more, the rate of
growth says whether it is still growing or has flattened:

```
cxy utils mem analyze --watch 30s                # 3 snapshots, one every 10 seconds
cxy utils mem analyze --watch 30s --samples 5
```

`--watch` takes a new baseline, then the snapshots at equal intervals, and prints one
report. A cache that stops growing gets `G2` and its finding drops to `info`. Growth
that continues in each of the last three snapshots is `likely`. A duration is `500ms`,
`30s`, `2m` or `1h`; a number alone is seconds.

#### Options

| Option | Does |
| --- | --- |
| `--json` | the report as one line of JSON, for scripts and editors |
| `--fail-on <severity>` | exit with code 3 when a finding is at least `info`, `watch`, `likely` or `definite` |
| `--reset` | drop the baseline and take a new one |
| `--watch <time>`, `--samples <n>` | as above, 3 snapshots by default, up to 32 |
| `--suspects <n>` | how many growing lines to follow to their owners (3, `0` for none) |
| `--no-graph` | skip the checks that need the ownership graph (cycles, dangling borrows, owners): the program is never paused |
| `--pid`, `--socket`, `--timeout` | choose the program, as for the other commands |

The exit code is 0 when done, 2 when the program cannot be reached, 3 when a finding
reached `--fail-on`, and 1 for a bad option. In a test or a CI job:

```
cxy utils mem analyze                            # baseline, before the workload
  ... run the workload ...
cxy utils mem analyze --json --fail-on likely    # fails the job on a likely leak
```

The JSON has a `version`, the totals and rates, the `findings` (each with its
`evidence` as numbers, the `retention` chain and the commands to run), the rules that
ran clean in `checked` and the ones that could not run in `notChecked`. Fields are
only ever added; `version` changes if one is renamed or removed.

### All the commands

| Command | Answers |
| --- | --- |
| `analyze` | whether the memory looks normal, see [above](#is-the-memory-normal-analyze) |
| `summary` | live objects and buffers, bytes, totals |
| `types` | allocations, frees and live count per class |
| `sites [n]` | live objects per line of code |
| `sitecounts [n]` | all allocations ever per line of code |
| `list [n]` | the latest live objects with their stacks |
| `leaks` | the full report, like the one printed at exit |
| `mark`, `diff [n]`, `difflist [n]` | what was allocated since the mark and is still alive |
| `baseline`, `snapshot json` | what `mark` remembered, and all the numbers `analyze` uses taken at once |
| `refs [n]` | the live objects with the most owners |
| `holders <ptr>`, `path <ptr>`, `contains <y> <x>` | who owns an object, and how it is reached |
| `edges <ptr>`, `tree <ptr> [depth]` | what an object owns |
| `roots`, `retained [n]`, `cycles [n]` | global owners, what they keep alive, leaked cycles |
| `dangling`, `zombies [n]` | borrows of destroyed objects, destroyed objects kept by weak references |
| `help` | this list |

Addresses (`<ptr>`) come from the other commands: copy them from a `list`, `cycles`
or `holders` line.

### Good to know

- Only objects made after the program started its `main` are traced. Anything
  created before it (global state made by the runtime) is never reported.
- `analyze` needs a program built with the current compiler: it asks for
  `snapshot json`, `baseline json` and `mark json`, and says so if the program does
  not know them. It is for development, the baseline is one per program, so two
  people running `analyze` against the same program overwrite each other's.
- `CXY_MEM_SOCKET=0` in the program's environment turns the socket off (the exit
  report still prints), `CXY_MEM_SOCKET=/some/path` chooses the path.
- Graph commands give up after two minutes by default, `CXY_MEM_SCAN_SECONDS` in
  the program's environment changes that.
- The trace and the checks of a debug build work together: build with
  `--memory-trace` while you look for a leak, and read the panic messages and the
  `dangling` command when something crashes.

## Cheat sheet

| I want to... | Write |
| --- | --- |
| share an object | `var b = a` |
| get a new object with the same contents | `a.clone()` |
| give an object away | `f(&&a)`, `return a` |
| let a function read an object | `func f(n: &Node)` |
| keep an object a `&T` points to | `@copy r` |
| point at an object without keeping it alive | `@weak Node` / `Weak[Node](n)` |
| use a weak reference | `if const up = w.upgrade() { ... up&.m ... }` |
| run cleanup on scope exit / error | `defer close(fd)`, `defer! rollback()` |
| move or borrow into a closure | `\|&&x\|`, `\|&this\|`, `\|alias: &obj\|` |
| forbid copies of a type | `@nocopy` |
| mark a borrowing wrapper/view type | `@scoped` (enforced by `W0713` / `E0713`) |
| check ownership & borrows at compile time | always on (`E0704`, `E0709`–`E0713`, `W0704`–`W0714`) |
| symbolize / disable crash handler | `CXY_CRASH_SYMBOLIZE=1` / `CXY_CRASH_HANDLER=0` |
| find a leak | `--memory-trace`, then `cxy utils mem` |
| ask whether the memory looks normal | `cxy utils mem analyze`, run the work, `cxy utils mem analyze` |
