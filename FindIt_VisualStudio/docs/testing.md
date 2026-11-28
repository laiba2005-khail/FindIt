> Note: the code now lives in four file pairs (DataStructures, CampusGraph, Services, Application). Class and function names below are unchanged; see the table in README.md for which file holds which class.

# Testing

## How to run
`make test` builds and runs five suites (C++17, they create temporary folders); `make sanitize` builds the application with AddressSanitizer + UBSan.

## What exists (526 assertions, all passing on the author's machine)
| Suite | Assertions | Covers |
|---|---|---|
| `tests/structure_tests.cpp` | 162 | Linked list (empty insert, many inserts, find/miss, delete first/last/empty, duplicate ID, update keeps ID, tail pointer after deletes, recursive count); queue (FIFO, empty dequeue/front, rear reset); stack (LIFO, empty pop/peek); BST (empty, duplicates, search comparisons, 3 traversals, delete leaf/one child/two children, skewed chain height = n, balanced rebuild); heap (empty, ascending/descending inserts, heap property after every insert, extract order, equal priorities, update/remove, copy independence, Floyd build); searching/sorting (linear/binary counts, binary on empty, bubble early exit, selection ≤ n-1 swaps, merge on duplicates/1 element/500 elements); utilities (escaping round trip, calendar validation, ID parsing, status transitions) |
| `tests/matching_tests.cpp` | 32 | Spec example (score 90–100, High), identical wording = 100, partial (similar colour, nearby location, 1-day gap), different colour, different category (rejected), far location/old date, found-before-lost date, weak description, synonyms, ranking descending, multiple candidates, returned/closed excluded, no match, reverse direction, confidence thresholds |
| `tests/graph_tests.cpp` | 77 | Default map (10 vertices, 15 edges), undirected edges, tolerant location lookup, Dijkstra (Cafeteria→Library = 7), BFS vs Dijkstra difference, DFS order/size, disconnected graph (unreachable, 2 components), rejected zero/negative/self-loop/duplicate edges, empty graph; all 15 walkway weights preserved; BFS Library→Auditorium (3 walkways, 16 units); DFS route; reachableFrom / disconnected location reporting; alphabetical neighbour order |
| `tests/workflow_tests.cpp` | 123 | Registration validation (empty name, bad/future date, unknown location/category, missing private clues, duplicate report); admin gating and private-clue protection; matching through the service; FIFO claims, auto-rejection of a second claim, handover, returned item cannot be claimed, recovery records protected; rejection releases item; heap order, overdue marking, reference-date change; undo of add/update/edit/delete incl. private clues, heap, BST, and refusal of stale undo; persistence across 4 restarts incl. escaped text, ID counter never reused; missing files; malformed rows, duplicate IDs, orphan claims/clues, status repair; BST depth stays small for 60 sequential IDs; `verifyConsistency()` after each scenario |

| `tests/visual_tests.cpp` | 132 | ASCII layout self-check (no overlaps, no diagonals, lines touch their boxes, all 15 walkways drawn), weights read from the real graph (a modified weight shows up), DFS stack / BFS queue / Dijkstra priority queue snapshots checked against invariants (stack is a real walk, push/pop/enqueue/dequeue change the size by one, queue keys vs distances, min-heap order, distances never increase), iterative DFS order equals the recursive DFS for every start, unreachable destinations |

## Additional verification performed
* All five suites were rebuilt with `-fsanitize=address,undefined` and run with leak detection: no errors, no leaks reported.
* The full console program was driven with piped input (register 10 reports, matching, claims, approve/auto-reject, handover, undo, Dijkstra trace, search lab, history) and restarted to confirm persistence. Scripts are in `docs/demo_inputs/`.
* Benchmarks (100/500/1000/5000) run and print comparison counts, swaps/moves and times.

## NOT verified (be honest in the viva)
* Windows / MinGW / Visual Studio builds (only g++ 13 on Linux).
* Valgrind (not available); AddressSanitizer/LeakSanitizer were used instead.
* Interactive terminal behaviour (tests use piped stdin); very large datasets (> a few thousand records) inside the menu application.
* The `weak` parts of matching (colour/synonym tables) are intentionally small; accuracy on real campus data is unknown.
