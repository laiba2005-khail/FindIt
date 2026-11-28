# FindIt – Intelligent Campus Lost & Found Management System
CS2003: Data Structures & Business Applications – Capstone Project (C++11 or newer, console)

## 1. Project overview
FindIt gives a university campus one organised place to report lost items, report found items, rank likely
matches, process ownership claims fairly (first-in, first-out), verify owners with *private* clues and record every
recovery. It is an academic project: every data structure is implemented by hand and has a real job in the business flow.

## 2. Business problem
Lost property is currently reported through WhatsApp groups, social media posts and reception desks. Reports are scattered,
nobody can see which found item matches which lost report, anyone can claim an item by simply asking, and there is no record
of who received what.

## 3. Objectives
* One structured register of lost and found reports.
* Explainable, rule-based matching with ranked candidates (a score is a suggestion, never proof).
* Safe ownership verification: public details are separate from private clues that only the administrator can read.
* Fair FIFO claim processing; an item can be returned only once.
* Prioritise the longest-waiting unclaimed items; keep an audit trail; allow safe undo.

## 4. Features
Student portal: report lost/found, search (by ID, name, category, colour, location, status, keyword), view available found items,
view potential matches (with score breakdown), submit claim, check claim status.
Administrator portal (PIN protected): view all lost/found (sortable), review claims, approve/reject, confirm handover, unclaimed items,
heap-based prioritisation + 7/14/30-day reminders, find by ID (details, private clues, update status, edit, delete), campus routes
(adjacency list, BFS, DFS, Dijkstra with step-by-step trace), statistics, transaction history, undo.
Campus Routes (menu 14) also has an ASCII graph visualiser: static map, and live step-by-step or animated DFS (stack), BFS (queue, levels) and Dijkstra (priority queue, distances) driven by the real algorithms.
Algorithm Lab (menu 15): benchmarks (100/500/1000/5000), linear vs binary vs BST search, bubble/selection/merge sort comparison on live
records, traced recursion, BST traversals + skew demo, traced heap insert/extract, queue/stack view, full consistency check.

## 5. User roles
| Role | Can do |
|---|---|
| Student / reporter / finder | Menus 1–6 (no login in the console model) |
| Administrator | Menus 7–17, private clues, claim decisions, undo (PIN, default `admin123`, override with env `FINDIT_ADMIN_PIN`) |

## 6. System architecture
```
Console UI  (FindItApplication, AlgorithmLab, Console)         -> input/output only
Business logic (FindItService, MatchingEngine)                  -> all rules, no printing/asking
Data-structure layer (ItemLinkedList, ItemBST, PriorityHeap/BinaryHeap, LinkedQueue/ClaimQueue,
                      UndoStack, CampusGraph, Sorting, Search)  -> manual implementations
Persistence (FileManager)                                       -> pipe-delimited *.csv files
```
The **linked list is the single authoritative store** of Item records. The **BST** (ID -> `Item*`) and the **heap** (item ID + days)
are *derived indexes* that reference it; they can always be rebuilt from the list. See `docs/architecture.md`.

## 7. Data structures implemented (all manual, no STL containers)
Singly linked list (items) • Queue (claims, BFS) • Stack (undo) • Binary Search Tree (ID index) • Binary Max Heap (unclaimed priority)
and Min Heap (Dijkstra) from one template • Adjacency-list graph • dynamic array (`SimpleVec`).
Details and complexity: `docs/data_structures.md`.

## 8. Algorithms implemented
BFS, DFS (recursive), Dijkstra (manual min-heap) • Linear search, Binary search • Bubble, Selection, Merge sort •
Recursive BST traversals (inorder/preorder/postorder), recursive list display/count, recursive merge sort •
Heapify up/down, Floyd heap build • BST delete (0/1/2 children) and balanced rebuild • weighted rule-based matching.

## 9. Class descriptions
| Class / file | Responsibility |
|---|---|
| `Item`, `Claim`, `MatchResult` | Plain data records; `ItemRules` holds statuses, transitions, validation |
| `ItemLinkedList` | Authoritative item store: insert front/end, find, update, remove, display (iterative + recursive) |
| `LinkedQueue<T>` / `ClaimQueue` | FIFO queue; claim-specific helpers |
| `UndoStack` | LIFO stack of `Operation` records with before/after snapshots |
| `ItemBST` | ID index with 3 recursive traversals, delete, balanced rebuild |
| `BinaryHeap<T,Cmp>` / `PriorityHeap` | Generic heap; Max Heap of days-unclaimed |
| `CampusGraph` | Adjacency list, BFS, DFS, Dijkstra, components |
| `MatchingEngine` | Weighted scoring (25/20/20/20/15) and ranking |
| `FileManager` | Atomic save, validated load |
| `FindItService` | Business rules, consistency between all structures and files |
| `FindItApplication`, `AlgorithmLab`, `Console` | Menus and safe input |

## 10. Build and run
See **HOW_TO_RUN.md** (Dev-C++, MinGW, Visual Studio, Linux). Short version: add the 8 files in `src` to a Dev-C++ project, set *Language standard* to ISO C++11, build, and run `FindIt.exe` (or `run_findit.bat`, which opens a wide console) from the folder that contains `data`.
`make` / `./findit --today 2026-11-23` on Linux. `make test` runs 5 test suites (C++17).

### Source layout (4 header/source pairs)
| File pair | Classes / modules |
|---|---|
| `DataStructures.h/.cpp` | SimpleVec, util (+StringBuilder), Date, Item/ItemRules, Claim, MatchResult, LinkedQueue, LinkedStack, ClaimQueue, UndoStack, ItemLinkedList, ItemBST, BinaryHeap, PriorityHeap, Sorting, Search, Benchmark |
| `CampusGraph.h/.cpp` | RouteSnapshot/RouteObserver, CampusGraph (BFS, DFS, Dijkstra) |
| `Services.h/.cpp` | MatchingEngine, FileManager, FindItService |
| `Application.h/.cpp` | Console, GraphVisualizer, FindItApplication (menus), Algorithm Lab, main() |
Basic headers only (iostream, fstream, string, cstdlib, cstdio, cstring, cctype, ctime). The `docs/` files mention the original one-class-per-file names; every class still exists, now inside the file pair listed above.

## 11. File storage
All files live in `data/` and use a pipe `|` delimiter (a `|`, `\` or newline inside text is escaped as `\p`, `\\`, `\n`).
| File | Columns |
|---|---|
| `items.csv` | id, type, name, category, colour, description, location, date, status, reporter |
| `private_details.csv` | foundId, clues (admin-only data) |
| `claims.csv` | claimId, foundItemId, lostItemId, claimant, submittedDate, status, decisionNote, claimantAnswers, handoverDate |
| `history.csv` | first line `#META|nextItemId|nextClaimId|nextSeq`, then seq, timestamp, action, targetId, detail |
| `rejected_records.log` | created only if malformed rows are met while loading |
Saving writes `*.tmp`, deletes the old file and renames, so a half-written file is never left under the real name. IDs are never reused (counters are persisted).

## 12. Sample output
```
Potential Match Found
  Lost Item  : L101
  Found Item : F106
  Similarity Score: 97/100
  Confidence: High
    Category : 25/25  Colour: 20/20  Location: 20/20  Date: 20/20  Name/Desc: 12/15
```
```
Dijkstra from Cafeteria to Library:  Cafeteria -> Academic Block A -> Library   Total distance: 7 units
```
(BFS answers `Cafeteria -> Library` – one edge but 10 units – which is exactly why Dijkstra is needed.)

## 13. Testing
`make test` runs 526 assertions in five suites (structures, matching, graph, workflow/persistence). The tests and the application were also run
under AddressSanitizer + UBSan with leak detection – no errors or leaks reported. See `docs/testing.md` for exactly what was and was not verified.

## 14. Limitations (honest list)
* Console prototype: no real authentication (single PIN), no per-student login; the claimant name is typed text.
* The undo stack is in memory only (cleared on restart); undo is refused if the record was changed afterwards.
* Matching is rule-based: colour/synonym tables are small, text comparison is keyword-based, and false positives are possible by design.
* Locations are limited to the fixed campus map; the graph is not editable from the menu.
* Item lookups in the heap by ID are O(n) (a position map would make updates O(log n)).
* The ordinary BST is rebuilt balanced only when an insert goes deeper than ≈2·log₂n; it is not an AVL tree.
* Tested with g++ 13 / Linux only; Windows/MSVC builds were not exercised. No Valgrind in the build environment (ASan/LSan used instead).

## 15. Future improvements
AVL tree index; per-user accounts and hashed PINs; editable campus map; fuzzy text similarity; email/WhatsApp notifications;
expiry/disposal policy driven by a Min Heap on deadlines; GUI.

## 16. Group member credits
| Member | Name | Main modules |
|---|---|---|
| Member 1 | [Name – to be added] | Item model, linked list, BST, registration & search |
| Member 2 | [Name – to be added] | Claim queue, undo stack, ownership verification |
| Member 3 | [Name – to be added] | Matching engine, heap, sorting, searching, benchmarking |
| Member 4 | [Name – to be added] | Graph, BFS/DFS/Dijkstra, integration, file handling |
See `docs/group_division.md`.
