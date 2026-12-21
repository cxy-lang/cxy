# Collections & Sorting

The Cxy standard library provides five core data-structure and sorting modules covering growable arrays, hash tables, linked lists, fixed-size ring buffers, and generic quicksort:

- **`stdlib/vector.cxy`** — Heap-allocated growable dynamic array (`Vector[T]`).
- **`stdlib/hash.cxy`** — Open-addressing Robin Hood `HashMap[K, V]` and `HashSet[V]`, plus customizable hash/equality functors.
- **`stdlib/list.cxy`** — Intrusive zero-allocation FIFO queue (`List[T]`) and heap-allocated owning doubly-linked list (`LinkedList[T]`).
- **`stdlib/buffer.cxy`** — Fixed-capacity FIFO circular ring buffer (`CircularBuffer[T]`).
- **`stdlib/sort.cxy`** — Generic 3-way quicksort (`sort[T]`, `sortInPlace[T]`).

---

## `Vector[T]` (`stdlib/vector.cxy`)

`Vector[T]` is a contiguous, heap-allocated growable array that grows by 1.5x when full (`DEFAULT_VECTOR_CAPACITY!` is `16`). Mutating operations such as `push`, `insertAt`, and `[]=` take ownership (`&&`) of items; `deinit` destroys all elements and frees the backing buffer.

### Quick Start

```cxy
import { Vector } from "stdlib/vector.cxy"

func main() {
    var nums = Vector[i32]()
    nums.push(10)
    nums.push(20)
    nums.push(30)

    nums.[1] = 25
    nums.insertAt(0, 5)

    // Iterate yielding (&T, i64) element-reference and index pairs
    for const n, i in nums {
        println(i, ": ", n)
    }

    var doubled = nums.map[i32]((x: i32): i32 => x * 2)
    var sum = doubled.accumulate[i64]((acc: i64, x: i32): i64 => acc + x, 0)
    println("sum = ", sum, ", last = ", nums.pop())
}
```

### API Reference

| Member | Signature | Description |
|---|---|---|
| `DEFAULT_VECTOR_CAPACITY!` | `macro` (`<u64>16`) | Default initial element capacity. |
| `init` | `func init(initialSize: u64 = DEFAULT_VECTOR_CAPACITY!)` | Allocates zero-initialized storage for `initialSize` elements. |
| `push` | `func push(item: T)` | Appends `item` (takes ownership), growing capacity by 1.5x if full. |
| `emplace` | `func emplace(...args: auto)` | Constructs `T(...&&args)` in place and appends it. |
| `pop` | `func pop(): T` | Removes and returns the last element by move; asserts `size() > 0`. |
| `shift` | `func shift(): T` | Removes and returns the first element in O(n) time; asserts `size() > 0`. |
| `insertAt` | `func insertAt(index: i32, value: T)` | Inserts `value` at `index` (`0..=size()`), shifting later elements right in O(n) time. |
| `removeAt` | `func removeAt(index: i32)` | Destroys the element at `index` and shifts subsequent elements left in O(n) time. |
| `[]` | `func [](index: i32): &T` / `const func [](index: i32): &const T` | Returns a borrowed reference to element `index`; asserts `index < size()`. |
| `[]=` | `func []=(index: i32, value: T)` | Replaces element at `index` by move; asserts `index < size()`. |
| `move` | `func move(index: i32): T` | Moves out element at `index` without changing `size()` (leaves slot moved-from). |
| `swap` | `func swap(a: i32, b: i32)` | Swaps elements at indices `a` and `b` in place. |
| `[..]` | `const func [..](s: u64, e: u64? = null)` | Returns a borrowed slice `[s, e)` (or `[s, size())`); asserts `s < end && end <= size()`. |
| `front` / `back` | `func front(): &T` / `func back(): &T` | Borrowed mutable references to the first/last element; asserts `size() > 0`. |
| `resize` | `func resize(newSize: u64)` | Reallocates capacity to `newSize`; destroys excess elements if shrinking, does not grow `size()`. |
| `shrink` | `func shrink()` | Calls `resize(size())` to trim unused capacity. |
| `clear` | `func clear()` | Destroys all elements and sets `size()` to `0`, keeping allocated capacity. |
| `clone` | `const func clone(): Vector[T]` | Shallow copy with capacity equal to `size()`. |
| `each` | `func each(cb: func(item: T) -> void)` | Calls `cb` on each element in order. |
| `accumulate` | `func accumulate[U](fun: func(acc: U, item: T) -> U, acc: U): U` | Left-folds elements starting from `acc`. |
| `filter` | `func filter(fun: func(item: T) -> bool): Vector[T]` | Returns a new `Vector[T]` of elements matching `fun`. |
| `map` | `func map[U](fun: func(item: T) -> U): Vector[U]` | Transforms each element with `fun` into a new `Vector[U]`. |
| `find` | `func find(predicate: func(elem: T) -> bool): T?` | Returns the first matching element, or `null`. |
| `indexOf` | `const func indexOf(elem: T): u64?` | First index equal to `elem`, or `null` (available when `T` supports `==`). |
| `size` / `capacity` / `empty` / `data` / `!!` | `const` queries | Size, capacity, emptiness check, raw `^T` backing pointer, and non-empty truthiness (`!!vec`). |
| `str` | `const func str(sb: &OutputStream)` | Formats as `[e0, e1, ...]` when `T.isPrintable`. |

> **Important notes:**
> - Always pass `initialSize >= 2` if the vector will grow — `grow()` adds `_capacity / 2`, which evaluates to `0` when capacity is `0` or `1`. The same applies after calling `shrink()` or `clone()` on an empty or 1-element vector.
> - Slice indexing `vec.[s..e]` asserts `s < end && end <= size()`, so empty slices will abort.
> - References returned by `[]`, `front()`, `back()`, and `data()` are invalidated on reallocation.

---

## `HashMap[K, V]` & `HashSet[V]` (`stdlib/hash.cxy`)

`HashMap[K, V, Hasher = Hash[K], Cmp = Equals[K]]` is an open-addressing Robin Hood hash table using prime capacities and a `0.9` maximum load factor (`HMAP_LOAD_FACTOR!`, `HMAP_PRIMES_COUNT!`). `HashSet[V, Hasher = Hash[V], Cmp = Equals[V]]` subclasses `HashMap[V, void, Hasher, Cmp]` and shares its lookup, removal, and sizing methods.

### Quick Start

```cxy
import { HashMap, HashSet } from "stdlib/hash.cxy"

func main() {
    var counts = HashMap[String, i32]()
    counts.insert("apples".S, 3)
    counts.["bananas".S] = 5

    if var n = counts.["apples".S] {
        println("apples = ", *n)
        *n += 1 // mutate in place via borrowed &V
    }

    for const k, v in counts {
        println(k, " => ", v)
    }

    counts.remove("bananas".S)

    // Unordered set of unique values
    var tags = HashSet[String]()
    tags.insert("cxy".S)
    tags.insert("stdlib".S)
    if tags.contains("cxy".S) {
        for const tag in tags {
            println("#", tag)
        }
    }
}
```

### `HashMap` & `HashSet` API Reference

| Member | Signature | Description |
|---|---|---|
| `init` | `func init(initialCapacity: u64 = 0)` | Pre-allocates prime-sized slots for `initialCapacity` entries at 0.9 load factor. |
| `insert` (`HashMap`) | `func insert(key: K, value: V, replace: bool = true): bool` | Inserts `(key, value)` by move; returns `true` if newly inserted or `false` if key existed (overwrites when `replace == true`). |
| `insert` (`HashSet`) | `func insert(item: K, replace: bool = true)` | Inserts `item` by move into the set. |
| `get` / `[]` (`HashMap`) | `func get(key: K): &V?` / `func [](key: K): &V?` | Returns a borrowed optional reference `&V?` (invalidated on rehash), or `null` if absent. Also available as `const`. |
| `[]=` (`HashMap`) | `func []=(key: K, value: V): bool` | Alias for `insert(&&key, &&value)` (inserts or overwrites). |
| `contains` | `const func contains(key: K): bool` / `const func contains(key: &const K): bool` | Checks key membership (`&const K` overload avoids moving `key`). |
| `remove` | `func remove(key: K)` | Removes entry if present (no-op if absent) and shrinks table when appropriate. |
| `clear` | `func clear(): void` | Destroys all entries, frees backing buffers, and resets `size()` and `capacity()` to `0`. |
| `each` | `func each(fun: func(key: K, value: V) -> void)` (`HashSet`: `func(item: K) -> void`) | Invokes `fun` for each entry in arbitrary hash-slot order. |
| `..` iteration | `for (const k, v: map)` / `for (const x: set)` | Iterates occupied entries in hash-table slot order (const and non-const). |
| `size` / `capacity` / `empty` / `!!` | `const` queries | Entry count, slot capacity, emptiness (`this != null && _size == 0`), and non-empty truthiness. |

> **Note:** Avoid calling `HashMap.map` / `HashSet.map` in the current stdlib version (the internal loop omits `i++` and will hang on non-empty tables); iterate with `for (const k, v: map)` and push into a `Vector` instead.

### Hashing Helpers & Custom Keys

The default functors `Hash[K]` and `Equals[K]` (along with `HashCase` and `EqualsCase`) are built into the Cxy runtime prelude — no extra import is required:

| Functor | Applies To | Behavior |
|---|---|---|
| `Hash[K]` | Any hashable type | Default `Hasher`; calls `hash(val)` (32-bit FNV-1a). |
| `Equals[K]` | Any type with `==` | Default `Cmp`; calls `lhs == rhs`. |
| `HashCase` | `String`, `strview`, `string` | Case-insensitive ASCII FNV-1a hash. |
| `EqualsCase` | `String`, `strview`, `string` | Case-insensitive ASCII equality (`strncasecmp`/`strcasecmp`). |

**Case-insensitive map (e.g., HTTP headers):**

```cxy
import { HashMap } from "stdlib/hash.cxy"

var headers = HashMap[String, String, HashCase, EqualsCase]()
headers.["Content-Type".S] = "application/json".S
if var ct = headers.["content-type".S] {
    println(*ct) // application/json
}
```

**Custom key type:** implement ``const func `hash`()`` and ``const func `==`(other: &const This): bool``, or pass custom `Hasher` and `Cmp` structs implementing ``const func `()` ``:

```cxy
import { HashMap } from "stdlib/hash.cxy"

struct Point {
    x: i32
    y: i32
    const func `hash`() => <u64>(x * 31 + y)
    const func `==`(other: &const This): bool => x == other.x && y == other.y
}

var labels = HashMap[Point, String]()
labels.[Point{x: 1, y: 2}] = "origin-offset".S
```

---

## `List[T]` & `LinkedList[T]` (`stdlib/list.cxy`)

`stdlib/list.cxy` provides two distinct linked lists for different ownership models:

- **`List[T]`** (`struct`) — Non-owning **intrusive** singly-linked FIFO queue of raw pointers `^T`. Performs zero heap allocations; `T` must declare a `link: ^T = null` field.
- **`LinkedList[T]`** (`class`) — Heap-allocated **owning** doubly-linked list supporting O(1) push/pop at both ends and O(1) insertion/erasure via `LinkedList[T].Iterator`.

### Quick Start

```cxy
import { List, LinkedList } from "stdlib/list.cxy"

struct Job {
    link: ^This = null
    id: i32
}

func main(): !void {
    // 1. Intrusive zero-allocation FIFO queue (List[T])
    var j1 = Job{id: 1}
    var j2 = Job{id: 2}
    var queue = List[Job]{}
    queue.push(ptrof j1)
    queue.push(ptrof j2)

    for const j in queue {
        println("queued job ", j.id)
    }
    var first = queue.pop() // returns ptrof j1 and resets j1.link = null

    // 2. Owning doubly-linked list (LinkedList[T])
    var xs = LinkedList[i32]()
    var it = xs.push(10)    // [10]
    xs.insert(15, it)       // insert after `it` -> [10, 15]
    xs.insert(5)            // insert at front (it == null) -> [5, 10, 15]
    xs.erase(it)            // remove node 10 -> [5, 15]

    for const v, idx in xs {
        println(idx, ": ", v)
    }
    println(xs.shift(), ", ", xs.pop()) // 5, 15
}
```

### `List[T]` API (Intrusive FIFO Queue)

| Member | Signature | Description |
|---|---|---|
| `push` | `func push(item: ^T)` | Appends `item` to the back; asserts `item.link == null`. |
| `pop` | `func pop(): ^T` | Removes and returns the front pointer (FIFO), clearing `item.link = null`, or `null` if empty. |
| `front` / `back` | `func front(): ^T` / `func back(): ^T` | Peeks at the front or back pointer, or `null` if empty. |
| `size` / `empty` | `const func size(): u64` / `const func empty(): bool` | Number of linked nodes and emptiness check. |
| `..` iteration | `for (const ptr: list)` | Forward iterator yielding `^T?` from front to back. |

### `LinkedList[T]` API (Owning Doubly-Linked List)

| Member | Signature | Description |
|---|---|---|
| `Iterator` | `type Iterator = ^ListItem[T]` | Borrowed node handle (valid until erased or cleared); supports `it.value()`, `it.prev()`, `it.next()`. |
| `init` | `func init()` | Constructs an empty doubly-linked list. |
| `push` | `func push(value: T): Iterator` | Appends `value` by move to the back and returns its `Iterator`. |
| `insert` | `func insert(value: T, it: Iterator = null): Iterator` | Inserts `value` after `it` (or at the front if `it == null`) and returns its `Iterator`. |
| `pop` | `func pop(): !T` | Removes and returns the back element by move; raises `InvalidOperationError` if empty. |
| `shift` | `func shift(): !T` | Removes and returns the front element by move; raises `InvalidOperationError` if empty. |
| `begin` | `func begin(): Iterator` / `const func begin(): Iterator` | Returns the first node's `Iterator`, or `null` if empty. |
| `erase` | `func erase(it: Iterator)` | Unlinks, destroys, and frees `it` (no-op if `null`); invalidates `it`. |
| `clear` | `func clear()` | Destroys all elements, frees all nodes, and resets `size()` to `0`. |
| `size` / `empty` | `const func size(): u64` / `const func empty(): bool` | Element count and emptiness check. |
| `..` iteration | `for (const v, i: list)` | Forward iterator yielding `(&T, u64)` (or `(&const T, u64)` on const lists). |

---

## `CircularBuffer[T]` (`stdlib/buffer.cxy`)

`CircularBuffer[T]` is a fixed-capacity FIFO ring buffer. It does **not** overwrite old entries on overflow — pushing to a full buffer or popping from an empty buffer raises `OutOfRangeException`.

### Quick Start

```cxy
import { CircularBuffer } from "stdlib/buffer.cxy"

func main(): !void {
    var ring = CircularBuffer[i32](4)
    ring.push(10)
    ring.push(20)
    ring.push(30)

    if var front = ring.peek() {
        println("next = ", *front) // 10
    }

    while !ring.empty() {
        println(ring.pop()) // 10, 20, 30
    }
}
```

### API Reference

| Member | Signature | Description |
|---|---|---|
| `init` | `func init(capacity: i32 = 0)` | Allocates fixed storage for `capacity` elements. **Always pass `capacity > 0`** (default `0` sets `_capacity = 1` while allocating 0 bytes). |
| `push` | `func push(value: T): !void` | Appends `value` to the back; raises `OutOfRangeException` if `full()`. |
| `pop` | `func pop(): !T` | Removes and returns the front element by move; raises `OutOfRangeException` if `empty()`. |
| `peek` | `func peek(): &T?` | Returns a borrowed reference to the front element, or `null` if empty (valid until popped or destroyed). |
| `full` / `empty` | `func full(): bool` / `func empty(): bool` | Capacity and emptiness checks. |

---

## Sorting (`stdlib/sort.cxy`)

`stdlib/sort.cxy` implements an unstable 3-way quicksort with median-of-three pivot selection and `O(log n)` stack depth, making inputs with many duplicate values fast. Both functions order elements in ascending order using `T`'s `<` operator.

### API Reference

| Function | Signature | Description |
|---|---|---|
| `sortInPlace` | `pub func sortInPlace[T](v: &Vector[T]): void` | Sorts `v` in place in ascending order (`v.size()` must fit in `i32`). Requires `T` to implement `<`. |
| `sort` | `pub func sort[T](items: [T]): Vector[T]` | Copies elements via `@copy` into a new sorted `Vector[T]`, leaving `items` unchanged. Requires `T` to implement `<`. |

### Sorting Primitives, Strings, and Custom Types

To customize sort order (for example, sorting structs by a specific field or sorting in descending order), implement ``const func `<`(other: &const This): bool`` on your type or on a lightweight wrapper struct:

```cxy
import { sort, sortInPlace } from "stdlib/sort.cxy"
import { Vector } from "stdlib/vector.cxy"

class Task {
    priority: i32
    name: String

    func `init`(priority: i32, name: String) {
        this.priority = priority
        this.name = &&name
    }

    // Higher priority first (descending by priority, tie-break alphabetically)
    const func `<`(other: &const This): bool {
        if priority != other.priority {
            return priority > other.priority
        }
        return name < other.name
    }
}

func main() {
    // Copy-sort an array/slice without modifying the original
    var nums = [5`i32, 1`i32, 3`i32, 3`i32, 2`i32]
    var sorted = sort[i32](nums)
    println("sorted: ", sorted) // [1, 2, 3, 3, 5]

    // In-place sort a Vector[Task] using Task.`<`
    var tasks = Vector[Task]()
    tasks.push(Task(1, "docs".S))
    tasks.push(Task(3, "fix-bug".S))
    tasks.push(Task(3, "build".S))
    sortInPlace[Task](&tasks)

    for const t, _ in tasks {
        println(t.priority, ": ", t.name) // 3: build, 3: fix-bug, 1: docs
    }
}
```
