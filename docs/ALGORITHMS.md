# Algorithm notes (for viva)

## Hash table (`hashtable.c`)
- **Hash function**: djb2 → `hash = hash * 33 + c`, starting at 5381. It's fast and spreads short strings well.
- **Collision handling**: separate chaining. Each bucket is a linked list of entries.
- **Resizing**: when `size / capacity > 0.75`, capacity doubles and every entry is re-hashed. The existing entry nodes are moved rather than copied, so no new `malloc` is needed.
- **Delete trick**: walking with `HEntry **link` (a pointer to the `next` field) removes the head and middle nodes with the same code.

## AVL tree (`avl.c`)
- A BST where, at every node, `|height(left) − height(right)| ≤ 1`.
- After an insert or delete, `rebalance()` checks the balance factor:

| Case | Condition | Fix |
|---|---|---|
| LL | bf > 1, left child bf ≥ 0 | rotate right |
| LR | bf > 1, left child bf < 0 | rotate left on child, then right |
| RR | bf < −1, right child bf ≤ 0 | rotate left |
| RL | bf < −1, right child bf > 0 | rotate right on child, then left |

- **Key**: CGPA (descending), ties broken by roll number, so every key is unique.
- **Range query**: the tree is ordered, so whole subtrees outside `[min, max]` are skipped, giving O(log n + k).
- **Why not a plain BST?** Inserting students already sorted by CGPA would make a plain BST a linked list of height n. The test inserts 200 sorted records and checks that the height is ≤ 11.

## Sorting (`algos.c`)
| Algorithm | Best | Average | Worst | Stable | Extra memory |
|---|---|---|---|---|---|
| Bubble (with early stop) | n | n² | n² | yes | 1 |
| Insertion | n | n² | n² | yes | 1 |
| Merge | n log n | n log n | n log n | yes | n |
| Quick (median of 3, recurse on smaller half) | n log n | n log n | n² (rare) | no | log n |
| Heap | n log n | n log n | n log n | no | 1 |

Each algorithm counts its comparisons through one wrapper (`counted()`), so menu option 11 compares them fairly on the same input.

## Heap: top K (`top_k_by_cgpa`)
Building the max-heap bottom-up is O(n), and each of the K extractions is O(log n), so the total is **O(n + k log n)**. That's better than fully sorting (O(n log n)) when K is small.

## Undo stack
Each change pushes `{op, before, after}`:
- undo **ADD** → delete `after.roll`
- undo **DELETE** → re-add `before`
- undo **UPDATE** → update `after.roll` back to `before` (this also handles a changed roll number)

The stack holds the last 50 changes. When it's full, the oldest change is dropped.

## Circular queue
`rear = (front + count) % CAP`. Neither `front` nor `rear` ever needs shifting, so both enqueue and dequeue are O(1).

## Graph: course planner (`graph.c`)
- Courses are vertices, and an edge `A → B` means "A is a prerequisite of B". Each course keeps two adjacency lists: `out` and `in`.
- **Kahn's algorithm**: count incoming edges, put courses with 0 into a queue, and repeatedly remove one and decrease its neighbours' counts. If some course is never output, there's a **cycle**.
- **All prerequisites of a course**: DFS on the `in` edges with a `seen[]` array, which finds both direct and indirect prerequisites.

## Binary file format (`records.c`)
```
"CREC" (4 bytes) | version (int) | count (int) | count × struct Student
```
The magic bytes and version are checked on load, so a wrong or corrupted file is rejected instead of being read as garbage.
