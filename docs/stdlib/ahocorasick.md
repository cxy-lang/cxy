# Aho-Corasick Multi-Pattern Search

The Cxy standard library provides a high-performance, cache-optimized implementation of the **Aho-Corasick** multi-pattern search algorithm through `stdlib/ahocorasick.cxy`.

## Overview

The Aho-Corasick algorithm searches an arbitrary text for multiple target keywords simultaneously in a single forward pass.

- **Strictly Linear O(N) Search** - Scans text of length N in a single linear pass. Searching for 500 patterns takes the exact same time as searching for 1 pattern.
- **Zero Allocations at Match Time** - Match evaluation performs zero memory allocations.
- **L1 Cache Optimized (~3–5 KB Footprint)** - Transitions and states are flattened into contiguous integer arrays, residing entirely in CPU L1 data cache.
- **Root Acceleration** - Direct-mapped table for State 0 (Root) provides instant O(1) branching on initial characters.
- **Clean Decoupled Architecture** - Staging and BFS graph construction happen in `AhoCorasickBuilder`; the compiled `AhoCorasick` matcher holds only flat, immutable runtime data.

---

## Getting Started

### Basic Substring Search

```cxy
import { AhoCorasickBuilder, AhoCorasick } from "stdlib/ahocorasick.cxy"

func main(): i32 {
    // 1. Build the pattern dictionary
    var builder = AhoCorasickBuilder()
    builder.add("apple".s)
    builder.add("banana".s)
    builder.add("orange".s)

    // 2. Compile into an immutable runtime matcher
    var ac = builder.compile()

    // 3. Fast boolean check (O(N) single pass)
    if (ac.contains("i would like an apple juice".s)) {
        println("Found fruit in text!")
    }

    if (!ac.contains("fresh grape soda".s)) {
        println("No matching fruits found.")
    }

    return 0
}
```

---

## Finding Match Details

### First Match (`find`)

Use `find()` to retrieve the first matching keyword's pattern ID, ending offset, and length:

```cxy
var builder = AhoCorasickBuilder()
var idApple  = builder.add("apple".s)
var idBanana = builder.add("banana".s)
var ac = builder.compile()

var text = "fresh banana split".s
var match = ac.find(text)

if (match) {
    println("Matched pattern ID: ", match&.patternId) // matches idBanana
    println("Match end offset:   ", match&.offset)    // offset 12
    println("Pattern length:     ", match&.length)    // length 6
}
```

### All Matches (`findAll`)

Use `findAll()` to locate all matches, including overlapping keywords:

```cxy
var builder = AhoCorasickBuilder()
builder.add("he".s)
builder.add("she".s)
builder.add("his".s)
builder.add("hers".s)
var ac = builder.compile()

// Text contains overlapping patterns: "she", "he", "hers"
var matches = ac.findAll("ushers".s)

for (const m, i: matches) {
    println("Match #", i, ": patternId=", m.patternId, " end=", m.offset, " len=", m.length)
}
```

---

## Core API Reference

### `enum MatchKind`

Controls matching constraints for a registered pattern:

```cxy
pub enum MatchKind : u8 {
    Substring = 0,  // Matches anywhere in the text (default)
    Prefix = 1,     // Must start at index 0: (i + 1) == patternLength
    Exact = 2       // Must match entire text: (i + 1) == patternLength && (i + 1) == text.size()
}
```

### `struct Match`

Returned by `find()` and `findAll()`:

```cxy
pub struct Match {
    patternId: i32;       // User-defined ID or 0-indexed pattern registration order
    offset: u64;          // End index in the input text where the match completed (exclusive)
    length: u64;          // Length of the matching pattern in bytes
    kind: MatchKind;      // Matching constraint of the matched pattern
}
```

### `class AhoCorasickBuilder`

Used during initialization to register patterns:

```cxy
pub class AhoCorasickBuilder {
    func `init`() {}

    // Add a search pattern with optional ID and MatchKind. Returns the pattern ID.
    // If id is omitted (or -1), IDs are auto-assigned 0, 1, 2...
    // kind defaults to MatchKind.Substring.
    func add(pattern: strview, id: i32 = -1, kind: MatchKind = MatchKind.Substring): i32

    // Compile failure links into an immutable AhoCorasick matcher
    func compile(): AhoCorasick
}
```

### `class AhoCorasick`

The compiled, read-only runtime matcher:

```cxy
pub class AhoCorasick {
    // Fast O(N) boolean check. Returns true on the first matched byte.
    func contains(text: strview): bool

    // Returns the first Match found in text, or null if none match.
    func find(text: strview): Match?

    // Returns all matches found in text as a Vector[Match].
    func findAll(text: strview): Vector[Match]

    // Number of states in the compiled automaton
    const func statesCount(): u64
}
```

---

## Real-World Example: HTTP Path Threat Filter

Aho-Corasick is standard in Web Application Firewalls (WAF) to detect traversal attacks, sensitive file probes, and scanner signatures in a single O(N) pass across the URL path:

```cxy
import { AhoCorasickBuilder, AhoCorasick } from "stdlib/ahocorasick.cxy"
import { RequestFilter, FilterAction, Request, Route } from "stdlib/http.cxy"

// Composable threat detector
pub class PathThreatDetector {
    - matcher: AhoCorasick;

    func `init`() {
        var builder = AhoCorasickBuilder()

        // Path traversal signatures
        builder.add("..".s)
        builder.add("\\".s)
        builder.add("/.".s)
        builder.add("%2e".s)
        builder.add("%2E".s)
        builder.add("%00".s)

        // Known vulnerability probes
        builder.add("/wp-admin".s)
        builder.add("/wp-login".s)
        builder.add("/phpmyadmin".s)
        builder.add("/actuator".s)
        builder.add("/console".s)
        builder.add("/cgi-bin".s)
        builder.add("/.env".s)
        builder.add("/.git".s)

        matcher = builder.compile()
    }

    func isThreat(path: strview): bool => matcher.contains(path)
}

// User's custom request filter composing the detector
class CustomFilter : RequestFilter {
    - detector = PathThreatDetector();

    func `init`() { super() }

    @override
    func filter(req: &const Request, route: &const Route?): FilterAction {
        // Drop automated attack probes immediately
        if (detector.isThreat(req.path().s())) {
            return FilterAction.Terminate;
        }

        // Custom 404 policy
        if (!route) {
            return FilterAction.Close;
        }

        return FilterAction.Continue;
    }
}
```

---

## Complexity & Performance

| Operation | Complexity | Description |
| :--- | :--- | :--- |
| **`compile()`** | **O(M)** | BFS traversal over M total characters across all patterns |
| **`contains(text)`** | **Amortized O(N)** | At most 2N state transitions total across text of length N |
| **`find(text)`** | **Amortized O(N)** | Stops immediately at first match |
| **`findAll(text)`** | **O(N + K)** | Single pass over text, appending K total matches |

* **Memory Footprint**: ~3–5 KB total for 50–100 patterns.
* **Cache Locality**: 100% resident in CPU L1 data cache.
* **Thread Safety**: The compiled `AhoCorasick` object is immutable and read-only, allowing concurrent calls across any number of threads or coroutines without synchronization.
