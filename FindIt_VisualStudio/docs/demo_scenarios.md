# Live demo scenarios

Run with a fixed date so ages are predictable: `./findit --today 2026-11-23`. Reset the data first (`cp sample_data/* data/`).
Admin PIN: `admin123`. Location numbers: 1 Main Gate, 2 Library, 3 Cafeteria, 4 Block A, 5 Block B, 6 Parking, 7 Sports, 8 Student Center, 9 Laboratory, 10 Auditorium.
Ready-made inputs: `docs/demo_inputs/scenario1_register.txt` (`./findit --data /tmp/demo --today 2026-11-23 < file`).

| # | Scenario | Steps | Structure / algorithm | Expected output | Complexity | Pointer/memory change to explain |
|---|---|---|---|---|---|---|
| 1 | Register 5 lost + 5 found | menus 1 and 2 ×5 (or the input file), then 7 and 8 | Linked list insertEnd + traversal; BST insert | IDs L101–L105, F106–F110; lists show 5 + 5 | insertEnd O(1) (+O(n) duplicate check); traversal O(n) | `tail->next = newNode; tail = newNode` |
| 2 | Potential match | menu 4 → 1 → `L101` (sample data) | MatchingEngine, merge sort ranking | L101 vs F106: **97/100, High** with a 5-line breakdown | O(L·F) pairs; each score O(1) with precomputed Dijkstra distances | none (read only) |
| 3 | FIFO claims | menu 9 (3 pending claims C3, C4, C5), menu 10 → 1 | Queue enqueue/dequeue | C3 (Ayesha) first, approved; handover y → F106 RETURNED; C4 (same item) **auto-rejected** | O(1) each | `front = front->next`; rear untouched |
| 4 | Undo | menu 13 → `F112` → 1 → `UNCLAIMED`; menu 17 → y | Stack push/pop with snapshots | status FOUND→UNCLAIMED, then restored; heap updated too | O(1) + O(log n) heap fix | `top = newNode` / `top = top->next` |
| 5 | Unclaimed priority | menu 12 → 1, then 3, then 6 (set date 2026-12-01) | Max heap | F110 (34 days) first, then F108 (18) …; after date change days +8 | insert/extract O(log n), rebuild O(n) | array swaps child↔parent |
| 6 | Campus route | menu 14 → 3 (BFS) / 4 (DFS) / 5 (Dijkstra) / 6 (compare), Cafeteria → Library | Graph | BFS: Cafeteria→Library (1 edge, 10 units); Dijkstra: Cafeteria→Block A→Library (**7 units**); DFS order from Main Gate printed | BFS/DFS O(V+E); Dijkstra O((V+E)log V) | queue of ints / recursion stack / min-heap |
| 7 | Search benchmark | menu 15 → 3 (enter `F103`), then 15 → 2 | Linear vs binary vs BST | linear 14 comparisons worst, binary ≤ 4, shows binary failing on unsorted data | O(n) vs O(log n) | none |
| 8 | Recursion | menu 15 → 5 and 15 → 6 | Recursive BST traversal, recursive list | printed call/return trace with BASE CASE lines | O(n), stack depth = tree height / list length | call stack frames |

Extras worth showing: menu 15 → 7 (traced heap insert/extract), 15 → 4 (bubble vs selection vs merge on the live records), 15 → 9 (consistency check), 16 (history).
