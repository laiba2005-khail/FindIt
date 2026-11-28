// Services.h - FILE 3 of 4: matching engine, file persistence and the business logic (no console input/output).
#ifndef FINDIT_SERVICES_H
#define FINDIT_SERVICES_H
#include <string>
using namespace std;
#include "DataStructures.h"
#include "CampusGraph.h"

// ======================================================================================
// MatchingEngine - rule-based weighted scoring
// ======================================================================================

// MatchingEngine.h - rule-based, deterministic weighted scoring of (lost, found) pairs.
// NOT machine learning: every point comes from an explicit, explainable rule.
//
//   Category 25 | Colour 20 | Location 20 | Date 20 | Name+description 15  = 100
//
// The engine never prints or asks questions and never decides ownership - it only ranks candidates.

class MatchingEngine {
public:
    static const int HIGH_THRESHOLD = 80;     // >= 80 High
    static const int MEDIUM_THRESHOLD = 50;   // 50..79 Medium, < 50 Low
    static const int MIN_LISTED = 30;         // candidates below this are not shown at all

    explicit MatchingEngine(const CampusGraph& graph);
    void rebuildDistances();                  // call again if the graph changes

    bool isEligiblePair(const Item& lost, const Item& found) const;
    MatchResult score(const Item& lost, const Item& found) const;   // full breakdown, 0 if ineligible
    SimpleVec<MatchResult> rankForLost(const Item& lost, const ItemLinkedList& items) const;
    SimpleVec<MatchResult> rankForFound(const Item& found, const ItemLinkedList& items) const;
    static string confidenceLabel(int score);

    // The five individual rules (public so tests can verify each one in isolation).
    int colourPoints(const string& a, const string& b, string& why) const;
    int locationPoints(const string& a, const string& b, string& why) const;
    int datePoints(const string& lostDate, const string& foundDate, string& why) const;
    int textPoints(const Item& lost, const Item& found, string& why) const;

private:
    const CampusGraph& graph_;
    SimpleVec<int> dist_;     // all-pairs shortest distances, row-major n*n (from Dijkstra)
    int n_;
};

// ======================================================================================
// FileManager - persistence (pipe-delimited *.csv files)
// ======================================================================================

// FileManager.h - persistence layer: pipe-delimited text files named *.csv (see README for the format).
//   items.csv, private_details.csv, claims.csv, history.csv  (+ rejected_records.log for malformed rows)
// Saving writes a temporary file and renames it, so a crash cannot leave a half-written data file.
// Loading validates every row; bad rows are skipped, reported and logged - never silently accepted.

struct HistoryEntry {
    int seq = 0;
    string timestamp;
    string action;
    int targetId = 0;
    string detail;
};

struct Meta {                // ID counters are persisted so IDs are never reused after deletion
    int nextItemId = 101;
    int nextClaimId = 1;
    int nextSeq = 1;
};

struct LoadReport {
    int itemsLoaded = 0, itemsSkipped = 0;
    int privateLoaded = 0, privateSkipped = 0;
    int claimsLoaded = 0, claimsSkipped = 0;
    int historyLoaded = 0, historySkipped = 0;
    int filesMissing = 0;
    SimpleVec<string> warnings;
};

class FileManager {
public:
    explicit FileManager(const string& dir);
    const string& dir() const { return dir_; }

    bool saveItems(const ItemLinkedList& items, string& err) const;
    bool savePrivate(const SimpleVec<PrivateDetail>& details, string& err) const;
    bool saveClaims(const SimpleVec<Claim>& allClaimsSortedById, string& err) const;
    bool saveHistory(const SimpleVec<HistoryEntry>& history, const Meta& meta, string& err) const;

    void loadItems(SimpleVec<Item>& out, LoadReport& rep) const;
    void loadPrivate(SimpleVec<PrivateDetail>& out, LoadReport& rep) const;
    void loadClaims(SimpleVec<Claim>& out, LoadReport& rep) const;
    void loadHistory(SimpleVec<HistoryEntry>& out, Meta& meta, LoadReport& rep) const;

private:
    string dir_;
    string path(const string& name) const { return dir_ + "/" + name; }
    bool writeAtomic(const string& name, const string& content, string& err) const;
    void logRejected(const string& file, const string& line, const string& reason) const;
};

// ======================================================================================
// FindItService - all business logic
// ======================================================================================

// FindItService.h - ALL business logic (no console I/O). Keeps the linked list, BST index, priority heap,
// claim queue, undo stack and the data files consistent. The console layer only calls these methods.

struct Result {
    bool ok;
    string message;
    Result(bool o = false, const string& m = "") : ok(o), message(m) {}
};

struct NameCount { string name; int count = 0; };

struct Stats {
    int totalLost = 0, totalFound = 0;
    int openLost = 0, openFound = 0;
    int claimsPending = 0, claimsApproved = 0, claimsRejected = 0, claimsTotal = 0;
    int foundReturned = 0, lostRecovered = 0;
    int highMatches = 0, mediumMatches = 0;
    double recoveryRate = 0.0;               // recovered lost reports / all lost reports (%)
    SimpleVec<NameCount> lostLocations;      // sorted descending (merge sort)
    SimpleVec<NameCount> lostCategories;
};

class FindItService {
public:
    static const int REMINDER_DAYS[3];       // 7, 14, 30 - configurable reminder thresholds

    explicit FindItService(const string& dataDir);
    FindItService(const FindItService&) = delete;
    FindItService& operator=(const FindItService&) = delete;

    // ---- persistence / lifecycle
    LoadReport loadAll();                    // rebuilds list, BST, heap and queue from the files
    Result saveAll();

    // ---- administrator access (simple PIN; a console-model stand-in for real authentication)
    bool adminLogin(const string& pin);
    void adminLogout() { admin_ = false; }
    bool isAdmin() const { return admin_; }

    // ---- items
    Result registerItem(Item item, const string& privateClues, int& newId);   // student action
    Item* findItem(int id, int* comparisons = nullptr);   // via the BST index
    bool getPrivateClues(int foundId, string& out) const;   // ADMIN ONLY - false otherwise
    Result updateStatus(int id, const string& newStatus);   // admin, undoable
    Result editItem(int id, const Item& edited);                 // admin, undoable
    Result deleteItem(int id);                                   // admin, undoable
    Result undoLast();                                           // admin
    SimpleVec<int> searchItems(const string& field, const string& term, int* comparisons = nullptr);

    // ---- matching (scores only - never approves anything)
    SimpleVec<MatchResult> matchesForLost(int lostId) const;
    SimpleVec<MatchResult> matchesForFound(int foundId) const;

    // ---- claims
    Result submitClaim(int foundId, int lostId, const string& claimant, const string& answers, int& claimId);
    Result decideClaim(bool approve, const string& note, Claim* decided = nullptr);  // admin: front of queue
    Result confirmHandover(int claimId);                                                  // admin
    bool getClaim(int claimId, Claim& out) const;
    Result claimStatusFor(int claimId, const string& claimant, Claim& out) const;    // student-safe lookup
    bool hasApprovedClaim(int foundId) const;

    // ---- unclaimed property
    int daysUnclaimed(const Item& it) const;
    void rebuildHeap();
    Result markOverdueUnclaimed(int thresholdDays);             // admin: FOUND/IN_CUSTODY -> UNCLAIMED
    bool setReferenceDate(const string& date);             // demo/testing; rebuilds the heap

    // ---- reporting
    Stats computeStats() const;
    Result verifyConsistency() const;

    // ---- read access for the UI and tests
    const ItemLinkedList& items() const { return items_; }
    ItemLinkedList& itemsMutable() { return items_; }
    const ItemBST& index() const { return index_; }
    const PriorityHeap& heap() const { return heap_; }
    PriorityHeap& heapMutable() { return heap_; }
    const ClaimQueue& pending() const { return pending_; }
    const SimpleVec<Claim>& archive() const { return archive_; }
    const UndoStack& undoStack() const { return undo_; }
    const CampusGraph& graph() const { return graph_; }
    const MatchingEngine& engine() const { return engine_; }
    const SimpleVec<HistoryEntry>& history() const { return history_; }
    int nextItemId() const { return meta_.nextItemId; }

private:
    FileManager files_;
    ItemLinkedList items_;      // authoritative records
    ItemBST index_;             // derived: ID -> Item*
    PriorityHeap heap_;         // derived: open FOUND items by days unclaimed
    ClaimQueue pending_;        // PENDING claims in FIFO order
    SimpleVec<Claim> archive_;  // decided claims (APPROVED/REJECTED/CANCELLED)
    SimpleVec<PrivateDetail> privates_;
    UndoStack undo_;
    CampusGraph graph_;
    MatchingEngine engine_;
    SimpleVec<HistoryEntry> history_;
    Meta meta_;
    bool admin_;
    string pin_;

    Result denyUnlessAdmin() const;
    void logAction(const string& action, int targetId, const string& detail);
    Result persist(const string& okMessage);
    int findPrivateIndex(int foundId) const;
    void syncHeap(const Item& it);
    bool anyClaimReferences(int itemId) const;
    bool hasApprovedClaimForLost(int lostId) const;
    void releaseReservations(const Claim& c);
    Claim* findArchived(int claimId);
    bool findDuplicate(const Item& it) const;
    void pushUndo(OpType t, const Item& before, const Item& after, bool hadPriv, const PrivateDetail& priv);
    Result applyUndo(const Operation& op);
    void rebuildBst();
    void balanceIndexIfNeeded();
    static void sortByCountDesc(SimpleVec<NameCount>& v);
};

#endif
