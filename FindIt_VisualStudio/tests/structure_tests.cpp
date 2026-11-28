// structure_tests.cpp - every data structure and algorithm tested in isolation.
#include "TestHarness.h"
#include "Application.h"

static Item mk(int id, const char* type = "LOST", const char* name = "Thing") {
    Item it; it.id = id; it.reportType = type; it.name = name; it.category = "Other"; it.colour = "Red";
    it.description = "d"; it.location = "Library"; it.date = "2026-11-01"; it.status = std::string(type) == "LOST" ? "LOST" : "FOUND"; it.reporter = "T";
    return it;
}
struct IntLess { bool operator()(int a, int b) const { return a < b; } };

static void linkedListTests() {
    SECTION("Linked list");
    ItemLinkedList l;
    CHECK(l.isEmpty()); CHECK(l.count() == 0);
    CHECK(!l.remove(1));                                   // delete from empty list
    CHECK(l.find(1) == nullptr);
    CHECK(l.insertEnd(mk(10))); CHECK(l.insertEnd(mk(20))); CHECK(l.insertFront(mk(5))); CHECK(l.insert(mk(30)));
    CHECK(l.count() == 4); CHECK(l.head()->data.id == 5);
    CHECK(!l.insertEnd(mk(20)));                           // duplicate ID rejected
    int cmp = 0;
    CHECK(l.find(30, &cmp) != nullptr); CHECK(cmp == 4);
    CHECK(l.find(99, &cmp) == nullptr); CHECK(cmp == 4);
    CHECK(l.findByName("thing") != nullptr);
    Item upd = mk(20, "LOST", "Renamed"); upd.id = 777;
    CHECK(l.update(20, upd)); CHECK(l.find(20)->name == "Renamed"); CHECK(l.find(20)->id == 20);   // ID cannot change
    CHECK(!l.update(99, upd));
    Item out;
    CHECK(l.remove(5, &out)); CHECK(out.id == 5); CHECK(l.head()->data.id == 10);        // delete first
    CHECK(l.remove(30)); CHECK(l.count() == 2);                                           // delete last
    CHECK(l.insertEnd(mk(40)));                                                           // tail pointer still right
    CHECK(l.find(40) != nullptr && l.count() == 3);
    CHECK(l.countRecursive() == 3);
    CHECK(l.remove(10)); CHECK(l.remove(20)); CHECK(l.remove(40)); CHECK(l.isEmpty());
    CHECK(l.insertEnd(mk(1)));                                                            // reuse after emptying
    l.displayRecursive(); l.display();
}

static void queueTests() {
    SECTION("Queue");
    ClaimQueue q;
    Claim c;
    CHECK(q.isEmpty()); CHECK(!q.dequeue(c)); CHECK(!q.front(c));      // empty queue handled safely
    for (int i = 1; i <= 3; ++i) { Claim x; x.claimId = i; x.foundItemId = 100 + i; x.claimant = "P" + std::to_string(i); q.enqueue(x); }
    CHECK(q.size() == 3); CHECK(q.front(c) && c.claimId == 1);
    CHECK(q.positionOf(3) == 3); CHECK(q.countForFoundItem(102) == 1); CHECK(q.containsClaimant(101, "p1"));
    CHECK(q.dequeue(c) && c.claimId == 1);                              // FIFO
    CHECK(q.dequeue(c) && c.claimId == 2);
    Claim y; y.claimId = 4; q.enqueue(y);
    CHECK(q.dequeue(c) && c.claimId == 3); CHECK(q.dequeue(c) && c.claimId == 4);
    CHECK(q.isEmpty()); CHECK(!q.dequeue(c));
    q.enqueue(y); CHECK(q.size() == 1);                                // rear reset correctly after emptying
    q.displayAll(); q.displayFront();
}

static void stackTests() {
    SECTION("Stack");
    UndoStack s;
    Operation op;
    CHECK(s.isEmpty()); CHECK(!s.pop(op)); CHECK(!s.peek(op));
    for (int i = 1; i <= 3; ++i) { Operation o; o.type = OpType::ADD_ITEM; o.after = mk(i); s.push(o); }
    CHECK(s.size() == 3); CHECK(s.peek(op) && op.after.id == 3);
    CHECK(s.pop(op) && op.after.id == 3);                               // LIFO
    CHECK(s.pop(op) && op.after.id == 2);
    CHECK(s.pop(op) && op.after.id == 1);
    CHECK(s.isEmpty());
    s.display();
}

static void bstTests() {
    SECTION("BST");
    ItemBST t;
    Item items[10];
    for (int i = 0; i < 10; ++i) items[i] = mk(i + 1);
    CHECK(t.isEmpty()); CHECK(t.search(5) == nullptr); CHECK(!t.remove(5)); CHECK(t.height() == 0);
    SimpleVec<int> v; t.inorder(v); CHECK(v.empty());                   // traversal of an empty tree
    const int order[7] = {50, 30, 70, 20, 40, 60, 80};
    Item nodes[7];
    for (int i = 0; i < 7; ++i) { nodes[i] = mk(order[i]); CHECK(t.insert(order[i], &nodes[i])); }
    CHECK(!t.insert(50, &nodes[0]));                                    // duplicate
    CHECK(t.size() == 7); CHECK(t.height() == 3);
    int cmp = 0;
    CHECK(t.search(60, &cmp) == &nodes[5]); CHECK(cmp == 3);
    CHECK(t.search(55) == nullptr);
    t.inorder(v); CHECK(v.size() == 7); CHECK(v[0] == 20 && v[6] == 80); CHECK(t.isOrdered());
    SimpleVec<int> pre, post; t.preorder(pre); t.postorder(post);
    CHECK(pre[0] == 50 && pre[1] == 30 && pre[2] == 20);
    CHECK(post[0] == 20 && post[1] == 40 && post[6] == 50);
    CHECK(t.remove(20));                                                // leaf
    CHECK(t.remove(30));                                                // one child (40)
    CHECK(t.search(40) == &nodes[4]);
    CHECK(t.remove(50));                                                // two children (root)
    CHECK(t.search(50) == nullptr); CHECK(t.search(60) == &nodes[5]); CHECK(t.isOrdered()); CHECK(t.size() == 4);
    t.clear(); CHECK(t.isEmpty());
    // skewed tree: sorted insertions become a chain -> O(n)
    for (int i = 0; i < 10; ++i) t.insert(i + 1, &items[i]);
    CHECK(t.height() == 10);
    t.search(10, &cmp); CHECK(cmp == 10);
    t.rebalance();                                                      // median-first rebuild: chain -> balanced
    CHECK(t.height() == 4); CHECK(t.size() == 10); CHECK(t.isOrdered()); CHECK(t.search(10, &cmp) == &items[9] && cmp <= 4);
    t.traceInorder(); t.displayTree();
}

static void heapTests() {
    SECTION("Heap");
    PriorityHeap h;
    HeapRecord r;
    CHECK(h.isEmpty()); CHECK(!h.extractMax(r)); CHECK(!h.peekMax(r));
    const int days[8] = {5, 12, 3, 30, 18, 25, 9, 12};
    for (int i = 0; i < 8; ++i) { h.insert(200 + i, days[i]); CHECK(h.isValid()); }
    CHECK(h.peekMax(r) && r.days == 30 && r.itemId == 203);
    CHECK(h.extractMax(r) && r.days == 30); CHECK(h.isValid());
    CHECK(h.extractMax(r) && r.days == 25);
    CHECK(h.extractMax(r) && r.days == 18);
    CHECK(h.extractMax(r) && r.days == 12 && r.itemId == 201);          // equal priorities: lower ID first
    CHECK(h.extractMax(r) && r.days == 12 && r.itemId == 207);
    CHECK(h.updatePriority(200, 99)); CHECK(h.peekMax(r) && r.itemId == 200 && h.isValid());
    CHECK(h.remove(200)); CHECK(!h.contains(200)); CHECK(h.isValid());
    CHECK(!h.remove(12345));
    h.display();
    PriorityHeap asc, desc;                                              // ascending / descending insertion orders
    for (int i = 1; i <= 20; ++i) { asc.insert(i, i); desc.insert(i, 21 - i); }
    CHECK(asc.isValid() && desc.isValid());
    HeapRecord recs[5]; for (int i = 0; i < 5; ++i) { recs[i].itemId = i; recs[i].days = (i * 7) % 5; }
    PriorityHeap b; b.rebuild(recs, 5); CHECK(b.isValid() && b.size() == 5);
    PriorityHeap copy = asc; CHECK(copy.size() == 20); copy.extractMax(r); CHECK(asc.size() == 20);   // deep copy
}

static void algorithmTests() {
    SECTION("Searching and sorting");
    int a[8] = {42, 7, 19, 3, 88, 23, 5, 61};
    long c = 0;
    CHECK(Search::linearSearchInt(a, 8, 88, c) == 4 && c == 5);
    CHECK(Search::linearSearchInt(a, 8, 1000, c) == -1 && c == 8);
    CHECK(!Search::isSortedAscending(a, 8));
    int s1[8], s2[8], s3[8];
    for (int i = 0; i < 8; ++i) s1[i] = s2[i] = s3[i] = a[i];
    SortStats b, s, m;
    bubbleSort(s1, 8, IntLess(), b); selectionSort(s2, 8, IntLess(), s); mergeSort(s3, 8, IntLess(), m);
    CHECK(Search::isSortedAscending(s1, 8) && Search::isSortedAscending(s2, 8) && Search::isSortedAscending(s3, 8));
    CHECK(s1[0] == 3 && s1[7] == 88); CHECK(s.swaps <= 7); CHECK(s.comparisons == 28); CHECK(m.comparisons < s.comparisons);
    CHECK(Search::binarySearchInt(s3, 8, 61, c) == 6 && c <= 4);
    CHECK(Search::binarySearchInt(s3, 8, 4, c) == -1);
    CHECK(Search::binarySearchInt(s3, 0, 4, c) == -1 && c == 0);       // empty array
    int one[1] = {9}; mergeSort(one, 1, IntLess(), m); CHECK(one[0] == 9);
    bubbleSort(one, 0, IntLess(), b); selectionSort(one, 0, IntLess(), s);
    int sortedAlready[5] = {1, 2, 3, 4, 5}; bubbleSort(sortedAlready, 5, IntLess(), b); CHECK(b.comparisons == 4 && b.swaps == 0);   // early exit
    int dup[6] = {3, 1, 3, 1, 2, 2}; mergeSort(dup, 6, IntLess(), m); CHECK(Search::isSortedAscending(dup, 6));
    int big[500]; Benchmark::shuffleInts(big, 0, 1);
    for (int i = 0; i < 500; ++i) big[i] = i;
    Benchmark::shuffleInts(big, 500, 7);
    mergeSort(big, 500, IntLess(), m); CHECK(Search::isSortedAscending(big, 500));
    SimpleVec<int> v; for (int i = 0; i < 100; ++i) v.push_back(i); CHECK(v.size() == 100); v.removeAt(0); CHECK(v[0] == 1);
}

static void utilTests() {
    SECTION("Utilities and dates");
    CHECK(util::trim("  x  ") == "x"); CHECK(util::equalsIgnoreCase("AbC", "aBc")); CHECK(util::containsIgnoreCase("Near Cafeteria", "CAFE"));
    int v; CHECK(util::parseInt("42", v) && v == 42); CHECK(!util::parseInt("4x", v)); CHECK(!util::parseInt("", v));
    SimpleVec<std::string> f; f.push_back("a|b"); f.push_back("line\nbreak"); f.push_back("back\\slash");
    SimpleVec<std::string> back = util::splitRecord(util::joinRecord(f));
    CHECK(back.size() == 3 && back[0] == "a|b" && back[1] == "line\nbreak" && back[2] == "back\\slash");
    CHECK(Date::isValid("2026-02-28")); CHECK(!Date::isValid("2026-02-30")); CHECK(Date::isValid("2028-02-29")); CHECK(!Date::isValid("2026-13-01")); CHECK(!Date::isValid("26-1-1"));
    CHECK(Date::daysBetween("2026-11-20", "2026-11-23") == 3); CHECK(Date::daysBetween("2026-12-31", "2027-01-01") == 1);
    CHECK(ItemRules::parseItemRef("L101") == 101); CHECK(ItemRules::parseItemRef("f7") == 7); CHECK(ItemRules::parseItemRef("x9") == 0); CHECK(ItemRules::parseItemRef("-3") == 0);
    CHECK(ItemRules::canTransition("FOUND", "FOUND", "UNCLAIMED", true)); CHECK(!ItemRules::canTransition("FOUND", "FOUND", "RETURNED", true));
    CHECK(!ItemRules::canTransition("FOUND", "RETURNED", "FOUND", false)); CHECK(ItemRules::canTransition("LOST", "LOST", "CLOSED", true));
}

int main() {
    linkedListTests(); queueTests(); stackTests(); bstTests(); heapTests(); algorithmTests(); utilTests();
    return testSummary("structure_tests");
}
