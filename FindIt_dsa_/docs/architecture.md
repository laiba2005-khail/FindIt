> Note: the code now lives in four file pairs (DataStructures, CampusGraph, Services, Application). Class and function names below are unchanged; see the table in README.md for which file holds which class.

# FindIt – Architecture

## Layers
1. **Console layer** – `FindItApplication.cpp` (menus), `AlgorithmLab.cpp` (statistics + lab), `Console.cpp` (safe input; survives bad input and end-of-input).
2. **Business layer** – `FindItService` is the only code that changes data. `MatchingEngine` scores pairs and never prints.
3. **Data-structure layer** – hand-written containers, no STL containers behind them.
4. **Persistence layer** – `FileManager` (atomic save, validated load).

## One authoritative record, derived indexes
| Structure | Holds | Is it a copy? |
|---|---|---|
| `ItemLinkedList` | the Item records | **authoritative** |
| `ItemBST` | ID -> `Item*` into the list node | derived index (rebuildable) |
| `PriorityHeap` | (item ID, days unclaimed) for open FOUND items | derived index (rebuildable) |
| `ClaimQueue` | PENDING claims (FIFO) | authoritative for pending claims |
| `archive_` (SimpleVec<Claim>) | decided claims | authoritative for decided claims |
| `privates_` | private clues keyed by found-item ID | authoritative, admin-only access |

A claim lives in exactly one of queue/archive, so there are never two copies to keep in sync.
`FindItService::verifyConsistency()` checks: BST size = list size, BST pointers = list nodes, BST ordered, heap = exactly the
eligible FOUND items with correct priorities, heap property holds, every found item has private clues, pending claims match item statuses,
at most one approved claim per item, ID counter beyond the highest ID. The tests call it after nearly every workflow.

## Mutation order (every write goes through the service)
add: validate -> list -> BST -> private clues -> heap -> undo record -> history -> save files.
delete: BST first (it points into the list node) -> heap -> list -> private clues -> undo record -> history -> save.

## Data model and status transitions
Lost: `LOST -> MATCH_FOUND -> RECOVERED`, `LOST|MATCH_FOUND -> CLOSED` (manual).
Found: `FOUND / IN_CUSTODY / UNCLAIMED` (freely interchangeable, manual) `-> CLAIM_PENDING -> RETURNED`; a rejected claim returns the item to `FOUND`.
Claim: `PENDING -> APPROVED | REJECTED` (`CANCELLED` is valid in files but not produced by any menu).
`RETURNED`, `RECOVERED`, `CLOSED` are terminal. Administrators cannot set `CLAIM_PENDING`, `RETURNED`, `RECOVERED`, `MATCH_FOUND` by hand – only the claim workflow can.

## Claim workflow
1. Student submits a claim (needs identifying details; cannot claim own found item; no duplicate pending claim; lost report must be theirs) -> `enqueue`; found item -> `CLAIM_PENDING`; linked lost report -> `MATCH_FOUND`.
2. Admin reviews the **front** claim: public item data, PRIVATE clues, claimant's answers, advisory match score.
3. Approve/Reject (`dequeue`). Rejection needs a reason; if no other claim remains the item goes back to `FOUND`. If another claim for the item was already approved or the item is returned, the claim is **auto-rejected** (so two successful claims are impossible).
4. Handover confirmation: found -> `RETURNED`, lost -> `RECOVERED`, item leaves the heap.
Matching and verification are separate processes: the score never approves anything.

## Undo design
Each undoable operation (add, status update, edit, delete) pushes before/after snapshots (+ private clues for found items).
Undo pops, **verifies the item still equals the "after" snapshot** (otherwise refuses: e.g. a claim changed it), then restores list, BST, heap, private clues and files. Claim decisions are deliberately not undoable.

## Why these decisions
* Linked list as store: items are added/removed dynamically, no resizing, O(1) tail insert; the BST gives fast ID lookup that a list cannot.
* BST rebuilt balanced when too deep: IDs increase monotonically, which would otherwise turn the BST into a chain.
* One heap template for Max (unclaimed days) and Min (Dijkstra): one implementation to understand and test.
* Pipe-delimited files with escaping: avoids CSV quoting complexity while safely storing any text.
* Atomic file replace: protects data against crashes while saving.
