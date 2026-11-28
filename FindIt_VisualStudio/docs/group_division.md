> Note: the code now lives in four file pairs (DataStructures, CampusGraph, Services, Application). Class and function names below are unchanged; see the table in README.md for which file holds which class.

# Group member division (4 members; names are placeholders)
Everyone must be able to explain the whole application; below is who is the first-line owner. For three members merge Member 2 into Members 1 and 3.

| Member | Responsibilities | Files owned | Functions that must be understood |
|---|---|---|---|
| **1 – [Name]** | Item model, linked list, BST, registration, search | `Item.*`, `ItemLinkedList.*`, `ItemBST.*`, `SimpleVec.h`, `Common.*`, menu 1/2/3/7/8/13 in `FindItApplication.cpp` | `insertFront/End`, `find`, `update`, `remove`, `displayRec/countRec`, BST `insert`, `search`, `removeRec`, traversals, `rebalance/buildRange`, `ItemRules::validateItem/canTransition`, `registerItem`, `searchItems` |
| **2 – [Name]** | Claims, queue, stack, ownership verification, undo | `Claim.h`, `LinkedQueue.h`, `ClaimQueue.*`, `UndoStack.*`, claim/undo parts of `FindItService.cpp`, menus 5/6/9/10/17 | `enqueue/dequeue/front`, `push/pop/peek`, `submitClaim`, `decideClaim`, `confirmHandover`, `releaseReservations`, `applyUndo`, `undoLast`, `getPrivateClues` |
| **3 – [Name]** | Matching engine, heap, sorting, searching, benchmarking, statistics | `MatchingEngine.*`, `MatchResult.h`, `Heap.h`, `PriorityHeap.*`, `Sorting.h`, `Search.*`, `Benchmark.*`, `AlgorithmLab.cpp`, menus 4/11/12/15 | `score` and the five point rules, `heapifyUp/Down`, `extract`, `removeAt`, `build`, `updatePriority`, bubble/selection/merge, linear/binary search, `computeStats` |
| **4 – [Name]** | Campus graph, BFS/DFS/Dijkstra, file handling, integration | `CampusGraph.*`, `FileManager.*`, `FindItService.*` (load/save/consistency), `Console.*`, `main.cpp`, `Makefile`, menus 14/16 | `addEdge`, `bfs`, `dfsRec`, `dijkstra`, `distancesFrom`, `saveAll`, `writeAtomic`, `loadItems`, `loadAll`, `verifyConsistency`, `rebuildHeap/rebuildBst` |

Likely viva questions per member: Member 1 → Q1–Q12, Q41–Q43 · Member 2 → Q13–Q22, Q44–Q46 · Member 3 → Q23–Q36, Q47–Q50 · Member 4 → Q37–Q40, Q51–Q56 (see `viva_questions.md`).
