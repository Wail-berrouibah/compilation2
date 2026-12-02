# TP2 - Compilation

Two C projects demonstrating runtime memory concepts:

- **Caluculate address** — computes the runtime addresses of local variables from a base stack address plus offsets.
- **GC Algorithm** — a simulated heap manager with a Mark & Sweep garbage collector.

## Projects

### 1. Caluculate address

Allocates a simulated stack frame and prints the address of each variable (`a`, `b`, `c`) using `baseAddress + offset`.

**Build & run**

```sh
gcc main.c -o calc_address
./calc_address
```

### 2. GC Algorithm

Implements a 2048-byte simulated heap with a circular free list, block splitting, and a Mark & Sweep garbage collector. It creates four objects (A, B, C, D), runs two collection cycles, and prints the free list after each.

- `Allocate` — first-fit allocation with aligned sizes and block splitting.
- `Mark` — recursively marks all objects reachable from the root.
- `Sweep` — frees unmarked (unreachable) objects and returns them to the free list.

**Build & run**

```sh
gcc main.c -o gc_algorithm
./gc_algorithm
```

Both projects also include Code::Blocks project files (`.cbp`).

## Structure

```
.
├── Caluculate address/
│   ├── main.c
│   └── Caluculate address.cbp
└── GC Algorithm/
    ├── main.c
    └── GC Algorithm.cbp
```

## Authors

Wail Berrouibah — Group 1
