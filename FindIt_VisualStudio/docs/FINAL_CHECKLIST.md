# Final project checklist (status as verified in the build environment)

Legend: ✅ implemented and covered by a test or a scripted run • ⚠️ implemented with a stated limitation • ❌ not done

## Module 1 – Linear structures
- ✅ Singly linked list: insert front/end/generic, search, update, safe delete, display, count, isEmpty (+ recursive display/count)
- ✅ Queue (manual, FIFO) for claims: enqueue, dequeue, front, display all, isEmpty, empty-safe
- ✅ Stack (manual) for undo: push, pop, peek, isEmpty, undo of add / status update / edit / delete
- ✅ Undo updates list, BST, heap, private clues and files consistently (stale undo refused)

## Module 2 – Hierarchical
- ✅ BST ID index: insert, search, delete (0/1/2 children), inorder/preorder/postorder, height
- ✅ Skew explained and demonstrated; ⚠️ ordinary BST with a balanced rebuild (not AVL)
- ✅ Max heap of unclaimed days: insert, extract, peek, heapify up/down, display, rebuild/update; items referenced by ID
- ✅ Min-heap variant explained (menu 12→7) and used inside Dijkstra

## Module 3 – Graph
- ✅ Adjacency list, add vertex/edge, display, search location, neighbours
- ✅ BFS (manual queue), DFS (recursive), Dijkstra (manual min-heap, trace, unreachable handled, positive weights only)

## Module 4 – Data processing
- ✅ Linear search and binary search with comparison counts; binary search failure on unsorted data demonstrated
- ✅ Bubble, selection, merge sort used for date/ID sorting and match ranking; benchmarked on identical datasets (100/500/1000/5000)
- ✅ Recursion: BST traversals, linked-list display/count, merge sort, DFS (base/recursive cases traced)

## Matching engine
- ✅ 25/20/20/20/15 weighted score with explanation, nearby locations, date tolerance, ranking, multiple candidates, closed/returned excluded, never auto-approves
- ✅ Described as rule-based (not AI/ML)

## Verification & fraud prevention
- ✅ Public vs private details separated; admin-only private access; duplicate/returned/second-approval claims blocked

## Application features
- ✅ All 18 menu entries (1–6 student, 7–17 admin, 18 exit); search by 7 criteria; available found items; statistics; transaction history
- ✅ Input validation, unique IDs, duplicate report prevention, error messages, empty-structure safety

## Persistence
- ✅ items/claims/private_details/history files, atomic save, load on startup, missing-file and malformed-row handling, IDs never reused

## Quality
- ✅ Modular classes/files; business logic separate from menus; destructors; copy rules; comments on key algorithms
- ✅ 526 test assertions pass; ASan/UBSan + leak detection clean
- ⚠️ Not verified: Windows/MSVC builds, Valgrind, interactive (non-piped) terminal sessions

## Documentation / deliverables
- ✅ README, architecture, data_structures, testing, demo_scenarios, group_division, viva_questions (56 Q&A with dry runs)
- ✅ Sample data (`data/`, pristine copy in `sample_data/`), tests, Makefile, ZIP
- ⚠️ Group member names are placeholders (not provided)
- ❌ Assignment 4 (3–4 min group video script) is separate and not part of this package unless requested
