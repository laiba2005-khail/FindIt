> Note: the code now lives in four file pairs (DataStructures, CampusGraph, Services, Application). Class and function names below are unchanged; see the table in README.md for which file holds which class.

# Data structures and algorithms – purpose, complexity, limits

| Structure | FindIt use | Insert | Delete | Search | Space | Limitation / alternative |
|---|---|---|---|---|---|---|
| Singly linked list (head+tail) | all Item records | O(1) front/end (+O(n) duplicate-ID check) | O(n) | O(n) | O(n) | No random access (array would allow binary search); no back pointer (doubly linked would ease delete) |
| Stack, generic (`LinkedStack<T>`) | explicit DFS stack shown by the visualiser | push O(1) | pop O(1) | peek O(1) | O(depth) | - |
| Queue (linked, front+rear) | pending claims, BFS | enqueue O(1) | dequeue O(1) | O(n) scan | O(n) | Strict FIFO ignores urgency (a priority queue could be used) |
| Stack (linked) | undo records | push O(1) | pop O(1) | – | O(n) | In-memory only |
| BST | ID -> Item* index | avg O(log n), worst O(n) | same | same | O(n) | Skews on sorted IDs -> balanced rebuild; AVL/Red-black would guarantee O(log n) |
| Max heap (array) | longest-waiting found items | O(log n) | extract O(log n); remove-by-ID O(n) find + O(log n) | peek O(1) | O(n) | No fast "find by ID" (needs a position map) |
| Min heap (same template) | Dijkstra frontier | O(log n) | O(log n) | – | O(V+E) entries (lazy deletion) | Decrease-key would avoid duplicates |
| Graph, adjacency list | campus map | addEdge O(deg) | – | edge lookup O(deg) | O(V+E) | Matrix is O(V²), wasteful for a sparse campus |
| BFS | fewest walkways | – | – | O(V+E) | O(V) | ignores weights |
| DFS (recursive) | reachability, components | – | – | O(V+E) | O(V) stack depth | not shortest path |
| Dijkstra | shortest walking distance | – | – | O((V+E) log V) | O(V+E) | needs positive weights (Bellman-Ford handles negatives) |
| Linear search | unsorted data | – | – | O(n), best Ω(1) | O(1) | – |
| Binary search | sorted ID array | – | – | O(log n), best Ω(1) | O(1) | requires sorted data |
| Bubble sort | benchmark | – | – | O(n²), best Ω(n) (early exit) | O(1) | many swaps |
| Selection sort | benchmark | – | – | Θ(n²) always | O(1) | ≤ n−1 swaps, not stable |
| Merge sort | rank matches, sort lists | – | – | Θ(n log n) | O(n) | extra buffer; stable |

## Recursion (base case / recursive case)
* BST inorder/preorder/postorder: base `node == null`; recursive on left and right child.
* BST destroy, height, balanced rebuild (`buildRange`: base `lo >= hi`).
* Linked list `displayRec`/`countRec`: base `node == nullptr`; recursive on `next`.
* Merge sort: base `hi - lo < 2`; recursive on both halves.
* DFS: recursion on every unvisited neighbour; backtracking when the neighbours are exhausted.

## Excluded topics (defensible reasons)
* **AVL / Red-black tree**: optional in the brief; an ordinary BST + balanced rebuild keeps the code explainable. AVL would be the next step for a guaranteed O(log n).
* **B-tree**: designed for disk blocks; the data is a few thousand in-memory records.
* **Bellman-Ford**: only needed for negative edge weights; walking distances are always positive, and Dijkstra is faster.
* **Prim / Kruskal (minimum spanning tree)**: FindIt asks for shortest *routes between two points*, not for a cheapest network connecting every location.
* **Hash table**: would give O(1) average ID lookup, but the brief requires demonstrating hierarchical structures, and ordered traversal is useful for reports.
* **std::list/queue/stack/priority_queue**: forbidden substitutes for the assessed structures.
