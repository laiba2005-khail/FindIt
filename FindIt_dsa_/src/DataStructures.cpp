// DataStructures.cpp - FILE 1 of 4: implementation of the core data structures and algorithms.
#define _CRT_SECURE_NO_WARNINGS
#include <cctype>
#include <ctime>
#include <iostream>
#include "DataStructures.h"
using namespace std;

// ======================================================================================
// util - implementation
// ======================================================================================

namespace util {

string trim(const string& s) {
    size_t b = 0, e = s.size();
    while (b < e && isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

string toLower(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.size(); ++i) r[i] = static_cast<char>(tolower(static_cast<unsigned char>(r[i])));
    return r;
}

string toUpper(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.size(); ++i) r[i] = static_cast<char>(toupper(static_cast<unsigned char>(r[i])));
    return r;
}

bool equalsIgnoreCase(const string& a, const string& b) { return toLower(a) == toLower(b); }

bool containsIgnoreCase(const string& hay, const string& needle) {
    return toLower(hay).find(toLower(needle)) != string::npos;
}

bool parseInt(const string& str, int& out) {
    string s = trim(str);
    if (s.empty() || s.size() > 9) return false;
    size_t i = 0;
    bool neg = false;
    if (s[0] == '-') { neg = true; i = 1; if (s.size() == 1) return false; }
    long v = 0;
    for (; i < s.size(); ++i) {
        if (!isdigit(static_cast<unsigned char>(s[i]))) return false;
        v = v * 10 + (s[i] - '0');
    }
    out = static_cast<int>(neg ? -v : v);
    return true;
}

string padRight(const string& s, size_t width) {
    if (s.size() > width) return (width > 2) ? s.substr(0, width - 2) + ".." : s.substr(0, width);
    return s + string(width - s.size(), ' ');
}

string repeat(char c, int n) { return string(n > 0 ? n : 0, c); }

string escapeField(const string& s) {
    string r;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (c == '\\') r += "\\\\";
        else if (c == '|') r += "\\p";
        else if (c == '\n') r += "\\n";
        else if (c == '\r') { /* drop */ }
        else r += c;
    }
    return r;
}

SimpleVec<string> splitRecord(const string& line) {
    SimpleVec<string> out;
    string cur;
    for (size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '\\' && i + 1 < line.size()) {
            char n = line[i + 1];
            if (n == 'p') cur += '|';
            else if (n == 'n') cur += '\n';
            else if (n == '\\') cur += '\\';
            else { cur += c; cur += n; }
            ++i;
        } else if (c == '|') {
            out.push_back(cur);
            cur.clear();
        } else if (c != '\r') {
            cur += c;
        }
    }
    out.push_back(cur);
    return out;
}

string joinRecord(const SimpleVec<string>& f) {
    string r;
    for (int i = 0; i < f.size(); ++i) {
        if (i) r += '|';
        r += escapeField(f[i]);
    }
    return r;
}

SimpleVec<string> tokenize(const string& s) {
    SimpleVec<string> out;
    string cur;
    for (size_t i = 0; i <= s.size(); ++i) {
        if (i < s.size() && isalnum(static_cast<unsigned char>(s[i]))) {
            cur += static_cast<char>(tolower(static_cast<unsigned char>(s[i])));
        } else if (!cur.empty()) {
            out.push_back(cur);
            cur.clear();
        }
    }
    return out;
}

} // namespace util

// ======================================================================================
// Date - implementation
// ======================================================================================

namespace {
string g_today;

bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

int daysInMonth(int y, int m) {
    static const int dm[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (m == 2 && isLeap(y)) ? 29 : dm[m - 1];
}

// Howard Hinnant's days-from-civil algorithm.
long daysFromCivil(int y, int m, int d) {
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

tm localTm(time_t t) {
    tm out = tm();
    tm* p = localtime(&t);          // plain localtime works on every compiler (old MinGW has no localtime_s)
    if (p) out = *p;
    return out;
}
} // namespace

namespace Date {

bool parse(const string& s, int& y, int& m, int& d) {
    if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
    for (int i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!isdigit(static_cast<unsigned char>(s[i]))) return false;
    }
    y = stoi(s.substr(0, 4));
    m = stoi(s.substr(5, 2));
    d = stoi(s.substr(8, 2));
    if (y < 1900 || y > 2200 || m < 1 || m > 12 || d < 1 || d > daysInMonth(y, m)) return false;
    return true;
}

bool isValid(const string& s) { int y, m, d; return parse(s, y, m, d); }

long toDayNumber(const string& s) {
    int y, m, d;
    if (!parse(s, y, m, d)) return 0;
    return daysFromCivil(y, m, d);
}

long daysBetween(const string& from, const string& to) { return toDayNumber(to) - toDayNumber(from); }

string systemDate() {
    tm t = localTm(time(nullptr));
    char buf[16];
    strftime(buf, sizeof buf, "%Y-%m-%d", &t);
    return buf;
}

string timestamp() {
    tm t = localTm(time(nullptr));
    char buf[24];
    strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &t);
    return buf;
}

string today() { return g_today.empty() ? systemDate() : g_today; }

bool setToday(const string& s) {
    if (!isValid(s)) return false;
    g_today = s;
    return true;
}

void clearToday() { g_today.clear(); }

} // namespace Date

// ======================================================================================
// Item and ItemRules - implementation
// ======================================================================================

bool Item::sameContent(const Item& o) const {
    return id == o.id && reportType == o.reportType && name == o.name && category == o.category &&
           colour == o.colour && description == o.description && location == o.location &&
           date == o.date && status == o.status && reporter == o.reporter;
}

namespace ItemRules {

const char* const CATEGORIES[] = {"Personal Belongings", "Electronics", "Documents & Cards",
                                  "Clothing & Accessories", "Books & Stationery", "Keys", "Bags", "Other"};
const int CATEGORY_COUNT = 8;

string canonicalCategory(const string& input) {
    for (int i = 0; i < CATEGORY_COUNT; ++i)
        if (util::equalsIgnoreCase(util::trim(input), CATEGORIES[i])) return CATEGORIES[i];
    return "";
}

bool isValidStatusFor(const string& type, const string& s) {
    if (type == "LOST") return s == Status::LOST || s == Status::MATCH_FOUND || s == Status::RECOVERED || s == Status::CLOSED;
    if (type == "FOUND") return s == Status::FOUND || s == Status::CLAIM_PENDING || s == Status::IN_CUSTODY ||
                                s == Status::RETURNED || s == Status::UNCLAIMED;
    return false;
}

static bool isOpenFoundState(const string& s) {
    return s == Status::FOUND || s == Status::IN_CUSTODY || s == Status::UNCLAIMED;
}

bool canTransition(const string& type, const string& from, const string& to, bool manual) {
    if (from == to || !isValidStatusFor(type, from) || !isValidStatusFor(type, to)) return false;
    if (type == "LOST") {
        if (to == Status::CLOSED) return from == Status::LOST || from == Status::MATCH_FOUND;
        if (manual) return false;
        if (from == Status::LOST && to == Status::MATCH_FOUND) return true;
        if (from == Status::MATCH_FOUND && (to == Status::LOST || to == Status::RECOVERED)) return true;
        return false;
    }
    // FOUND reports
    if (isOpenFoundState(from) && isOpenFoundState(to)) return true;   // FOUND <-> IN_CUSTODY <-> UNCLAIMED
    if (manual) return false;
    if (isOpenFoundState(from) && to == Status::CLAIM_PENDING) return true;
    if (from == Status::CLAIM_PENDING && (to == Status::FOUND || to == Status::RETURNED)) return true;
    return false;
}

bool isOpenLost(const string& s) { return s == Status::LOST || s == Status::MATCH_FOUND; }
bool isOpenFound(const string& s) { return isOpenFoundState(s) || s == Status::CLAIM_PENDING; }
bool isUnclaimedEligible(const string& s) { return isOpenFoundState(s); }
bool isTerminal(const Item& it) {
    return it.status == Status::RETURNED || it.status == Status::RECOVERED || it.status == Status::CLOSED;
}

int parseItemRef(const string& text, char* typeLetter) {
    string s = util::trim(text);
    if (s.empty()) return 0;
    char letter = 0;
    if (isalpha(static_cast<unsigned char>(s[0]))) {
        letter = static_cast<char>(toupper(static_cast<unsigned char>(s[0])));
        if (letter != 'L' && letter != 'F') return 0;
        s = s.substr(1);
    }
    int v;
    if (!util::parseInt(s, v) || v <= 0) return 0;
    if (typeLetter) *typeLetter = letter;
    return v;
}

bool validateItem(const Item& it, string& err) {
    if (it.reportType != "LOST" && it.reportType != "FOUND") { err = "Report type must be LOST or FOUND."; return false; }
    if (it.id <= 0) { err = "Item ID must be a positive number."; return false; }
    if (util::trim(it.name).empty()) { err = "Item name is required."; return false; }
    if (it.name.size() > 60) { err = "Item name is too long (max 60 characters)."; return false; }
    if (canonicalCategory(it.category).empty()) { err = "Unknown category '" + it.category + "'."; return false; }
    if (util::trim(it.colour).empty()) { err = "Colour is required."; return false; }
    if (util::trim(it.description).empty()) { err = "Description is required."; return false; }
    if (it.description.size() > 200) { err = "Description is too long (max 200 characters)."; return false; }
    if (util::trim(it.location).empty()) { err = "Location is required."; return false; }
    if (!Date::isValid(it.date)) { err = "Date must be a valid date in YYYY-MM-DD format."; return false; }
    if (util::trim(it.reporter).empty()) { err = "Reporter name is required."; return false; }
    if (!isValidStatusFor(it.reportType, it.status)) { err = "Status '" + it.status + "' is not valid for a " + it.reportType + " report."; return false; }
    return true;
}

} // namespace ItemRules

void printItemHeader() {
    cout << util::padRight("ID", 7) << util::padRight("Name", 22) << util::padRight("Category", 24)
              << util::padRight("Colour", 11) << util::padRight("Location", 19) << util::padRight("Date", 12) << "Status\n"
              << util::repeat('-', 106) << "\n";
}

void printItemRow(const Item& it) {
    cout << util::padRight(it.displayId(), 7) << util::padRight(it.name, 22) << util::padRight(it.category, 24)
              << util::padRight(it.colour, 11) << util::padRight(it.location, 19) << util::padRight(it.date, 12)
              << it.status << "\n";
}

void printItemDetails(const Item& it) {
    cout << "  ID          : " << it.displayId() << "\n"
              << "  Type        : " << it.reportType << "\n"
              << "  Item        : " << it.name << "\n"
              << "  Category    : " << it.category << "\n"
              << "  Colour      : " << it.colour << "\n"
              << "  Description : " << it.description << "\n"
              << "  Location    : " << it.location << "\n"
              << "  Date        : " << it.date << "\n"
              << "  Status      : " << it.status << "\n"
              << "  Reported by : " << it.reporter << "\n";
}

// ======================================================================================
// ClaimQueue - implementation
// ======================================================================================

static void printClaimLine(const Claim& c, int pos) {
    cout << util::padRight(to_string(pos), 5) << util::padRight("C" + to_string(c.claimId), 7)
              << util::padRight("F" + to_string(c.foundItemId), 7)
              << util::padRight(c.lostItemId ? "L" + to_string(c.lostItemId) : "-", 7)
              << util::padRight(c.claimant, 20) << util::padRight(c.submittedDate, 12) << c.status << "\n";
}

void ClaimQueue::displayAll() const {
    if (isEmpty()) { cout << "  (no pending claims)\n"; return; }
    cout << util::padRight("Pos", 5) << util::padRight("Claim", 7) << util::padRight("Found", 7)
              << util::padRight("Lost", 7) << util::padRight("Claimant", 20) << util::padRight("Submitted", 12) << "Status\n"
              << util::repeat('-', 70) << "\n";
    int pos = 1;
    for (const Node* n = frontNode(); n; n = n->next) printClaimLine(n->data, pos++);
}

void ClaimQueue::displayFront() const {
    Claim c;
    if (!front(c)) { cout << "  (queue is empty - nothing at the front)\n"; return; }
    printClaimLine(c, 1);
}

int ClaimQueue::countForFoundItem(int foundId) const {
    int k = 0;
    for (const Node* n = frontNode(); n; n = n->next) if (n->data.foundItemId == foundId) ++k;
    return k;
}

int ClaimQueue::countForLostItem(int lostId) const {
    int k = 0;
    for (const Node* n = frontNode(); n; n = n->next) if (n->data.lostItemId == lostId) ++k;
    return k;
}

bool ClaimQueue::containsClaimant(int foundId, const string& claimant) const {
    for (const Node* n = frontNode(); n; n = n->next)
        if (n->data.foundItemId == foundId && util::equalsIgnoreCase(n->data.claimant, claimant)) return true;
    return false;
}

bool ClaimQueue::findById(int claimId, Claim& out) const {
    for (const Node* n = frontNode(); n; n = n->next)
        if (n->data.claimId == claimId) { out = n->data; return true; }
    return false;
}

int ClaimQueue::positionOf(int claimId) const {
    int pos = 1;
    for (const Node* n = frontNode(); n; n = n->next, ++pos) if (n->data.claimId == claimId) return pos;
    return 0;
}

// ======================================================================================
// UndoStack - implementation
// ======================================================================================

UndoStack::UndoStack() : top_(nullptr), count_(0) {}
UndoStack::~UndoStack() { clear(); }

void UndoStack::push(const Operation& op) {
    Node* n = new Node{op, top_};   // new node points at the old top
    top_ = n;                       // and becomes the new top
    ++count_;
}

bool UndoStack::pop(Operation& out) {
    if (!top_) return false;
    Node* old = top_;
    out = old->data;
    top_ = old->next;
    delete old;
    --count_;
    return true;
}

bool UndoStack::peek(Operation& out) const {
    if (!top_) return false;
    out = top_->data;
    return true;
}

void UndoStack::clear() {
    while (top_) { Node* n = top_; top_ = n->next; delete n; }
    count_ = 0;
}

const char* UndoStack::typeName(OpType t) {
    switch (t) {
        case OpType::ADD_ITEM: return "ADD_ITEM";
        case OpType::UPDATE_STATUS: return "UPDATE_STATUS";
        case OpType::EDIT_ITEM: return "EDIT_ITEM";
        case OpType::DELETE_ITEM: return "DELETE_ITEM";
    }
    return "?";
}

string UndoStack::describe(const Operation& op) {
    switch (op.type) {
        case OpType::ADD_ITEM: return "Added " + op.after.displayId() + " (" + op.after.name + ")";
        case OpType::UPDATE_STATUS:
            return "Status of " + op.after.displayId() + ": " + op.before.status + " -> " + op.after.status;
        case OpType::EDIT_ITEM: return "Edited details of " + op.after.displayId() + " (" + op.before.name + ")";
        case OpType::DELETE_ITEM: return "Deleted " + op.before.displayId() + " (" + op.before.name + ")";
    }
    return "";
}

void UndoStack::display() const {
    if (!top_) { cout << "  (undo stack is empty)\n"; return; }
    int depth = 1;
    for (const Node* n = top_; n; n = n->next, ++depth)
        cout << "  " << (depth == 1 ? "TOP> " : "     ") << depth << ". [" << n->data.timestamp << "] "
                  << describe(n->data) << "\n";
}

// ======================================================================================
// ItemLinkedList - implementation
// ======================================================================================

ItemLinkedList::ItemLinkedList() : head_(nullptr), tail_(nullptr), count_(0) {}
ItemLinkedList::~ItemLinkedList() { clear(); }

void ItemLinkedList::clear() {
    while (head_) { Node* n = head_; head_ = n->next; delete n; }
    tail_ = nullptr;
    count_ = 0;
}

bool ItemLinkedList::insertFront(const Item& it) {
    if (find(it.id)) return false;               // duplicate ID prevention
    Node* n = new Node(it);
    n->next = head_;                             // 1. new node points at the old head
    head_ = n;                                   // 2. head now points at the new node
    if (!tail_) tail_ = n;                       // first element is also the tail
    ++count_;
    return true;
}

bool ItemLinkedList::insertEnd(const Item& it) {
    if (find(it.id)) return false;
    Node* n = new Node(it);
    if (tail_) tail_->next = n; else head_ = n;  // empty list: new node is the head
    tail_ = n;
    ++count_;
    return true;
}

Item* ItemLinkedList::find(int id, int* comparisons) {
    int c = 0;
    for (Node* n = head_; n; n = n->next) {
        ++c;
        if (n->data.id == id) { if (comparisons) *comparisons = c; return &n->data; }
    }
    if (comparisons) *comparisons = c;
    return nullptr;
}

const Item* ItemLinkedList::find(int id, int* comparisons) const {
    return const_cast<ItemLinkedList*>(this)->find(id, comparisons);
}

Item* ItemLinkedList::findByName(const string& name, int* comparisons) {
    int c = 0;
    for (Node* n = head_; n; n = n->next) {
        ++c;
        if (util::equalsIgnoreCase(n->data.name, name)) { if (comparisons) *comparisons = c; return &n->data; }
    }
    if (comparisons) *comparisons = c;
    return nullptr;
}

bool ItemLinkedList::update(int id, const Item& newData) {
    Item* it = find(id);
    if (!it) return false;
    *it = newData;
    it->id = id;                                 // the ID is the key and can never change
    return true;
}

bool ItemLinkedList::remove(int id, Item* removed) {
    Node* prev = nullptr;
    Node* cur = head_;
    while (cur && cur->data.id != id) { prev = cur; cur = cur->next; }
    if (!cur) return false;                      // empty list or ID not present
    if (removed) *removed = cur->data;
    if (!prev) head_ = cur->next;                // deleting the head
    else prev->next = cur->next;                 // bypass the node
    if (cur == tail_) tail_ = prev;              // deleting the tail: move tail back
    delete cur;
    --count_;
    return true;
}

void ItemLinkedList::display() const {
    if (isEmpty()) { cout << "  (no records)\n"; return; }
    printItemHeader();
    for (const Node* n = head_; n; n = n->next) printItemRow(n->data);
}

void ItemLinkedList::displayRec(const Node* n, int depth, bool trace) {
    string pad = util::repeat(' ', depth * 2);
    if (!n) {                                    // BASE CASE
        if (trace) cout << pad << "displayRec(nullptr) -> BASE CASE, return\n";
        return;
    }
    if (trace) cout << pad << "displayRec(" << n->data.displayId() << ") -> print, then recurse on next\n";
    printItemRow(n->data);
    displayRec(n->next, depth + 1, trace);       // RECURSIVE CASE
    if (trace) cout << pad << "return from displayRec(" << n->data.displayId() << ")\n";
}

void ItemLinkedList::displayRecursive(bool trace) const {
    if (isEmpty()) { cout << "  (no records)\n"; return; }
    if (!trace) printItemHeader();
    displayRec(head_, 0, trace);
}

int ItemLinkedList::countRec(const Node* n, int depth, bool trace) {
    if (!n) {
        if (trace) cout << util::repeat(' ', depth * 2) << "countRec(nullptr) = 0   (base case)\n";
        return 0;
    }
    int rest = countRec(n->next, depth + 1, trace);
    if (trace) cout << util::repeat(' ', depth * 2) << "countRec(" << n->data.displayId() << ") = 1 + " << rest << "\n";
    return 1 + rest;
}

int ItemLinkedList::countRecursive(bool trace) const { return countRec(head_, 0, trace); }

// ======================================================================================
// ItemBST - implementation
// ======================================================================================

ItemBST::ItemBST() : root_(nullptr), count_(0), lastDepth_(0) {}
ItemBST::~ItemBST() { clear(); }

void ItemBST::destroy(Node* n) {            // postorder deletion: children first, then the node
    if (!n) return;
    destroy(n->left);
    destroy(n->right);
    delete n;
}

void ItemBST::clear() { destroy(root_); root_ = nullptr; count_ = 0; }

// Iterative insert: walk down comparing, attach the new leaf where the walk falls off the tree.
bool ItemBST::insert(int id, Item* ref) {
    Node** link = &root_;
    int depth = 1;
    while (*link) {
        if (id == (*link)->id) return false;               // duplicate ID
        link = (id < (*link)->id) ? &(*link)->left : &(*link)->right;
        ++depth;
    }
    *link = new Node(id, ref);
    ++count_;
    lastDepth_ = depth;
    return true;
}

void ItemBST::collect(const Node* n, SimpleVec<int>& ids, SimpleVec<Item*>& refs) {
    if (!n) return;
    collect(n->left, ids, refs);
    ids.push_back(n->id);
    refs.push_back(n->ref);
    collect(n->right, ids, refs);
}

ItemBST::Node* ItemBST::buildRange(const int* ids, Item* const* refs, int lo, int hi) {
    if (lo >= hi) return nullptr;                           // base case: empty range
    int mid = lo + (hi - lo) / 2;                           // the median becomes the subtree root
    Node* n = new Node(ids[mid], refs[mid]);
    n->left = buildRange(ids, refs, lo, mid);
    n->right = buildRange(ids, refs, mid + 1, hi);
    return n;
}

// Sequential IDs would turn a plain BST into a chain, so the service calls this when an insert goes too deep.
void ItemBST::rebalance() {
    SimpleVec<int> ids;
    SimpleVec<Item*> refs;
    collect(root_, ids, refs);                              // inorder = already sorted
    destroy(root_);
    root_ = buildRange(ids.data(), refs.data(), 0, ids.size());
    lastDepth_ = height();
}

Item* ItemBST::search(int id, int* comparisons) const {
    int c = 0;
    const Node* n = root_;
    while (n) {
        ++c;
        if (id == n->id) { if (comparisons) *comparisons = c; return n->ref; }
        n = (id < n->id) ? n->left : n->right;     // discard half of the remaining (balanced) tree
    }
    if (comparisons) *comparisons = c;
    return nullptr;
}

ItemBST::Node* ItemBST::removeRec(Node* n, int id, bool& removed) {
    if (!n) return nullptr;
    if (id < n->id) n->left = removeRec(n->left, id, removed);
    else if (id > n->id) n->right = removeRec(n->right, id, removed);
    else {
        removed = true;
        if (!n->left) { Node* r = n->right; delete n; return r; }   // 0 or 1 child (right)
        if (!n->right) { Node* l = n->left; delete n; return l; }   // 1 child (left)
        Node* s = n->right;                                           // 2 children: inorder successor
        while (s->left) s = s->left;
        n->id = s->id;
        n->ref = s->ref;
        bool dummy = false;
        n->right = removeRec(n->right, s->id, dummy);                 // delete the successor node
    }
    return n;
}

bool ItemBST::remove(int id) {
    bool removed = false;
    root_ = removeRec(root_, id, removed);
    if (removed) --count_;
    return removed;
}

int ItemBST::heightRec(const Node* n) {
    if (!n) return 0;
    int l = heightRec(n->left), r = heightRec(n->right);
    return 1 + (l > r ? l : r);
}
int ItemBST::height() const { return heightRec(root_); }

void ItemBST::inorderRec(const Node* n, SimpleVec<int>& out) {
    if (!n) return;                      // BASE CASE
    inorderRec(n->left, out);
    out.push_back(n->id);
    inorderRec(n->right, out);
}
void ItemBST::preorderRec(const Node* n, SimpleVec<int>& out) {
    if (!n) return;
    out.push_back(n->id);
    preorderRec(n->left, out);
    preorderRec(n->right, out);
}
void ItemBST::postorderRec(const Node* n, SimpleVec<int>& out) {
    if (!n) return;
    postorderRec(n->left, out);
    postorderRec(n->right, out);
    out.push_back(n->id);
}
void ItemBST::inorder(SimpleVec<int>& out) const { inorderRec(root_, out); }
void ItemBST::preorder(SimpleVec<int>& out) const { preorderRec(root_, out); }
void ItemBST::postorder(SimpleVec<int>& out) const { postorderRec(root_, out); }

void ItemBST::traceRec(const Node* n, int depth) {
    string pad = util::repeat(' ', depth * 2);
    if (!n) { cout << pad << "inorder(null) -> BASE CASE, return\n"; return; }
    cout << pad << "inorder(" << n->id << ") -> call LEFT\n";
    traceRec(n->left, depth + 1);
    cout << pad << "VISIT " << (n->ref ? n->ref->displayId() : to_string(n->id)) << "\n";
    cout << pad << "inorder(" << n->id << ") -> call RIGHT\n";
    traceRec(n->right, depth + 1);
    cout << pad << "return from inorder(" << n->id << ")\n";
}
void ItemBST::traceInorder() const {
    if (!root_) { cout << "  (tree is empty: inorder(null) -> base case immediately)\n"; return; }
    traceRec(root_, 0);
}

void ItemBST::sideways(const Node* n, int depth) {
    if (!n) return;
    sideways(n->right, depth + 1);
    cout << util::repeat(' ', depth * 7) << (n->ref ? n->ref->displayId() : to_string(n->id)) << "\n";
    sideways(n->left, depth + 1);
}
void ItemBST::displayTree() const {
    if (!root_) { cout << "  (empty tree)\n"; return; }
    cout << "  (right subtrees are printed above their parent; root is at the left edge)\n";
    sideways(root_, 0);
}

bool ItemBST::isOrdered() const {
    SimpleVec<int> v;
    inorder(v);
    for (int i = 1; i < v.size(); ++i) if (v[i - 1] >= v[i]) return false;
    return true;
}

// ======================================================================================
// PriorityHeap - implementation
// ======================================================================================

int PriorityHeap::findIndex(int itemId) const {
    for (int i = 0; i < heap_.size(); ++i) if (heap_.at(i).itemId == itemId) return i;
    return -1;
}

bool PriorityHeap::remove(int itemId) {
    int i = findIndex(itemId);
    return i >= 0 && heap_.removeAt(i);
}

bool PriorityHeap::updatePriority(int itemId, int days) {
    int i = findIndex(itemId);
    if (i < 0) return false;
    HeapRecord r = heap_.at(i);
    r.days = days;
    return heap_.replaceAt(i, r);
}

void PriorityHeap::display() const {
    if (heap_.isEmpty()) { cout << "  (heap is empty)\n"; return; }
    cout << "  Array view : [";
    for (int i = 0; i < heap_.size(); ++i) cout << (i ? ", " : "") << heap_.at(i).describe();
    cout << "]\n  Level view :\n";
    int level = 0, start = 0;
    while (start < heap_.size()) {
        int end = start + (1 << level);
        if (end > heap_.size()) end = heap_.size();
        cout << "    level " << level << ": ";
        for (int i = start; i < end; ++i) cout << heap_.at(i).describe() << "  ";
        cout << "\n";
        start = end;
        ++level;
    }
    cout << "  (index i has children 2i+1 and 2i+2; the root holds the longest-waiting item)\n";
}

// ======================================================================================
// Search - implementation
// ======================================================================================

namespace Search {

int linearSearchInt(const int* a, int n, int key, long& comparisons) {
    comparisons = 0;
    for (int i = 0; i < n; ++i) {
        ++comparisons;
        if (a[i] == key) return i;
    }
    return -1;
}

int binarySearchInt(const int* a, int n, int key, long& comparisons, bool trace) {
    comparisons = 0;
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;               // avoids overflow of (lo + hi)
        ++comparisons;
        if (trace) cout << "    range [" << lo << ".." << hi << "], mid=" << mid << " holds " << a[mid]
                             << (a[mid] == key ? "  -> FOUND\n" : (key < a[mid] ? "  -> key is smaller, go LEFT\n" : "  -> key is larger, go RIGHT\n"));
        if (a[mid] == key) return mid;
        if (key < a[mid]) hi = mid - 1; else lo = mid + 1;
    }
    return -1;
}

bool isSortedAscending(const int* a, int n) {
    for (int i = 1; i < n; ++i) if (a[i - 1] > a[i]) return false;
    return true;
}

int linearSearchByName(Item* const* arr, int n, const string& name, long& comparisons) {
    comparisons = 0;
    for (int i = 0; i < n; ++i) {
        ++comparisons;
        if (util::equalsIgnoreCase(arr[i]->name, name)) return i;
    }
    return -1;
}

} // namespace Search

// ======================================================================================
// Benchmark - implementation
// ======================================================================================

namespace {
struct IntLess { bool operator()(int a, int b) const { return a < b; } };

// Deterministic pseudo-random generator so every run (and every algorithm) uses the same data.
unsigned nextRand(unsigned& s) { s = s * 1664525u + 1013904223u; return s >> 8; }

// n distinct IDs in random order: shuffle 1000..1000+n-1 (Fisher-Yates).
int* makeDataset(int n, unsigned seed) {
    int* a = new int[n];
    for (int i = 0; i < n; ++i) a[i] = 1000 + i;
    unsigned s = seed;
    for (int i = n - 1; i > 0; --i) {
        int j = static_cast<int>(nextRand(s) % static_cast<unsigned>(i + 1));
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
    return a;
}
}

namespace Benchmark {

// one decimal place without <iomanip>
static string fmt1(double v) {
    long t = static_cast<long>(v * 10.0 + 0.5);
    return to_string(t / 10) + "." + to_string(t % 10);
}

void shuffleInts(int* a, int n, unsigned seed) {
    unsigned s = seed;
    for (int i = n - 1; i > 0; --i) {
        int j = static_cast<int>(nextRand(s) % static_cast<unsigned>(i + 1));
        int t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

void runSearchBenchmark(ostream& out, int n) {
    int* data = makeDataset(n, 12345u);
    int* sorted = new int[n];
    for (int i = 0; i < n; ++i) sorted[i] = data[i];
    SortStats ss;
    mergeSort(sorted, n, IntLess(), ss);          // Binary Search needs sorted data
    const int lookups = 200;
    long linTotal = 0, binTotal = 0, linWorst = 0, binWorst = 0;
    unsigned s = 777u;
    for (int k = 0; k < lookups; ++k) {
        int key = (k % 4 == 3) ? 999999 : data[nextRand(s) % static_cast<unsigned>(n)];  // 25% misses
        long c1, c2;
        Search::linearSearchInt(data, n, key, c1);
        Search::binarySearchInt(sorted, n, key, c2);
        linTotal += c1; binTotal += c2;
        if (c1 > linWorst) linWorst = c1;
        if (c2 > binWorst) binWorst = c2;
    }
    out << util::padRight(to_string(n), 8) << util::padRight(fmt1(static_cast<double>(linTotal) / lookups), 18)
        << util::padRight(to_string(linWorst), 12) << util::padRight(fmt1(static_cast<double>(binTotal) / lookups), 18)
        << util::padRight(to_string(binWorst), 12) << "(one-off merge sort to prepare: " << ss.comparisons << " comparisons)\n";
    delete[] data;
    delete[] sorted;
}

void runSortBenchmark(ostream& out, int n) {
    int* base = makeDataset(n, 424242u);
    int* a = new int[n];
    SortStats st[3];
    for (int alg = 0; alg < 3; ++alg) {
        for (int i = 0; i < n; ++i) a[i] = base[i];        // identical input for every algorithm
        if (alg == 0) bubbleSort(a, n, IntLess(), st[0]);
        else if (alg == 1) selectionSort(a, n, IntLess(), st[1]);
        else mergeSort(a, n, IntLess(), st[2]);
        if (!Search::isSortedAscending(a, n)) out << "  !! sort " << alg << " produced unsorted output\n";
    }
    const char* names[3] = {"Bubble Sort", "Selection Sort", "Merge Sort"};
    for (int alg = 0; alg < 3; ++alg)
        out << util::padRight(to_string(n), 8) << util::padRight(names[alg], 18) << util::padRight(to_string(st[alg].comparisons), 16)
            << util::padRight(to_string(st[alg].swaps), 16) << fmt1(st[alg].micros) << " us\n";
    delete[] base;
    delete[] a;
}

void runAll(ostream& out) {
    const int sizes[4] = {100, 500, 1000, 5000};
    out << "\n=== SEARCH BENCHMARK: Linear vs Binary (200 lookups per size, 25% of them absent) ===\n";
    out << util::padRight("n", 8) << util::padRight("Linear avg cmp", 18) << util::padRight("Linear max", 12)
        << util::padRight("Binary avg cmp", 18) << util::padRight("Binary max", 12) << "Notes\n" << util::repeat('-', 100) << "\n";
    for (int i = 0; i < 4; ++i) runSearchBenchmark(out, sizes[i]);
    out << "\n=== SORT BENCHMARK: identical random datasets (swaps column = swaps, or element moves for Merge) ===\n";
    out << util::padRight("n", 8) << util::padRight("Algorithm", 18) << util::padRight("Comparisons", 16)
        << util::padRight("Swaps/Moves", 16) << "Time\n" << util::repeat('-', 70) << "\n";
    for (int i = 0; i < 4; ++i) { runSortBenchmark(out, sizes[i]); out << "\n"; }
    out << "How to read this (Big-O):\n"
        << "  * Linear Search is O(n): comparisons grow in direct proportion to n (a miss costs exactly n).\n"
        << "  * Binary Search is O(log n): about log2(n) comparisons (5000 records -> at most 13), but it needs\n"
        << "    sorted data, so the one-off sort is the real price. It pays off when many lookups follow.\n"
        << "  * Bubble and Selection are O(n^2): multiplying n by 10 multiplies comparisons by ~100.\n"
        << "    Selection performs far fewer swaps (<= n-1) than Bubble (~n^2/4 on random data).\n"
        << "  * Merge Sort is O(n log n) in all cases, but uses O(n) extra memory.\n"
        << "  * Time is shown for information only: tiny datasets finish in microseconds and the clock is noisy,\n"
        << "    so comparison counts are the reliable measure.\n";
}

} // namespace Benchmark
