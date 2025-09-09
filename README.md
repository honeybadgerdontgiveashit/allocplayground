# Allocator Playground

A tiny, portable C11 project to **play with moving allocations** using **handles** instead of raw pointers.  
Choose between an **interactive REPL** or **animated demos** that render frame-by-frame right in your terminal.  
Optionally dump each frame to `frames/frame_####.txt` for inspection or docs.

---

## Table of Contents

1. [What This Is](#what-this-is)
2. [Why Handles, not Raw Pointers](#why-handles-not-raw-pointers)
3. [Project Layout](#project-layout)
4. [Build](#build)
5. [Run](#run)
   - [Menu](#menu)
   - [Direct Demo](#direct-demo)
   - [Interactive REPL](#interactive-repl)
   - [Dumping Frames](#dumping-frames)
6. [Usage Diagrams (ASCII)](#usage-diagrams-ascii)
   - [Handle → Table → Heap](#handle--table--heap)
   - [Move (Relocate) Flow](#move-relocate-flow)
   - [Pin/Unpin Semantics](#pinunpin-semantics)
7. [Demos (ASCII Walkthroughs)](#demos-ascii-walkthroughs)
   - [Demo 1: Warm-up (address change, bytes persist)](#demo-1-warm-up-address-change-bytes-persist)
   - [Demo 2: Pinned blocks block moves](#demo-2-pinned-blocks-block-moves)
   - [Demo 3: Hot-potato (many moves)](#demo-3-hot-potato-many-moves)
   - [Demo 4: Multiple blocks (snapshots)](#demo-4-multiple-blocks-snapshots)
   - [Demo 5: Slot reuse & generation bump](#demo-5-slot-reuse--generation-bump)
   - [Demo 6: Bounds checks](#demo-6-bounds-checks)
   - [Demo 7: Mini compactor pass](#demo-7-mini-compactor-pass)
   - [Demo 8: Don't cache raw pointers](#demo-8-dont-cache-raw-pointers)
8. [REPL Commands](#repl-commands)
9. [How It Works](#how-it-works)
10. [Troubleshooting](#troubleshooting)

---

## What This Is

A small **handle-table** allocator that lets you **move/relocate** heap blocks safely while user code keeps stable **handles** (`{idx, gen}`), *not* raw pointers.  
We provide:
- **Animated demos** (ANSI frames) showing pointer addresses changing while data persists.
- An **interactive REPL** to poke at the allocator: allocate, move, free, pin/unpin, read/write bytes.
- Optional **frame dumps** for documentation.

---

## Why Handles, not Raw Pointers

You cannot “slide” the address of a C object. But you can **allocate a new block, copy the bytes, free the old**, and **update the table’s pointer** — *as long as callers do not keep raw pointers long-term*.  
Callers hold **handles**, briefly **pin** to get a raw pointer (`pin → use → unpin`). While **pinned**, the object **cannot move**.

---

## Project Layout

```
allocator-playground/
├─ include/
│  ├─ allocator.h    # handle-table allocator API
│  ├─ viz.h          # terminal visualization (frames) helpers
│  ├─ demos.h        # scripted demo runner
│  └─ repl.h         # interactive REPL
├─ src/
│  ├─ allocator.c
│  ├─ viz.c
│  ├─ demos.c
│  ├─ repl.c
│  └─ main.c         # menu/CLI entrypoint
├─ Makefile
└─ README.md         # this file
```

---

## Build

```bash
make
# outputs: ./alloc_playground
```

> Requires a POSIX-like environment or Windows with a compiler that supports C11. No external deps.

---

## Run

### Menu

```bash
./alloc_playground
```
- Press `0` for **Interactive REPL**.
- Press `1..8` for a **demo**.
- Press `q` to quit.

### Direct Demo

```bash
./alloc_playground --demo 1 --delay 400
```

### Interactive REPL

```bash
./alloc_playground --interactive
```

### Dumping Frames

```bash
mkdir -p frames
./alloc_playground --demo 1 --delay 350 --dump-frames frames
# frames/frame_0001.txt, frame_0002.txt, ...
```

---

## Usage Diagrams (ASCII)

### Handle → Table → Heap

```
User code               Allocator Table                      Heap
---------               ----------------                      ----
handle {idx=5, gen=3} ──► tab[5]: { ptr=0x7F..A0, size=1K, gen=3, alive=1 } ──► [1K bytes]
                         ^
                         |__ generation prevents stale handles (ABA)
```

### Move (Relocate) Flow

```
before move:
tab[i].ptr ──► 0xAAA0  (data)

move(i):
   np = malloc(size)
   memcpy(np, old, size)
   free(old)
   tab[i].ptr = np

after move:
tab[i].ptr ──► 0xDDC0  (same data, new address)
```

### Pin/Unpin Semantics

```
pin(h):    tab[i].pins++        // deny relocation while in use
unpin(h):  tab[i].pins--

if (pins > 0) then move() == fail
```

---

## Demos (ASCII Walkthroughs)

### Demo 1: Warm-up (address change, bytes persist)

**Script** (automated):
```
new(64) → h0
write h0[0] = 0x2A
move(h0)
read h0[0]  // expect 0x2A
```

**Frames (conceptual):**
```
[frame A]
idx | ... ptr=0xAAA0  first8: 2A 00 00 00 00 00 00 00

[frame B] (after move)
idx | ... ptr=0xDDC0  first8: 2A 00 00 00 00 00 00 00   <- moved
```

---

### Demo 2: Pinned blocks block moves

```
h = new(32)
pin(h)        // pins=1
move(h)       // fails (pinned)
unpin(h)      // pins=0
move(h)       // succeeds
```

ASCII:
```
pins=1  ── move(h) ⇒ [blocked]
pins=0  ── move(h) ⇒ 0xBEEF → 0xC0DE
```

---

### Demo 3: Hot-potato (many moves)

```
h = new(16); h[0]=0xAA;
move(h); move(h);
read h[0] ⇒ 0xAA
```

ASCII:
```
0x1000 → 0x2100 → 0x39F0   (data @ [0] stays 0xAA)
```

---

### Demo 4: Multiple blocks (snapshots)

```
a=new(24); b=new(24);
a[0]=0x01; b[0]=0x02;
move(a); move(b);
```

ASCII:
```
a: 0x7A00 → 0x8B10   bytes: 01 ...
b: 0x7900 → 0x8B60   bytes: 02 ...
```

---

### Demo 5: Slot reuse & generation bump

```
h1 = new(32)         // idx = K, gen=1
free(h1)
h2 = new(32)         // idx = K, gen=2  (reused slot; gen bumped)
```

ASCII:
```
tab[K].gen: 1 → [free] → 2
handle (K,1) becomes stale; only (K,2) is valid
```

---

### Demo 6: Bounds checks

```
h=new(8)
read(h, off=0, len=8)  // ok
read(h, off=0, len=9)  // OOB error
```

ASCII:
```
[read] off+len <= size  ✓
[read] off+len >  size  ✗  (error)
```

---

### Demo 7: Mini compactor pass

```
h0=new(64); h1=new(64); h2=new(64);
pin(h1);              // h1 is in use
move(h0); move(h1); move(h2);
unpin(h1); move(h1);  // now relocatable
```

ASCII:
```
h0: moved
h1: (pinned) stayed, then moved after unpin
h2: moved
```

---

### Demo 8: Don't cache raw pointers

```
h = new(32)
p_before = tab[idx].ptr
move(h)
p_after  = tab[idx].ptr        // different!
```

ASCII:
```
p_before != p_after  ⇒ always fetch fresh pointer via handle+pin
```

---

## REPL Commands

```
init CAP              # create table with CAP slots
new SIZE              # allocate block, returns handle id (hid)
pin HID               # pin; prints current pointer address
unpin HID             # unpin
move HID              # relocate block if not pinned
free HID              # free block
writeb HID OFF VAL    # write one byte (0..255)
readb HID OFF LEN     # hex read
snap                  # dump table (idx/gen/pins/size/ptr)
handles               # list live handles and their (idx,gen)
help                  # show help
quit                  # exit
```

Example session:
```
alloc> init 8
alloc> new 64              # hid=0  ptr=0xAAA0
alloc> writeb 0 0 42
alloc> move 0              # 0xAAA0 -> 0xDDC0
alloc> pin 0
alloc> readb 0 0 1         # 2A
alloc> unpin 0
```

---

## How It Works

- **Handle** = `{idx, gen}`. Stable identity for a slot.
- **Table slot** holds: `ptr`, `size`, `gen`, `pins`, `alive`.
- **Generation bump** each time a slot becomes alive, preventing **ABA**: stale handles don’t match.
- **Pin/Unpin**: prevent moving while the block is actively used.
- **Move**: allocate new block, `memcpy`, free old, update `ptr`. Data persists; address changes.
- **Free**: return slot index to a LIFO free list.

Complexities:
- `alloc_new`: O(1) (excluding `malloc`).
- `move`: O(size) due to `memcpy`.
- `pin/unpin/free`: O(1).

---

## Troubleshooting

- **`move failed`**: block is pinned (`pins > 0`) or handle is stale/invalid.
- **Reads/Writes error**: check offset/length bounds.
- **OOM**: `alloc_new` returns an invalid handle `{idx=UINT32_MAX, gen=0}`.
- **Stale handle**: after `free`, the same slot may be reused with higher `gen`. Old handle becomes invalid by design.

---
