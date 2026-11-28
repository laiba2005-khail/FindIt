// DataStructures.h - FILE 1 of 4: records, utilities and every manual data structure (list, queue, stack, BST, heap), sorting and searching.
#ifndef FINDIT_DATASTRUCTURES_H
#define FINDIT_DATASTRUCTURES_H
#include <iostream>
#include <string>
#include <cstdlib>
#include <ctime>
using namespace std;

// ======================================================================================
// SimpleVec - manual dynamic array
// ======================================================================================

// SimpleVec.h - minimal manually managed dynamic array (grow-by-doubling).
// Used instead of vector so that no STL container sits behind any assessed structure.

template <typename T>
class SimpleVec {
public:
    SimpleVec() : data_(nullptr), size_(0), cap_(0) {}
    SimpleVec(const SimpleVec& o) : data_(nullptr), size_(0), cap_(0) { copyFrom(o); }
    SimpleVec& operator=(const SimpleVec& o) {
        if (this != &o) { delete[] data_; data_ = nullptr; size_ = cap_ = 0; copyFrom(o); }
        return *this;
    }
    ~SimpleVec() { delete[] data_; }

    void push_back(const T& v) { if (size_ == cap_) grow(); data_[size_++] = v; }
    void clear() { size_ = 0; }
    void removeAt(int i) {
        check(i);
        for (int k = i; k < size_ - 1; ++k) data_[k] = data_[k + 1];
        --size_;
    }
    int size() const { return size_; }
    bool empty() const { return size_ == 0; }
    T& operator[](int i) { check(i); return data_[i]; }
    const T& operator[](int i) const { check(i); return data_[i]; }
    T* data() { return data_; }
    const T* data() const { return data_; }

private:
    T* data_;
    int size_;
    int cap_;
    void check(int i) const { if (i < 0 || i >= size_) { cerr << "SimpleVec index out of range\n"; exit(1); } }
    void grow() {
        int nc = (cap_ == 0) ? 8 : cap_ * 2;
        T* nd = new T[nc];
        for (int i = 0; i < size_; ++i) nd[i] = data_[i];
        delete[] data_;
        data_ = nd;
        cap_ = nc;
    }
    void copyFrom(const SimpleVec& o) {
        if (o.size_ == 0) return;
        cap_ = o.size_;
        data_ = new T[cap_];
        for (int i = 0; i < o.size_; ++i) data_[i] = o.data_[i];
        size_ = o.size_;
    }
};

// ======================================================================================
// util - string helpers and StringBuilder
// ======================================================================================

// Common.h - small string utilities shared by every module.

// Tiny replacement for ostringstream so that <sstream> is not needed: build text with <<.
class StringBuilder {
public:
    StringBuilder& operator<<(const string& v) { s_ += v; return *this; }
    StringBuilder& operator<<(const char* v) { s_ += v; return *this; }
    StringBuilder& operator<<(char v) { s_ += v; return *this; }
    StringBuilder& operator<<(int v) { s_ += to_string(v); return *this; }
    StringBuilder& operator<<(unsigned v) { s_ += to_string(v); return *this; }
    StringBuilder& operator<<(long v) { s_ += to_string(v); return *this; }
    StringBuilder& operator<<(unsigned long v) { s_ += to_string(v); return *this; }
    StringBuilder& operator<<(long long v) { s_ += to_string(v); return *this; }
    StringBuilder& operator<<(unsigned long long v) { s_ += to_string(v); return *this; }
    string str() const { return s_; }
private:
    string s_;
};

namespace util {
string trim(const string& s);
string toLower(const string& s);
string toUpper(const string& s);
bool equalsIgnoreCase(const string& a, const string& b);
bool containsIgnoreCase(const string& hay, const string& needle);
bool parseInt(const string& s, int& out);             // digits only (optional leading '-')
string padRight(const string& s, size_t width);  // pads or truncates with ".."
string repeat(char c, int n);
string escapeField(const string& s);             // protects '|', '\\' and newlines
SimpleVec<string> splitRecord(const string& line); // split on unescaped '|', unescapes fields
string joinRecord(const SimpleVec<string>& fields);
SimpleVec<string> tokenize(const string& s);     // lowercase alphanumeric words
}

// ======================================================================================
// Date - YYYY-MM-DD helpers and the reference date
// ======================================================================================

// Date.h - YYYY-MM-DD helpers and the application's "reference date" (today).

namespace Date {
bool parse(const string& s, int& y, int& m, int& d);  // strict YYYY-MM-DD with calendar validation
bool isValid(const string& s);
long toDayNumber(const string& s);                    // days since 1970-01-01 (0 if invalid)
long daysBetween(const string& from, const string& to); // to - from
string systemDate();                                  // real clock
string timestamp();                                   // real clock "YYYY-MM-DD HH:MM:SS"
string today();                                       // reference date (override or system date)
bool setToday(const string& s);                       // override reference date (demo/tests)
void clearToday();
}

// ======================================================================================
// Item record, private clues, statuses and validation rules
// ======================================================================================

// Item.h - the Item record (lost OR found report), private clues, and status/validation rules.

namespace Status {
static const string LOST = "LOST";
static const string MATCH_FOUND = "MATCH_FOUND";
static const string RECOVERED = "RECOVERED";
static const string CLOSED = "CLOSED";
static const string FOUND = "FOUND";
static const string CLAIM_PENDING = "CLAIM_PENDING";
static const string IN_CUSTODY = "IN_CUSTODY";
static const string RETURNED = "RETURNED";
static const string UNCLAIMED = "UNCLAIMED";
}

// PUBLIC information only. Private clues live in PrivateDetail (separate record, admin-only access).
struct Item {
    int id = 0;
    string reportType;   // "LOST" or "FOUND"
    string name;
    string category;
    string colour;
    string description;
    string location;
    string date;         // YYYY-MM-DD
    string status;
    string reporter;

    bool isLost() const { return reportType == "LOST"; }
    bool isFound() const { return reportType == "FOUND"; }
    string displayId() const { return string(isLost() ? "L" : "F") + to_string(id); }
    bool sameContent(const Item& o) const;
};

// Restricted ownership clues (scratches, stickers, bag contents ...). Only the administrator may read these.
struct PrivateDetail {
    int foundId = 0;
    string clues;
};

namespace ItemRules {
extern const char* const CATEGORIES[];
extern const int CATEGORY_COUNT;

string canonicalCategory(const string& input);   // "" when not a known category
bool isValidStatusFor(const string& type, const string& status);
// manual = an administrator typing a status change; system = claim/matching workflow.
bool canTransition(const string& type, const string& from, const string& to, bool manual);
bool isOpenLost(const string& status);       // eligible for matching (LOST, MATCH_FOUND)
bool isOpenFound(const string& status);      // eligible for matching (not RETURNED)
bool isUnclaimedEligible(const string& status); // belongs in the unclaimed priority heap
bool isTerminal(const Item& it);
int parseItemRef(const string& text, char* typeLetter = nullptr); // "L101"/"f102"/"101" -> 101, 0 if invalid
bool validateItem(const Item& it, string& error);
}

void printItemHeader();
void printItemRow(const Item& it);          // public columns only
void printItemDetails(const Item& it);      // public details block (never private clues)

// ======================================================================================
// Claim record
// ======================================================================================

// Claim.h - an ownership claim submitted against a FOUND report.

namespace ClaimStatus {
static const string PENDING = "PENDING";
static const string APPROVED = "APPROVED";
static const string REJECTED = "REJECTED";
static const string CANCELLED = "CANCELLED";
}

struct Claim {
    int claimId = 0;
    int foundItemId = 0;
    int lostItemId = 0;            // 0 = claimant did not link a lost report
    string claimant;
    string submittedDate;
    string status = ClaimStatus::PENDING;
    string decisionNote;      // visible to the claimant - must never contain private clues
    string claimantAnswers;   // what the claimant says identifies the item (admin-only)
    string handoverDate;      // empty until the item is physically handed over
};

// ======================================================================================
// MatchResult record
// ======================================================================================

// MatchResult.h - one scored (lost, found) candidate pair with a full breakdown.

struct MatchResult {
    int lostItemId = 0;
    int foundItemId = 0;
    int score = 0;                 // 0..100
    string confidence;        // High / Medium / Low / N/A
    int categoryPts = 0, colourPts = 0, locationPts = 0, datePts = 0, textPts = 0;
    string explanation;       // human-readable derivation of every point
};

// ======================================================================================
// LinkedQueue<T> - manual FIFO queue
// ======================================================================================

// LinkedQueue.h - manually implemented FIFO queue (singly linked, front + rear pointers).
// enqueue = O(1) at rear, dequeue = O(1) at front. Also used by BFS (LinkedQueue<int>).

template <typename T>
class LinkedQueue {
public:
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };

    LinkedQueue() : front_(nullptr), rear_(nullptr), count_(0) {}
    ~LinkedQueue() { clear(); }
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    void enqueue(const T& v) {
        Node* n = new Node(v);
        if (rear_) rear_->next = n; else front_ = n;   // empty queue: front and rear both become n
        rear_ = n;
        ++count_;
    }
    bool dequeue(T& out) {
        if (!front_) return false;                      // safe on empty queue
        Node* old = front_;
        out = old->data;
        front_ = old->next;
        if (!front_) rear_ = nullptr;                   // queue became empty
        delete old;
        --count_;
        return true;
    }
    bool front(T& out) const {
        if (!front_) return false;
        out = front_->data;
        return true;
    }
    bool isEmpty() const { return front_ == nullptr; }
    int size() const { return count_; }
    void clear() {
        while (front_) { Node* n = front_; front_ = n->next; delete n; }
        rear_ = nullptr;
        count_ = 0;
    }
    const Node* frontNode() const { return front_; }

private:
    Node* front_;
    Node* rear_;
    int count_;
};

// ======================================================================================
// LinkedStack<T> - manual LIFO stack
// ======================================================================================

// LinkedStack.h - manually implemented generic LIFO stack (singly linked, top pointer).
// push / pop / peek are O(1). Used by the iterative DFS so the stack shown on screen is the real one.

template <typename T>
class LinkedStack {
public:
    struct Node {
        T data;
        Node* next;
        Node(const T& d, Node* n) : data(d), next(n) {}
    };

    LinkedStack() : top_(nullptr), count_(0) {}
    ~LinkedStack() { clear(); }
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    void push(const T& v) { top_ = new Node(v, top_); ++count_; }       // new node points at the old top
    bool pop(T& out) {
        if (!top_) return false;                                       // empty stack handled safely
        Node* old = top_;
        out = old->data;
        top_ = old->next;
        delete old;
        --count_;
        return true;
    }
    bool peek(T& out) const { if (!top_) return false; out = top_->data; return true; }
    T* topPtr() { return top_ ? &top_->data : nullptr; }               // direct access to the top element
    bool isEmpty() const { return top_ == nullptr; }
    int size() const { return count_; }
    void clear() { while (top_) { Node* n = top_; top_ = n->next; delete n; } count_ = 0; }
    const Node* topNode() const { return top_; }

private:
    Node* top_;
    int count_;
};

// ======================================================================================
// ClaimQueue - FIFO queue of pending claims
// ======================================================================================

// ClaimQueue.h - FIFO queue of PENDING ownership claims (oldest claim is processed first).

class ClaimQueue : public LinkedQueue<Claim> {
public:
    void displayAll() const;                       // every pending claim in FIFO order
    void displayFront() const;                     // only the claim at the front
    int countForFoundItem(int foundId) const;
    int countForLostItem(int lostId) const;
    bool containsClaimant(int foundId, const string& claimant) const; // duplicate-claim check
    bool findById(int claimId, Claim& out) const;
    int positionOf(int claimId) const;             // 1 = front, 0 = not in queue
};

// ======================================================================================
// UndoStack - LIFO stack of reversible operations
// ======================================================================================

// UndoStack.h - manually implemented LIFO stack of reversible administrator operations.
// Each record stores full BEFORE and AFTER snapshots so the undo can (a) verify nothing changed since and
// (b) restore the exact previous state in the linked list, BST, heap and files.

enum class OpType { ADD_ITEM, UPDATE_STATUS, EDIT_ITEM, DELETE_ITEM };

struct Operation {
    OpType type = OpType::ADD_ITEM;
    Item before;                // state before the operation (unused for ADD_ITEM)
    Item after;                 // state after the operation  (unused for DELETE_ITEM)
    bool hadPrivate = false;    // private clues that belonged to the item
    PrivateDetail priv;
    string timestamp;
};

class UndoStack {
public:
    UndoStack();
    ~UndoStack();
    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;

    void push(const Operation& op);       // O(1): new node becomes top
    bool pop(Operation& out);             // O(1): removes the top, false when empty
    bool peek(Operation& out) const;      // top without removing
    bool isEmpty() const { return top_ == nullptr; }
    int size() const { return count_; }
    void clear();
    void display() const;                 // top (most recent) first
    static const char* typeName(OpType t);
    static string describe(const Operation& op);

private:
    struct Node { Operation data; Node* next; };
    Node* top_;
    int count_;
};

// ======================================================================================
// ItemLinkedList - authoritative singly linked list of items
// ======================================================================================

// ItemLinkedList.h - the AUTHORITATIVE store of all Item records (singly linked list, head + tail pointers).
// The BST and the heap only reference items stored here; nodes are never moved while an item is stored,
// so Item* pointers handed to the BST stay valid until the item is removed.

class ItemLinkedList {
public:
    struct Node {
        Item data;
        Node* next;
        explicit Node(const Item& d) : data(d), next(nullptr) {}
    };

    ItemLinkedList();
    ~ItemLinkedList();
    ItemLinkedList(const ItemLinkedList&) = delete;
    ItemLinkedList& operator=(const ItemLinkedList&) = delete;

    bool insertFront(const Item& it);   // O(1); false if the ID already exists
    bool insertEnd(const Item& it);     // O(1) thanks to the tail pointer (duplicate check is O(n))
    bool insert(const Item& it) { return insertEnd(it); }

    Item* find(int id, int* comparisons = nullptr);               // O(n) sequential search
    const Item* find(int id, int* comparisons = nullptr) const;
    Item* findByName(const string& name, int* comparisons = nullptr); // first exact (case-insensitive) name

    bool update(int id, const Item& newData);   // overwrites every field except the ID, in place
    bool remove(int id, Item* removed = nullptr); // unlinks and deletes the node; copies it out first

    int count() const { return count_; }
    bool isEmpty() const { return head_ == nullptr; }
    void clear();
    const Node* head() const { return head_; }
    Node* head() { return head_; }

    void display() const;                                 // iterative traversal
    void displayRecursive(bool trace = false) const;      // recursive traversal (base case: node == nullptr)
    int countRecursive(bool trace = false) const;         // recursive count

private:
    Node* head_;
    Node* tail_;
    int count_;
    static void displayRec(const Node* n, int depth, bool trace);
    static int countRec(const Node* n, int depth, bool trace);
};

// ======================================================================================
// ItemBST - binary search tree index (ID -> Item*)
// ======================================================================================

// ItemBST.h - Binary Search Tree INDEX: item ID -> Item* (pointer to the record in the linked list).
// Average search/insert O(log n); WORST CASE O(n) when IDs arrive in sorted order and the tree degenerates
// into a chain (an ordinary BST does not rebalance).

class ItemBST {
public:
    ItemBST();
    ~ItemBST();
    ItemBST(const ItemBST&) = delete;
    ItemBST& operator=(const ItemBST&) = delete;

    bool insert(int id, Item* ref);                     // false on duplicate ID
    Item* search(int id, int* comparisons = nullptr) const; // iterative; counts node comparisons
    bool remove(int id);                                // 0, 1 or 2 children handled
    int lastInsertDepth() const { return lastDepth_; }  // depth (root = 1) reached by the latest insert
    void rebalance();                                   // rebuild as a height-balanced tree (median-first), O(n)
    int size() const { return count_; }
    bool isEmpty() const { return root_ == nullptr; }
    int height() const;                                 // empty tree = 0, one node = 1
    void clear();

    // Recursive traversals (each fills `out` with IDs in visiting order)
    void inorder(SimpleVec<int>& out) const;            // Left, Node, Right  -> ascending IDs
    void preorder(SimpleVec<int>& out) const;           // Node, Left, Right
    void postorder(SimpleVec<int>& out) const;          // Left, Right, Node
    void traceInorder() const;                          // prints every recursive call, base case and return
    void displayTree() const;                           // sideways ASCII picture (root at left)
    bool isOrdered() const;                             // validity check: inorder strictly ascending
    const Item* refOf(int id) const { return search(id); }

private:
    struct Node {
        int id;
        Item* ref;
        Node* left;
        Node* right;
        Node(int i, Item* r) : id(i), ref(r), left(nullptr), right(nullptr) {}
    };
    Node* root_;
    int count_;
    int lastDepth_;

    static void collect(const Node* n, SimpleVec<int>& ids, SimpleVec<Item*>& refs);
    static Node* buildRange(const int* ids, Item* const* refs, int lo, int hi);
    static Node* removeRec(Node* n, int id, bool& removed);
    static void destroy(Node* n);
    static int heightRec(const Node* n);
    static void inorderRec(const Node* n, SimpleVec<int>& out);
    static void preorderRec(const Node* n, SimpleVec<int>& out);
    static void postorderRec(const Node* n, SimpleVec<int>& out);
    static void traceRec(const Node* n, int depth);
    static void sideways(const Node* n, int depth);
};

// ======================================================================================
// BinaryHeap<T> - manual binary heap (max or min)
// ======================================================================================

// Heap.h - manually implemented binary heap (array based). The priority rule is supplied by a comparator:
// HigherPriority(a, b) == true means a must be nearer the root than b.
//   Max Heap of "days unclaimed"  -> HigherPriority = a.days > b.days
//   Min Heap of "distance"        -> HigherPriority = a.dist < b.dist   (used by Dijkstra)
// T must provide: string describe() const.

template <typename T, typename HigherPriority>
class BinaryHeap {
public:
    BinaryHeap() : a_(nullptr), size_(0), cap_(0), trace_(false) {}
    BinaryHeap(const BinaryHeap& o) : a_(nullptr), size_(0), cap_(0), trace_(o.trace_), higher_(o.higher_) { copyFrom(o); }
    BinaryHeap& operator=(const BinaryHeap& o) {
        if (this != &o) { delete[] a_; a_ = nullptr; size_ = cap_ = 0; trace_ = o.trace_; copyFrom(o); }
        return *this;
    }
    ~BinaryHeap() { delete[] a_; }

    void setTrace(bool t) { trace_ = t; }
    int size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }
    void clear() { size_ = 0; }
    const T& at(int i) const { return a_[i]; }

    void insert(const T& v) {                    // O(log n): add at the end, then heapify UP
        if (size_ == cap_) grow();
        a_[size_] = v;
        if (trace_) cout << "    insert " << v.describe() << " at index " << size_ << "\n";
        heapifyUp(size_);
        ++size_;
    }
    bool peek(T& out) const {                    // O(1)
        if (size_ == 0) return false;
        out = a_[0];
        return true;
    }
    bool extract(T& out) {                       // O(log n): move last to root, then heapify DOWN
        if (size_ == 0) return false;
        out = a_[0];
        --size_;
        if (size_ > 0) {
            a_[0] = a_[size_];
            if (trace_) cout << "    extract " << out.describe() << ": move last element " << a_[0].describe() << " to the root\n";
            heapifyDown(0);
        }
        return true;
    }
    bool removeAt(int i) {                       // remove an arbitrary position (used when an item leaves the heap)
        if (i < 0 || i >= size_) return false;
        --size_;
        if (i == size_) return true;
        a_[i] = a_[size_];
        heapifyUp(i);                            // the moved element may need to go up ...
        heapifyDown(i);                          // ... or down (only one of the two does any work)
        return true;
    }
    bool replaceAt(int i, const T& v) {          // change a priority in place, then restore the heap property
        if (i < 0 || i >= size_) return false;
        a_[i] = v;
        heapifyUp(i);
        heapifyDown(i);
        return true;
    }
    void build(const T* arr, int n) {            // Floyd's bottom-up build: O(n)
        clear();
        if (n <= 0) return;
        if (cap_ < n) { delete[] a_; a_ = new T[n]; cap_ = n; }
        for (int i = 0; i < n; ++i) a_[i] = arr[i];
        size_ = n;
        for (int i = n / 2 - 1; i >= 0; --i) heapifyDown(i);
    }
    bool isValid() const {                       // parent must never have lower priority than a child
        for (int i = 1; i < size_; ++i) if (higher_(a_[i], a_[(i - 1) / 2])) return false;
        return true;
    }

private:
    T* a_;
    int size_;
    int cap_;
    bool trace_;
    HigherPriority higher_;

    void swapAt(int i, int j) { T t = a_[i]; a_[i] = a_[j]; a_[j] = t; }
    void heapifyUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (!higher_(a_[i], a_[p])) break;
            if (trace_) cout << "    heapify-up: swap " << a_[i].describe() << " (idx " << i << ") with parent " << a_[p].describe() << " (idx " << p << ")\n";
            swapAt(i, p);
            i = p;
        }
    }
    void heapifyDown(int i) {
        for (;;) {
            int l = 2 * i + 1, r = 2 * i + 2, best = i;
            int n = size_;
            if (l < n && higher_(a_[l], a_[best])) best = l;
            if (r < n && higher_(a_[r], a_[best])) best = r;
            if (best == i) break;
            if (trace_) cout << "    heapify-down: swap " << a_[i].describe() << " (idx " << i << ") with child " << a_[best].describe() << " (idx " << best << ")\n";
            swapAt(i, best);
            i = best;
        }
    }
    void grow() {
        int nc = cap_ == 0 ? 16 : cap_ * 2;
        T* nd = new T[nc];
        for (int i = 0; i < size_; ++i) nd[i] = a_[i];
        delete[] a_;
        a_ = nd;
        cap_ = nc;
    }
    void copyFrom(const BinaryHeap& o) {
        if (o.size_ == 0) return;
        cap_ = o.size_;
        a_ = new T[cap_];
        for (int i = 0; i < o.size_; ++i) a_[i] = o.a_[i];
        size_ = o.size_;
    }
};

// ======================================================================================
// PriorityHeap - max heap of days unclaimed
// ======================================================================================

// PriorityHeap.h - MAX HEAP that prioritises FOUND items by how many days they have gone unclaimed.
// Records hold only the item ID and a priority - the Item itself lives in the linked list (no duplicates).
// A Min Heap on "days until deadline" would use the same BinaryHeap with the opposite comparator.

struct HeapRecord {
    int itemId = 0;
    int days = 0;
    string describe() const { return "F" + to_string(itemId) + "(" + to_string(days) + "d)"; }
};

struct HigherDaysFirst {   // larger waiting time first; ties broken by the lower (older) ID
    bool operator()(const HeapRecord& a, const HeapRecord& b) const {
        if (a.days != b.days) return a.days > b.days;
        return a.itemId < b.itemId;
    }
};

class PriorityHeap {
public:
    void insert(int itemId, int days) { HeapRecord r; r.itemId = itemId; r.days = days; heap_.insert(r); }
    bool extractMax(HeapRecord& out) { return heap_.extract(out); }
    bool peekMax(HeapRecord& out) const { return heap_.peek(out); }
    int findIndex(int itemId) const;                    // O(n) linear scan
    bool contains(int itemId) const { return findIndex(itemId) >= 0; }
    bool remove(int itemId);                            // remove by ID
    bool updatePriority(int itemId, int days);          // change days, re-heapify
    void rebuild(const HeapRecord* recs, int n) { heap_.build(recs, n); }  // O(n)
    int size() const { return heap_.size(); }
    bool isEmpty() const { return heap_.isEmpty(); }
    void clear() { heap_.clear(); }
    bool isValid() const { return heap_.isValid(); }
    void setTrace(bool t) { heap_.setTrace(t); }
    const HeapRecord& at(int i) const { return heap_.at(i); }
    void display() const;                               // array view + level view
private:
    BinaryHeap<HeapRecord, HigherDaysFirst> heap_;
};

// ======================================================================================
// Sorting - bubble, selection and merge sort
// ======================================================================================

// Sorting.h - Bubble, Selection and Merge sort (templates so they work on ints, Item*, MatchResult ...).
// `less(a, b)` is the ordering rule. Every algorithm counts comparisons and swaps/moves and measures time.

struct SortStats {
    long comparisons = 0;
    long swaps = 0;        // bubble/selection: element swaps. merge: element moves (writes into the buffer/array)
    double micros = 0.0;
};

namespace sorting_detail {
inline double elapsedMicros(clock_t start) {
    return static_cast<double>(clock() - start) * 1000000.0 / CLOCKS_PER_SEC;   // CPU clock, basic <ctime>
}

template <typename T, typename Less>
void mergeRec(T* a, T* tmp, int lo, int hi, Less less, SortStats& st) {
    if (hi - lo < 2) return;                        // BASE CASE: 0 or 1 element is already sorted
    int mid = lo + (hi - lo) / 2;
    mergeRec(a, tmp, lo, mid, less, st);           // RECURSIVE CASE: sort left half
    mergeRec(a, tmp, mid, hi, less, st);           //                 sort right half
    int i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {                     // merge two sorted halves
        ++st.comparisons;
        if (less(a[j], a[i])) tmp[k++] = a[j++];    // strict: equal elements keep their order (stable)
        else tmp[k++] = a[i++];
        ++st.swaps;
    }
    while (i < mid) { tmp[k++] = a[i++]; ++st.swaps; }
    while (j < hi) { tmp[k++] = a[j++]; ++st.swaps; }
    for (int x = lo; x < hi; ++x) { a[x] = tmp[x]; ++st.swaps; }
}
} // namespace sorting_detail

// O(n^2) comparisons; O(n^2) swaps worst case; stops early when a full pass makes no swap (best case O(n)).
template <typename T, typename Less>
void bubbleSort(T* a, int n, Less less, SortStats& st) {
    clock_t t0 = clock();
    st = SortStats();
    for (int pass = 0; pass < n - 1; ++pass) {
        bool swapped = false;
        for (int i = 0; i < n - 1 - pass; ++i) {
            ++st.comparisons;
            if (less(a[i + 1], a[i])) { T t = a[i]; a[i] = a[i + 1]; a[i + 1] = t; ++st.swaps; swapped = true; }
        }
        if (!swapped) break;
    }
    st.micros = sorting_detail::elapsedMicros(t0);
}

// Always n(n-1)/2 comparisons but at most n-1 swaps (good when writes are expensive). Not stable.
template <typename T, typename Less>
void selectionSort(T* a, int n, Less less, SortStats& st) {
    clock_t t0 = clock();
    st = SortStats();
    for (int i = 0; i < n - 1; ++i) {
        int m = i;
        for (int j = i + 1; j < n; ++j) { ++st.comparisons; if (less(a[j], a[m])) m = j; }
        if (m != i) { T t = a[i]; a[i] = a[m]; a[m] = t; ++st.swaps; }
    }
    st.micros = sorting_detail::elapsedMicros(t0);
}

// O(n log n) in every case, stable, needs O(n) extra memory for the temporary buffer.
template <typename T, typename Less>
void mergeSort(T* a, int n, Less less, SortStats& st) {
    clock_t t0 = clock();
    st = SortStats();
    if (n > 1) {
        T* tmp = new T[n];
        sorting_detail::mergeRec(a, tmp, 0, n, less, st);
        delete[] tmp;
    }
    st.micros = sorting_detail::elapsedMicros(t0);
}

// ======================================================================================
// Search - linear and binary search
// ======================================================================================

// Search.h - Linear Search and Binary Search with comparison counting.

struct Item;

namespace Search {
// O(n): works on unsorted data. Returns index or -1.
int linearSearchInt(const int* a, int n, int key, long& comparisons);
// O(log n): REQUIRES ascending sorted data (each comparison discards half of the remaining range).
int binarySearchInt(const int* a, int n, int key, long& comparisons, bool trace = false);
bool isSortedAscending(const int* a, int n);
// Linear search of an unsorted Item* array by (case-insensitive) exact name.
int linearSearchByName(Item* const* arr, int n, const string& name, long& comparisons);
}

// ======================================================================================
// Benchmark - efficiency comparison
// ======================================================================================

// Benchmark.h - efficiency benchmarking of searching and sorting on identical generated datasets.

namespace Benchmark {
// Runs 100 / 500 / 1000 / 5000 record datasets and prints comparison/swap/time tables plus Big-O notes.
void runAll(ostream& out);
// Individual pieces (used by the Algorithm Lab menu and by tests).
void runSearchBenchmark(ostream& out, int n);
void runSortBenchmark(ostream& out, int n);
// Deterministic Fisher-Yates shuffle (same seed -> same order) for building unsorted demo data.
void shuffleInts(int* a, int n, unsigned seed);
}

#endif
