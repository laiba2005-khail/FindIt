> Note: the code now lives in four file pairs (DataStructures, CampusGraph, Services, Application). Class and function names below are unchanged; see the table in README.md for which file holds which class.

# FindIt – Viva guide (58 questions with answers, dry runs, limitations)

Conventions: n = number of records, V/E = graph vertices/edges. "Ω" = best case, "O" = worst case. Everything below refers to the real code in `src/`.

---
## Member 1 – items, linked list, BST (Q1–Q12, Q41–Q43)

**Q1. Why a linked list for item records? Disadvantages versus an array?**
Reports arrive and disappear at run time. A linked list grows one node at a time (no resizing/copying), insertion at head or (with the tail pointer) end is O(1), and deleting needs no shifting. Disadvantages: no random access (so no binary search on the list), O(n) search, extra pointer per node, poor cache behaviour. Alternative: dynamic array – better for indexing and binary search, worse for middle deletes. We keep the list as the single authoritative store and add a BST for fast lookup.

**Q2. Show the pointer changes of `insertEnd`.**
List 101→102 (head→101, tail→102). Insert 103: `n = new Node(103)`; `tail->next = n` (102→103); `tail = n`. Empty list: `head = n; tail = n`. `insertFront`: `n->next = head; head = n; if (!tail) tail = n`.

**Q3. Dry run `remove` for first, middle and last node.**
List head→101→102→103←tail.
Middle (102): walk with `prev=101, cur=102`; `prev->next = cur->next` (101→103); `delete cur`.
First (101): `prev == nullptr` so `head = cur->next` (head→102).
Last (103): `prev=102`; `prev->next = nullptr`; because `cur == tail_`, `tail_ = prev` – forgetting this would leave a dangling tail. Empty list: loop never finds a node, returns false.

**Q4. Why is `insertEnd` O(n) in your code if the tail makes it O(1)?**
The pointer work is O(1), but we first call `find(id)` to refuse duplicate IDs (O(n)). The service guarantees unique IDs anyway; the check is a safety net. Without it the insert is Θ(1).

**Q5. Why index by ID with a BST?**
List search is O(n). A BST lets us find an ID by discarding one subtree per comparison: O(log n) on average and it also gives sorted traversals for reports. The BST stores `ID -> Item*`; it never owns or copies an item.

**Q6. Is a BST always O(log n)? What happens with sorted IDs?**
No. Average O(log n) for random order, **worst O(n)** when the tree is a chain. FindIt's IDs are issued in increasing order, which would make the live index a chain. So `FindItService::balanceIndexIfNeeded()` checks the depth reached by the last insert; if it exceeds ~2·log₂(n) it calls `ItemBST::rebalance()` (collect inorder, rebuild median-first, O(n)). Menu 15→6 shows the raw skewed tree (height 15) versus a balanced one (height 4) for the same IDs. An AVL tree would guarantee the bound; we chose the simpler explainable approach.

**Q7. Dry run: insert 50, 30, 70, 20, 40, 60, 80.**
50 root; 30 < 50 left; 70 right; 20 → left of 30; 40 → right of 30; 60 → left of 70; 80 → right of 70. Height 3.

**Q8. Give the three traversals of that tree.**
Inorder (L,N,R): 20 30 40 50 60 70 80 (ascending). Preorder (N,L,R): 50 30 20 40 70 60 80. Postorder (L,R,N): 20 40 30 60 80 70 50. Base case: `node == null` returns. Recursive case: visit children. Menu 15→5 prints each call, base case and return.

**Q9. Show BST delete for 0, 1 and 2 children.**
Leaf (20): parent's link becomes null. One child: the child replaces the node. Two children (delete 30 with children 20 and 40): find the inorder successor = smallest in the right subtree (40), copy its id/pointer into the node, then delete the successor from the right subtree. Tree: 50→(left 40→left 20). Our `removeRec` returns the new subtree root so parent links are fixed automatically.

**Q10. The BST holds `Item*`. When could that pointer dangle?**
When the list node is deleted while the BST still points at it. So delete order is always BST first, then list (see `deleteItem`, undo of add). Updates change the node *in place* (`items_.update`), so pointers stay valid. `verifyConsistency()` checks that every BST pointer equals the list node address.

**Q11. Explain the base and recursive case of your recursive list display.**
`displayRec(node)`: base case `node == nullptr` → return. Recursive case: print the node, then call `displayRec(node->next)`. Calls stack up to depth n and return in reverse order (the trace shows "return from displayRec(…)"). Time O(n), extra space O(n) for the call stack. `countRec` returns `1 + countRec(next)`.

**Q12. How are IDs kept unique and never reused?**
One global counter `nextItemId` (L and F share it, display prefix L/F). It is saved in the `#META` line of `history.csv` and, on load, raised to `max(stored ID)+1`. Deleting the newest record does not decrease it (tested). The list also refuses duplicate IDs and the loader skips duplicate rows.

**Q41. Why not a hash table, AVL tree or B-tree?**
Hash table: O(1) lookup but no ordering, and the course module needs a hierarchical structure. AVL: guaranteed O(log n), but rotations add code we would have to defend; optional in the brief – listed as future work. B-tree: built to minimise disk reads; our records are in memory and few. Red-black: same reasoning as AVL.

**Q42. Can an item's ID be changed by an edit?**
No. `ItemLinkedList::update` copies all fields and then restores `id`. The ID is the BST key.

**Q43. How are invalid statuses prevented?**
`ItemRules::isValidStatusFor` (allowed set per report type) and `canTransition(type, from, to, manual)` (e.g. a manual change to `RETURNED` is refused; only the claim workflow may do it). Loading a row with a bad status is rejected and logged.

---
## Member 2 – queue, stack, claims, verification, undo (Q13–Q22, Q44–Q46)

**Q13. Why a queue for claims? Is FIFO always fair?**
Claims must be handled in the order submitted: enqueue at the rear, dequeue at the front, both O(1). FIFO is simple and transparent, but a first claimant may be wrong (so we verify), and it ignores urgency. Alternatives: priority queue by waiting time or by match score (rejected: score is not proof of ownership, and ranking by it could be seen as unfair).

**Q14. Dry run of the queue pointers.**
Empty: front=rear=null. Enqueue C1: `front=rear=C1`. Enqueue C2: `rear->next=C2; rear=C2`. Enqueue C3 likewise. Dequeue: `front=C2`, delete C1. Dequeue, dequeue: after C3 is removed `front=null`, so `rear` is also set to null (otherwise rear would dangle).

**Q15. How are empty-queue cases handled?**
`dequeue`/`front` return `false` instead of reading a null pointer. The service answers "No pending claims" and the menu prints "queue is empty". Tested (including enqueue again after emptying).

**Q16. Why a stack for undo, and what is stored?**
Undo must reverse the *most recent* action first – LIFO. Each `Operation` stores the type, a full `before` and `after` Item snapshot, and the private clues for found items, which is enough to restore everything.

**Q17. Dry run: push A, push B, pop, pop, pop.**
Push A: `top→A→null`. Push B: new node's next = A, `top→B→A`. Pop: returns B, `top→A`. Pop: returns A, `top=null`. Third pop: returns false, "undo stack is empty".

**Q18. How does undo keep every structure consistent?**
Undo of *add*: remove from BST, heap, list, private store. Undo of *delete*: re-insert into list, then BST (and rebalance check), restore private clues, `syncHeap`. Undo of *status update/edit*: `items_.update(id, before)` in place, `syncHeap`. After each undo the service saves all files. `workflow_tests` call `verifyConsistency()` after each case.

**Q19. When is an undo refused, and why?**
If the item no longer equals the "after" snapshot (e.g. a claim changed its status), or claims now reference it, or the ID already exists. Blindly restoring would corrupt state, so the operation is discarded with an explanation (tested: update → claim submitted → undo refused).

**Q20. How are multiple successful claims for one item prevented?**
(1) Submission refuses items that are `RETURNED` or have an approved claim. (2) When a claim reaches the front and another claim for that item was already approved, `decideClaim` forces an automatic rejection. (3) Handover requires status `CLAIM_PENDING` and an APPROVED claim; the item then becomes `RETURNED` (terminal).

**Q21. How are private details protected?**
They are not part of `Item`; they live in `privates_` / `private_details.csv`. `getPrivateClues` returns false unless an admin is logged in. Student screens use only `Item` fields. Claimant answers are blanked in `claimStatusFor`. Rejection notes are labelled "visible to the claimant". Limitation: the files themselves are plain text on disk.

**Q22. Why must matching and verification be separate?**
A score only says two reports look similar; anyone can describe a public item. Ownership needs knowledge only the owner has (private clues) judged by a person. The engine never approves, and the claim screen shows the score as "advisory only".

**Q44. What happens to the item and the lost report when a claim is rejected?**
`releaseReservations`: if no other pending/approved claim exists for the found item and it is `CLAIM_PENDING`, it returns to `FOUND` and re-enters the heap; the lost report goes from `MATCH_FOUND` back to `LOST` if no other pending claim links to it.

**Q45. Why can claim decisions not be undone?**
They have external effects (an item may already be handed over). The brief only requires add / status update / delete; the stack is limited to operations whose full inverse is known and safe.

**Q46. Name fraud-prevention rules in code.**
Admin PIN; private clues; claimant must supply details; cannot claim an item you reported; one pending claim per person per item; lost report must be yours; auto-reject after approval; claims against returned items refused; recovery records cannot be deleted.

---
## Member 3 – heap, matching, searching, sorting (Q23–Q36, Q47–Q50)

**Q23. Why a heap for unclaimed items instead of a sorted list or BST?**
We repeatedly need "the item waiting longest". A heap gives O(1) peek and O(log n) insert/extract without keeping everything sorted. A sorted array makes insert O(n); a BST also works but is heavier and can skew. A full ordering is produced by repeated extract (O(n log n)), which menu 12→1 does on a *copy*.

**Q24. Dry run heapify-up: insert days 5, 12, 3, 30, 18, 25, 9.**
[5] → add 12 at idx1, parent 5 → swap → [12,5] → add 3 → [12,5,3] → add 30 at idx3, parent idx1 (5) swap, parent idx0 (12) swap → [30,12,3,5] → add 18 at idx4, parent idx1 (12) swap → [30,18,3,5,12] → add 25 at idx5, parent idx2 (3) swap → [30,18,25,5,12,3] → add 9 at idx6, parent 25 larger, stop → **[30,18,25,5,12,3,9]** (this is what menu 15→7 prints).

**Q25. Dry run heapify-down: extract max from that heap.**
Return 30. Move last (9) to root: [9,18,25,5,12,3]. Children 18 and 25 → larger 25 → swap → [25,18,9,5,12,3]; idx2's only child is idx5 (3) < 9 → stop. Next extract returns 25: move 3 to root [3,18,9,5,12]; children 18, 9 → swap with 18 → [18,3,9,5,12]; idx1 children 5, 12 → swap with 12 → [18,12,9,5,3].

**Q26. Why store the heap in an array? Index formulas?**
A heap is a complete binary tree, so level-order fits an array with no pointers: parent `(i-1)/2`, children `2i+1`, `2i+2`. Better locality and no node allocation.

**Q27. What about equal priorities?**
The comparator `HigherDaysFirst` breaks ties by the lower item ID, so output is deterministic (tested: F201 before F207 with equal 12 days).

**Q28. Why does the heap store only item IDs, and how is it kept correct?**
To avoid a second copy of the item. `syncHeap` inserts/updates/removes one entry when a status or date changes; `rebuildHeap` builds the heap from scratch with Floyd's O(n) bottom-up method (used at load and when the reference date changes). `verifyConsistency` checks membership and priorities. Finding an ID in the heap is O(n) (limitation; a position map would fix it).

**Q29. How could a Min Heap prioritise deadlines?**
Same `BinaryHeap` with the comparator "earlier deadline first": the root would be the item whose storage/disposal deadline is soonest. Only the comparator changes.

**Q30. Explain the matching score with an example.**
L101 (black leather wallet, Cafeteria, 20 Nov) vs F106 ("Near Cafeteria", 20 Nov): category same = 25; colour same = 20; "Near Cafeteria" resolves to the Cafeteria vertex = 20; same day = 20; name words 1/1 → 9 and keyword overlap 3 of 6 (wallet, black, leather) → 3; text = 12. **Total 97 → High (≥ 80).** Medium is 50–79, Low < 50; below 30 candidates are not listed.

**Q31. Can false positives occur? Is it AI?**
Yes – two black wallets lost the same day at the same place will score high. That is why a person verifies private clues. It is a deterministic rule-based algorithm, not machine learning.

**Q32. How are nearby locations handled?**
The campus graph's all-pairs distances are precomputed with Dijkstra when the engine is built. Same area 20 points; ≤5 units 15; ≤10 units 10; ≤15 units 5; otherwise 0. Free text such as "Near Cafeteria" is resolved to a vertex by `resolveLocation`.

**Q33. Why does a different category reject a candidate?**
A wallet is never a laptop; allowing partial credit would flood users with nonsense. The brief allows disqualification. It is a hard rule documented in the output ("Category mismatch… rejected").

**Q34. Why does binary search need sorted data? Dry run.**
Each comparison discards half the range *assuming order*. Sorted [3,5,7,19,23,42,61,88], key 61: lo=0,hi=7 mid=3 (19<61) → lo=4; mid=5 (42<61) → lo=6; mid=6 → 61 found: **3 comparisons**. Linear search on the unsorted [42,7,19,3,88,23,5,61] for 88 takes 5 comparisons. Menu 15→3 also shows binary search missing an existing key on unsorted data.

**Q35. Compare bubble, selection and merge; dry run on [5,1,4,2].**
Bubble: pass 1 swaps 5↔1, 5↔4, 5↔2 → [1,4,2,5] (3 comp, 3 swaps); pass 2: 4↔2 → [1,2,4,5] (2 comp, 1 swap); pass 3 no swap → stop. Total 6 comparisons, 4 swaps. Selection: i=0 min 1 → swap → [1,5,4,2]; i=1 min 2 → swap → [1,2,4,5]; i=2 no swap: 6 comparisons, 2 swaps. Merge: split [5,1],[4,2] → [1,5],[2,4]; merge takes 1,2,4,5: 5 comparisons total. Bubble best Ω(n) (early exit), selection always Θ(n²) comparisons, merge always Θ(n log n).

**Q36. Merge sort: recursion, stability, space?**
Base case: range of 0/1 elements. Recursive case: sort both halves, merge through a temporary buffer (O(n) extra space). Stable because ties take the left element first (`less(right,left)` is strict). We use it to rank matches, so equal scores keep list order.

**Q47. How do you interpret your benchmark?**
At n=5000: linear ≈ 3218 average comparisons (max 5000) vs binary ≈ 12 (max 13). Sorts: bubble ≈ 12.5 M comparisons, selection ≈ 12.5 M but only ≈ 5 k swaps, merge ≈ 55 k comparisons. Multiplying n by 10 multiplies the quadratic algorithms' comparisons by ≈ 100, merge by ≈ 14–16. Time is shown but noisy.

**Q48. Give O, Ω (and Θ) for the main algorithms.**
Linear search O(n), Ω(1). Binary search O(log n), Ω(1). Bubble O(n²), Ω(n). Selection Θ(n²). Merge Θ(n log n). BST search O(n) worst / Ω(1) best / O(log n) average. Heap insert O(log n), Ω(1); extract Θ(log n). BFS/DFS Θ(V+E). Dijkstra O((V+E) log V). Linked-list search O(n), Ω(1); queue/stack ops Θ(1).

**Q49. Why count comparisons instead of only measuring time?**
For small n the clock resolution and system noise dominate; comparison counts are deterministic and show the growth rate.

**Q50. Why merge sort for ranking matches?**
Guaranteed O(n log n), stable, and match lists are small, so the O(n) buffer is irrelevant. Bubble/selection are included to be benchmarked and explained.

---
## Member 4 – graph, files, integration (Q37–Q40, Q51–Q56)

**Q37. Why an adjacency list instead of a matrix?**
The campus is sparse (10 vertices, 15 edges). List: O(V+E) space, iterate neighbours in O(degree). Matrix: O(V²) space, O(1) edge test but O(V) neighbour scan. Our nodes are `Edge{to, weight, next}` kept in each vertex's list in alphabetical order of the neighbour's name (undirected: stored twice), so BFS, DFS and Dijkstra all explore neighbours in the same order.

**Q38. Dry run BFS Cafeteria → Library; why a queue?**
Queue holds the "frontier" in discovery order, so vertices are explored by number of edges. Dequeue Cafeteria; enqueue its neighbours in alphabetical order: Academic Block A, Library (Library is the target → stop). Parent chain gives Cafeteria → Library: 1 edge (but 10 distance units). Time O(V+E), space O(V). Uses our own `LinkedQueue<int>`.

**Q39. Explain your DFS and the output order.**
Recursive: mark visited, record, recurse into each unvisited neighbour, backtrack when neighbours are exhausted. From Main Gate the order is Main Gate → Academic Block A → Academic Block B → Laboratory → Auditorium → Student Center → Cafeteria → Library → Parking Area → Sports Complex (neighbours are taken in alphabetical order). `dfsRoute` also records each vertex's parent, so the route DFS found to a destination can be rebuilt (Library → Auditorium via DFS is 4 walkways / 19 units, while BFS and Dijkstra give 3 walkways / 16 units). `componentCount` runs DFS from every unvisited vertex. O(V+E); recursion depth ≤ V.

**Q40. Dry run Dijkstra Cafeteria → Library. Why positive weights?**
Settle Cafeteria (0): relax Block A 3, Library 10, Student Center 3. Settle Block A (3, tie broken by vertex index): Block B 8, **Library 7** (<10), Main Gate 9. Settle Student Center (3): Auditorium 10, Main Gate 11 not better than 9, Parking 8. Settle Library (7) = target → **Cafeteria → Academic Block A → Library = 7**. Once a vertex is settled with the smallest tentative distance, a later path cannot be shorter *only if no edge is negative*; `addEdge` rejects weights ≤ 0. Complexity O((V+E) log V) with the heap; we use lazy deletion (stale heap entries are skipped), so the heap may hold up to E entries.

**Q51. BFS, DFS and Dijkstra gave different answers – is something wrong?**
No: BFS minimises the number of edges (Cafeteria→Library direct, 10 units); Dijkstra minimises total distance (7 units via Block A); DFS explores and returns one traversal order, not an optimal route. Menu 14→6 prints all three.

**Q52. Why were Bellman-Ford, Prim and Kruskal excluded?**
Bellman-Ford solves shortest paths with negative edges (O(VE)); walking distances are positive so Dijkstra is faster and simpler. Prim/Kruskal build a minimum spanning tree – the cheapest network connecting *all* locations – which FindIt never needs; FindIt needs routes between two chosen locations. They are valid algorithms, just not needed for this business function.

**Q53. How does persistence work and why write to a temporary file?**
After every mutation `saveAll` writes `items.csv`, `private_details.csv`, `claims.csv`, `history.csv` through `writeAtomic`: write `name.tmp`, flush, then `remove(old)` + `rename(tmp, name)` (C library calls). A crash while writing leaves the old file intact (a crash in the tiny gap between remove and rename leaves the complete .tmp file). Text uses `|` as separator with `\p`, `\\`, `\n` escapes (tested with pipes and newlines in text).

**Q54. What does loading validate?**
Field counts, numeric IDs, report type, category, required fields, calendar dates, valid status per type, duplicate IDs, claim references to existing items, orphan private clues. Bad rows are skipped, counted, shown and appended to `rejected_records.log`. A missing file is reported, not fatal.

**Q55. How do you know memory structures match the files after loading?**
`loadAll` rebuilds list → BST (balanced) → private store → claim queue (sorted by claim ID = FIFO) → heap (Floyd build), repairs statuses that disagree with claim records (and reports each repair), then runs `verifyConsistency()` and reports problems.

**Q56. Memory management: who frees what?**
Every class owning nodes has a destructor (`~ItemLinkedList`, `~LinkedQueue`, `~UndoStack`, `~ItemBST`, `~CampusGraph`, `~SimpleVec`, `~BinaryHeap`). Node-based structures delete copy construction/assignment to prevent double frees; array-based ones implement deep copy (rule of three). Temporary arrays use `new[]/delete[]`. The tests and a scripted run of the program were executed under AddressSanitizer with leak detection: no errors or leaks reported (Valgrind was not available).

---
**Q57. How does the ASCII visualisation work without simulating the algorithms?**
`CampusGraph::bfs/dfs/dijkstra` take an optional `RouteObserver*`. After every real operation (enqueue, dequeue, push, pop, heap insert/extract, distance update) the algorithm copies its OWN variables - the actual `LinkedQueue`, `LinkedStack`, `BinaryHeap` array, state/distance/parent arrays - into a `RouteSnapshot` and calls `onStep`. `GraphVisualizer` only draws that snapshot (fixed-coordinate boxes and orthogonal ASCII lines; weights are read from the graph). With no observer the same code runs silently. `visual_tests` checks the displayed structures against invariants.

**Q58. DFS is usually recursive - how did you show a real stack?**
`CampusGraph::dfs` is iterative with a manual `LinkedStack<DfsFrame>`. Each frame holds a location and the next walkway to try, so PUSH = go deeper and POP = backtrack, giving exactly the recursive visiting order (tested against the recursive `dfsRoute` for all 10 start locations). A recursive version is still used for route reconstruction and connectivity.

## Extra dry-run: linked-list `update` and BST pointer stability
`update(id, newData)` finds the node and assigns `*it = newData; it->id = id`. The node stays at the same address, so the BST pointer and any `Item*` held elsewhere stay valid.

## Known limitations to admit (examiners value honesty)
Console PIN is not real security; undo is session-only; matching tables are small; heap lookup by ID is O(n); plain BST needs the rebalance workaround; only tested with g++/Linux.
