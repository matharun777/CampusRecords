# 🎓 CampusRecords — Student Records System in C

A menu-driven student records system written in **C** that uses most of the data structures and algorithms from
**23CSE201 Procedural Programming using C** and **23CSE203 Data Structures and Algorithms**:
doubly linked list, hash table, AVL tree, stack, circular queue, heap, five sorting algorithms,
binary search, a graph with topological sort, and binary/CSV file handling.

```
========== CampusRecords ==========
 1. Add student            9. Students in CGPA range
 2. List all               10. Top K toppers (heap)
 3. Search by roll (hash)  11. Sort + compare algorithms
 4. Search by name         12. Binary vs linear search
 5. Update student         13. Verification queue
 6. Delete student         14. Course planner (graph)
 7. Undo last change       15. Statistics
 8. Rank list (AVL)        16. Export CSV
 0. Save and exit
```

## Run it

You need `gcc` and `make` (Linux, macOS, WSL, or MinGW on Windows).

```bash
make          # builds ./campus
./campus      # first run imports data/students.csv (35 sample students)
make test     # 686 unit-test checks
make memcheck # runs the tests under valgrind (Linux/WSL)
```

On Windows without `make`:
```
gcc -std=c11 -Iinclude -o campus.exe src/*.c
campus.exe
```

## Which data structure does what

| Feature | Data structure / algorithm | Complexity | File |
|---|---|---|---|
| Main storage | **Doubly linked list** (each node owns a `Student`) | insert / unlink O(1) | `src/dlist.c` |
| Search by roll number | **Hash table**, separate chaining, djb2 hash, doubles at load factor 0.75 | O(1) average | `src/hashtable.c` |
| Rank list, CGPA range query | **AVL tree** keyed by CGPA, with LL/RR/LR/RL rotations | O(log n) insert/delete, O(log n + k) range | `src/avl.c` |
| Undo last change | **Stack** of copies of the record before and after each change | O(1) push/pop | `src/algos.c` |
| Document verification line | **Circular queue** (array, wraps around) | O(1) enqueue/dequeue | `src/algos.c` |
| Top K toppers | **Max-heap** (build heap, then extract K) | O(n + k log n) | `src/algos.c` |
| Sort + compare | **Bubble, insertion, merge, quick (median-of-3), heap sort**, all counting comparisons | O(n²) vs O(n log n) | `src/algos.c` |
| Binary vs linear search | **Binary search** on the roll-sorted array | O(log n) vs O(n) | `src/algos.c` |
| Course planner | **Graph** (adjacency lists), **Kahn's topological sort** (queue), **DFS** for all prerequisites, cycle detection | O(V + E) | `src/graph.c` |
| Save / load | **Binary file** with a magic header, plus **CSV** import/export | O(n) | `src/records.c` |

### How the three structures stay in sync

Each student is stored **once**, in a linked-list node. The hash table and AVL tree only store **pointers**:

```
              ┌─────────────── hash table (roll → node) ───────────────┐
              ▼                                                         │
 list:  [A01] ⇄ [B02] ⇄ [C03] ⇄ ...      AVL tree (by CGPA):   [8.2 C03]
          ▲       ▲       ▲                                    /        \
          └───────┴───────┴──────────── pointers ─────── [9.1 A01]   [7.4 B02]
```

`records.c` is the only place that changes data. Every add, delete and update:
1. updates the list, the hash table and the AVL tree together. CGPA is the tree's key, so an update **removes the node from the tree before changing the CGPA and re-inserts it after**.
2. pushes an `UndoItem` (a copy of the record before and after the change) on the undo stack.

### Sample output: comparing sorts (n = 35, sort by CGPA)

```
Algorithm         Comparisons   Time(ms)
---------------------------------------------
Bubble sort               589      0.004
Insertion sort            337      0.001
Merge sort                136      0.002
Quick sort                181      0.003
Heap sort                 257      0.003
```

## C concepts used (23CSE201)

- **Structures**, arrays of structs, `typedef`, `enum`
- **Pointers**: pointer-to-pointer (`HEntry **link` in `ht_remove`), arrays of pointers (`Student **`), **function pointers** (comparators `CmpFn`, `VisitFn`, and an array of sort functions in `main.c`)
- **Dynamic memory**: `malloc` / `calloc` / `free`, with every allocation freed. Checked with valgrind and AddressSanitizer.
- **Recursion**: AVL insert/delete, merge sort, quick sort, DFS
- **Strings**: safe copying, case-insensitive search, a hand-written CSV parser that handles quoted names containing commas
- **Files**: binary `fread`/`fwrite` with a header check, text files with `fgets`/`fprintf`
- **Preprocessor**: include guards, `#define` constants, macros (`CHECK`, `BEGIN`/`END`), and `ifeq` OS detection in the Makefile
- **Modular programming**: headers in `include/`, one `.c` file per module

## Project structure

```
CampusRecords/
├── include/        student.h dlist.h hashtable.h avl.h algos.h graph.h records.h
├── src/            one .c file per header + main.c (menu)
├── tests/          test_main.c (686 checks)
├── data/           students.csv (sample), courses.txt (CSE sem 1–4 prerequisites)
├── docs/           ALGORITHMS.md
└── Makefile
```

## Tests

`make test` covers validation, hash table growth and collisions, AVL balance after 200 sorted inserts and 100 deletes,
the list/hash/AVL staying in sync (including changing a roll number), undo of add/delete/update,
binary + CSV round trips (rejecting a corrupt file), all 5 sorts on 300 records, binary search step count, the heap's top-K,
stack overflow handling, queue wrap-around, topological order, and cycle detection.

More notes on each algorithm: [docs/ALGORITHMS.md](docs/ALGORITHMS.md)
