// Services.cpp - FILE 3 of 4: implementation of matching, persistence and business rules.
#define _CRT_SECURE_NO_WARNINGS
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include "Services.h"
using namespace std;

// ======================================================================================
// MatchingEngine - implementation
// ======================================================================================

namespace {

struct ByScoreDesc {   // higher score first; the merge sort is stable so equal scores keep list order
    bool operator()(const MatchResult& a, const MatchResult& b) const { return a.score > b.score; }
};

// Pairs of colour words treated as "compatible" (lighting/naming differences) - worth half the points.
bool coloursCompatible(const string& a, const string& b) {
    static const char* groups[][5] = {
        {"black", "charcoal", "dark grey", "dark gray", nullptr},
        {"grey", "gray", "silver", nullptr, nullptr},
        {"blue", "navy", "dark blue", "light blue", "sky blue"},
        {"red", "maroon", "burgundy", nullptr, nullptr},
        {"white", "cream", "off-white", "ivory", nullptr},
        {"brown", "tan", "beige", "khaki", nullptr},
        {"green", "olive", "dark green", nullptr, nullptr},
        {"gold", "yellow", nullptr, nullptr, nullptr},
        {"pink", "rose", "magenta", nullptr, nullptr}};
    int ga = -1, gb = -1;
    for (int g = 0; g < 9; ++g)
        for (int k = 0; k < 5 && groups[g][k]; ++k) {
            if (a == groups[g][k]) ga = g;
            if (b == groups[g][k]) gb = g;
        }
    return ga >= 0 && ga == gb;
}

bool isStopword(const string& w) {
    static const char* stop[] = {"the", "a", "an", "of", "with", "and", "in", "on", "at", "near", "to", "for", "is", "it",
                                 "my", "has", "have", "was", "found", "lost", "item", "some", "very", "this", "that"};
    for (size_t i = 0; i < sizeof(stop) / sizeof(stop[0]); ++i) if (w == stop[i]) return true;
    return false;
}

// Light normalisation: plural stripping and a tiny synonym table so "mobile" == "phone".
string canonicalToken(string w) {
    if (w.size() > 3 && w[w.size() - 1] == 's' && w[w.size() - 2] != 's') w.erase(w.size() - 1);
    static const char* syn[][2] = {{"mobile", "phone"}, {"cellphone", "phone"}, {"smartphone", "phone"}, {"iphone", "phone"},
                                   {"handbag", "bag"}, {"backpack", "bag"}, {"rucksack", "bag"}, {"purse", "wallet"},
                                   {"earphone", "headphone"}, {"earbud", "headphone"}, {"airpod", "headphone"},
                                   {"laptop", "computer"}, {"notebook", "book"}, {"jacket", "coat"}, {"hoodie", "sweater"}};
    for (size_t i = 0; i < sizeof(syn) / sizeof(syn[0]); ++i) if (w == syn[i][0]) return syn[i][1];
    return w;
}

// Unique, normalised, stopword-free token set.
SimpleVec<string> tokenSet(const string& text) {
    SimpleVec<string> raw = util::tokenize(text), out;
    for (int i = 0; i < raw.size(); ++i) {
        if (isStopword(raw[i])) continue;
        string t = canonicalToken(raw[i]);
        bool dup = false;
        for (int j = 0; j < out.size(); ++j) if (out[j] == t) { dup = true; break; }
        if (!dup) out.push_back(t);
    }
    return out;
}

int intersectionSize(const SimpleVec<string>& a, const SimpleVec<string>& b) {
    int c = 0;
    for (int i = 0; i < a.size(); ++i)
        for (int j = 0; j < b.size(); ++j) if (a[i] == b[j]) { ++c; break; }
    return c;
}

} // namespace

MatchingEngine::MatchingEngine(const CampusGraph& graph) : graph_(graph), n_(0) { rebuildDistances(); }

void MatchingEngine::rebuildDistances() {
    n_ = graph_.vertexCount();
    dist_.clear();
    SimpleVec<int> row;
    for (int s = 0; s < n_; ++s) {
        graph_.distancesFrom(s, row);
        for (int t = 0; t < n_; ++t) dist_.push_back(row[t]);
    }
}

string MatchingEngine::confidenceLabel(int s) {
    if (s >= HIGH_THRESHOLD) return "High";
    if (s >= MEDIUM_THRESHOLD) return "Medium";
    return "Low";
}

bool MatchingEngine::isEligiblePair(const Item& lost, const Item& found) const {
    return lost.isLost() && found.isFound() && ItemRules::isOpenLost(lost.status) && ItemRules::isOpenFound(found.status);
}

// COLOUR (20): same = 20; compatible shade (black/charcoal) = 10; one contains the other ("light blue"/"blue") = 14.
int MatchingEngine::colourPoints(const string& a, const string& b, string& why) const {
    string x = util::toLower(util::trim(a)), y = util::toLower(util::trim(b));
    if (x == y) { why = "same colour '" + x + "'"; return 20; }
    if (coloursCompatible(x, y)) { why = "compatible shades '" + x + "' / '" + y + "'"; return 10; }
    if (x.find(y) != string::npos || y.find(x) != string::npos) { why = "one shade contains the other ('" + x + "' / '" + y + "')"; return 14; }
    why = "different colours '" + x + "' / '" + y + "'";
    return 0;
}

// LOCATION (20): uses the walking distance between the two campus locations (Dijkstra, pre-computed).
//   same place 20 | <=5 units 15 | <=10 units 10 | <=15 units 5 | farther 0
int MatchingEngine::locationPoints(const string& a, const string& b, string& why) const {
    int u = graph_.resolveLocation(a), v = graph_.resolveLocation(b);
    if (u < 0 || v < 0) {
        if (util::equalsIgnoreCase(util::trim(a), util::trim(b))) { why = "identical free-text location"; return 20; }
        why = "location not on the campus map - cannot compare";
        return 0;
    }
    int d = dist_[u * n_ + v];
    StringBuilder os;
    if (u == v) { os << "same campus area (" << graph_.name(u) << ")"; why = os.str(); return 20; }
    if (d >= CampusGraph::INF) { why = "locations are not connected"; return 0; }
    os << graph_.name(u) << " to " << graph_.name(v) << " = " << d << " units";
    why = os.str();
    if (d <= 5) return 15;
    if (d <= 10) return 10;
    if (d <= 15) return 5;
    return 0;
}

// DATE (20): the item cannot be found long before it was lost. Gap 0:20, 1:17, 2:14, 3:10, <=7:5, <=14:2, else 0.
int MatchingEngine::datePoints(const string& lostDate, const string& foundDate, string& why) const {
    if (!Date::isValid(lostDate) || !Date::isValid(foundDate)) { why = "invalid date"; return 0; }
    long gap = Date::daysBetween(lostDate, foundDate);     // found - lost
    if (gap < -1) { why = "found " + to_string(-gap) + " days BEFORE it was lost (impossible)"; return 0; }
    long d = gap < 0 ? -gap : gap;
    why = d == 0 ? "same day" : "dates differ by " + to_string(d) + " day(s)";
    if (d == 0) return 20;
    if (d == 1) return 17;
    if (d == 2) return 14;
    if (d == 3) return 10;
    if (d <= 7) return 5;
    if (d <= 14) return 2;
    return 0;
}

// NAME + DESCRIPTION (15): 9 pts from the overlap of the NAME words (overlap coefficient, so "wallet" vs
// "leather wallet" is a full name match) + 6 pts from the Jaccard similarity of name+description words.
int MatchingEngine::textPoints(const Item& lost, const Item& found, string& why) const {
    SimpleVec<string> nl = tokenSet(lost.name), nf = tokenSet(found.name);
    SimpleVec<string> al = tokenSet(lost.name + " " + lost.description), af = tokenSet(found.name + " " + found.description);
    int minN = nl.size() < nf.size() ? nl.size() : nf.size();
    int interN = intersectionSize(nl, nf);
    int namePts = minN > 0 ? (9 * interN + minN / 2) / minN : 0;
    int interA = intersectionSize(al, af);
    int uni = al.size() + af.size() - interA;
    int descPts = uni > 0 ? (6 * interA + uni / 2) / uni : 0;
    StringBuilder os;
    os << "name words " << interN << "/" << minN << " -> " << namePts << "/9; text overlap " << interA << "/" << uni << " -> " << descPts << "/6";
    why = os.str();
    return namePts + descPts;
}

MatchResult MatchingEngine::score(const Item& lost, const Item& found) const {
    MatchResult r;
    r.lostItemId = lost.id;
    r.foundItemId = found.id;
    if (!isEligiblePair(lost, found)) {
        r.confidence = "N/A";
        r.explanation = "Not eligible: a closed/returned record or wrong report types are never matched.";
        return r;
    }
    if (!util::equalsIgnoreCase(lost.category, found.category)) {
        r.confidence = "N/A";
        r.explanation = "Category mismatch ('" + lost.category + "' vs '" + found.category + "'): candidate rejected (hard rule).";
        return r;
    }
    string wc, wl, wd, wt;
    r.categoryPts = 25;
    r.colourPts = colourPoints(lost.colour, found.colour, wc);
    r.locationPts = locationPoints(lost.location, found.location, wl);
    r.datePts = datePoints(lost.date, found.date, wd);
    r.textPts = textPoints(lost, found, wt);
    r.score = r.categoryPts + r.colourPts + r.locationPts + r.datePts + r.textPts;
    r.confidence = confidenceLabel(r.score);
    StringBuilder os;
    os << "    Category : " << r.categoryPts << "/25  (same category '" << lost.category << "')\n"
       << "    Colour   : " << r.colourPts << "/20  (" << wc << ")\n"
       << "    Location : " << r.locationPts << "/20  (" << wl << ")\n"
       << "    Date     : " << r.datePts << "/20  (" << wd << ")\n"
       << "    Name/Desc: " << r.textPts << "/15  (" << wt << ")\n"
       << "    TOTAL    : " << r.score << "/100";
    r.explanation = os.str();
    return r;
}

SimpleVec<MatchResult> MatchingEngine::rankForLost(const Item& lost, const ItemLinkedList& items) const {
    SimpleVec<MatchResult> found;
    for (const ItemLinkedList::Node* n = items.head(); n; n = n->next) {
        if (!n->data.isFound()) continue;
        MatchResult r = score(lost, n->data);
        if (r.score >= MIN_LISTED) found.push_back(r);
    }
    SortStats st;
    mergeSort(found.data(), found.size(), ByScoreDesc(), st);   // rank by descending similarity
    return found;
}

SimpleVec<MatchResult> MatchingEngine::rankForFound(const Item& foundItem, const ItemLinkedList& items) const {
    SimpleVec<MatchResult> res;
    for (const ItemLinkedList::Node* n = items.head(); n; n = n->next) {
        if (!n->data.isLost()) continue;
        MatchResult r = score(n->data, foundItem);
        if (r.score >= MIN_LISTED) res.push_back(r);
    }
    SortStats st;
    mergeSort(res.data(), res.size(), ByScoreDesc(), st);
    return res;
}

// ======================================================================================
// FileManager - implementation
// ======================================================================================

// The data folder must already exist (it ships with the project). If it does not, saving reports an error.
FileManager::FileManager(const string& dir) : dir_(dir) {}

bool FileManager::writeAtomic(const string& name, const string& content, string& err) const {
    string tmp = path(name) + ".tmp";
    {
        ofstream out(tmp, ios::binary | ios::trunc);
        if (!out) { err = "cannot open " + tmp + " for writing"; return false; }
        out << content;
        out.flush();
        if (!out) { err = "write failed for " + tmp; return false; }
    }
    remove(path(name).c_str());      // rename() will not overwrite on Windows, so delete the old file first
    if (rename(tmp.c_str(), path(name).c_str()) != 0) { err = "cannot replace " + name; return false; }
    return true;
}

void FileManager::logRejected(const string& file, const string& line, const string& reason) const {
    ofstream out(path("rejected_records.log"), ios::app);
    if (out) out << "[" << Date::timestamp() << "] " << file << ": " << reason << " :: " << line << "\n";
}

// ---------------------------------------------------------------- saving
bool FileManager::saveItems(const ItemLinkedList& items, string& err) const {
    StringBuilder os;
    os << "id|type|name|category|colour|description|location|date|status|reporter\n";
    for (const ItemLinkedList::Node* n = items.head(); n; n = n->next) {
        const Item& it = n->data;
        SimpleVec<string> f;
        f.push_back(to_string(it.id)); f.push_back(it.reportType); f.push_back(it.name); f.push_back(it.category);
        f.push_back(it.colour); f.push_back(it.description); f.push_back(it.location); f.push_back(it.date);
        f.push_back(it.status); f.push_back(it.reporter);
        os << util::joinRecord(f) << "\n";
    }
    return writeAtomic("items.csv", os.str(), err);
}

bool FileManager::savePrivate(const SimpleVec<PrivateDetail>& d, string& err) const {
    StringBuilder os;
    os << "foundId|clues\n";
    for (int i = 0; i < d.size(); ++i) {
        SimpleVec<string> f;
        f.push_back(to_string(d[i].foundId)); f.push_back(d[i].clues);
        os << util::joinRecord(f) << "\n";
    }
    return writeAtomic("private_details.csv", os.str(), err);
}

bool FileManager::saveClaims(const SimpleVec<Claim>& all, string& err) const {
    StringBuilder os;
    os << "claimId|foundItemId|lostItemId|claimant|submittedDate|status|decisionNote|claimantAnswers|handoverDate\n";
    for (int i = 0; i < all.size(); ++i) {
        const Claim& c = all[i];
        SimpleVec<string> f;
        f.push_back(to_string(c.claimId)); f.push_back(to_string(c.foundItemId));
        f.push_back(to_string(c.lostItemId)); f.push_back(c.claimant); f.push_back(c.submittedDate);
        f.push_back(c.status); f.push_back(c.decisionNote); f.push_back(c.claimantAnswers); f.push_back(c.handoverDate);
        os << util::joinRecord(f) << "\n";
    }
    return writeAtomic("claims.csv", os.str(), err);
}

bool FileManager::saveHistory(const SimpleVec<HistoryEntry>& h, const Meta& m, string& err) const {
    StringBuilder os;
    os << "#META|" << m.nextItemId << "|" << m.nextClaimId << "|" << m.nextSeq << "\n";
    os << "seq|timestamp|action|targetId|detail\n";
    for (int i = 0; i < h.size(); ++i) {
        SimpleVec<string> f;
        f.push_back(to_string(h[i].seq)); f.push_back(h[i].timestamp); f.push_back(h[i].action);
        f.push_back(to_string(h[i].targetId)); f.push_back(h[i].detail);
        os << util::joinRecord(f) << "\n";
    }
    return writeAtomic("history.csv", os.str(), err);
}

// ---------------------------------------------------------------- loading
namespace {
// Reads a data file; returns false (and counts it as missing) when it does not exist.
bool openFile(const string& p, ifstream& in) {
    in.open(p, ios::binary);
    return static_cast<bool>(in);
}
bool isNumber(const string& s, int& v) { return util::parseInt(s, v); }
}

void FileManager::loadItems(SimpleVec<Item>& out, LoadReport& rep) const {
    ifstream in;
    if (!openFile(path("items.csv"), in)) { ++rep.filesMissing; rep.warnings.push_back("items.csv not found - starting with no items."); return; }
    string line;
    while (getline(in, line)) {
        if (util::trim(line).empty() || line[0] == '#') continue;
        SimpleVec<string> f = util::splitRecord(line);
        if (f[0] == "id") continue;                                   // header row
        Item it;
        string err;
        if (f.size() != 10) err = "expected 10 fields, found " + to_string(f.size());
        else if (!isNumber(f[0], it.id)) err = "ID is not a number";
        else {
            it.reportType = f[1]; it.name = f[2]; it.category = ItemRules::canonicalCategory(f[3]);
            if (it.category.empty()) it.category = f[3];              // validateItem reports it
            it.colour = f[4]; it.description = f[5]; it.location = f[6]; it.date = f[7]; it.status = f[8]; it.reporter = f[9];
            ItemRules::validateItem(it, err);
        }
        if (!err.empty()) { ++rep.itemsSkipped; rep.warnings.push_back("items.csv: skipped a row (" + err + ")"); logRejected("items.csv", line, err); continue; }
        out.push_back(it);
        ++rep.itemsLoaded;
    }
}

void FileManager::loadPrivate(SimpleVec<PrivateDetail>& out, LoadReport& rep) const {
    ifstream in;
    if (!openFile(path("private_details.csv"), in)) { ++rep.filesMissing; rep.warnings.push_back("private_details.csv not found."); return; }
    string line;
    while (getline(in, line)) {
        if (util::trim(line).empty() || line[0] == '#') continue;
        SimpleVec<string> f = util::splitRecord(line);
        if (f[0] == "foundId") continue;
        PrivateDetail d;
        string err;
        if (f.size() != 2) err = "expected 2 fields";
        else if (!isNumber(f[0], d.foundId) || d.foundId <= 0) err = "found ID is not a positive number";
        else if (util::trim(f[1]).empty()) err = "empty clues";
        else d.clues = f[1];
        if (!err.empty()) { ++rep.privateSkipped; rep.warnings.push_back("private_details.csv: skipped a row (" + err + ")"); logRejected("private_details.csv", line, err); continue; }
        out.push_back(d);
        ++rep.privateLoaded;
    }
}

void FileManager::loadClaims(SimpleVec<Claim>& out, LoadReport& rep) const {
    ifstream in;
    if (!openFile(path("claims.csv"), in)) { ++rep.filesMissing; rep.warnings.push_back("claims.csv not found - starting with no claims."); return; }
    string line;
    while (getline(in, line)) {
        if (util::trim(line).empty() || line[0] == '#') continue;
        SimpleVec<string> f = util::splitRecord(line);
        if (f[0] == "claimId") continue;
        Claim c;
        string err;
        if (f.size() != 9) err = "expected 9 fields, found " + to_string(f.size());
        else if (!isNumber(f[0], c.claimId) || c.claimId <= 0) err = "claim ID invalid";
        else if (!isNumber(f[1], c.foundItemId) || c.foundItemId <= 0) err = "found item ID invalid";
        else if (!isNumber(f[2], c.lostItemId) || c.lostItemId < 0) err = "lost item ID invalid";
        else if (util::trim(f[3]).empty()) err = "claimant missing";
        else if (!Date::isValid(f[4])) err = "submitted date invalid";
        else if (f[5] != ClaimStatus::PENDING && f[5] != ClaimStatus::APPROVED && f[5] != ClaimStatus::REJECTED && f[5] != ClaimStatus::CANCELLED) err = "unknown claim status";
        else if (!f[8].empty() && !Date::isValid(f[8])) err = "handover date invalid";
        else {
            c.claimant = f[3]; c.submittedDate = f[4]; c.status = f[5]; c.decisionNote = f[6];
            c.claimantAnswers = f[7]; c.handoverDate = f[8];
        }
        if (!err.empty()) { ++rep.claimsSkipped; rep.warnings.push_back("claims.csv: skipped a row (" + err + ")"); logRejected("claims.csv", line, err); continue; }
        out.push_back(c);
        ++rep.claimsLoaded;
    }
}

void FileManager::loadHistory(SimpleVec<HistoryEntry>& out, Meta& meta, LoadReport& rep) const {
    ifstream in;
    if (!openFile(path("history.csv"), in)) { ++rep.filesMissing; rep.warnings.push_back("history.csv not found - starting a new history."); return; }
    string line;
    while (getline(in, line)) {
        if (util::trim(line).empty()) continue;
        SimpleVec<string> f = util::splitRecord(line);
        if (f[0] == "#META") {
            int a, b, c;
            if (f.size() == 4 && isNumber(f[1], a) && isNumber(f[2], b) && isNumber(f[3], c)) { meta.nextItemId = a; meta.nextClaimId = b; meta.nextSeq = c; }
            else rep.warnings.push_back("history.csv: META line malformed - counters will be rebuilt from the data.");
            continue;
        }
        if (f[0] == "seq" || f[0][0] == '#') continue;
        HistoryEntry h;
        string err;
        if (f.size() != 5) err = "expected 5 fields";
        else if (!isNumber(f[0], h.seq) || !isNumber(f[3], h.targetId)) err = "number expected";
        else { h.timestamp = f[1]; h.action = f[2]; h.detail = f[4]; }
        if (!err.empty()) { ++rep.historySkipped; rep.warnings.push_back("history.csv: skipped a row (" + err + ")"); logRejected("history.csv", line, err); continue; }
        out.push_back(h);
        ++rep.historyLoaded;
    }
}

// ======================================================================================
// FindItService - implementation
// ======================================================================================

const int FindItService::REMINDER_DAYS[3] = {7, 14, 30};

namespace {
struct ClaimIdLess { bool operator()(const Claim& a, const Claim& b) const { return a.claimId < b.claimId; } };
struct CountDesc { bool operator()(const NameCount& a, const NameCount& b) const { return a.count > b.count; } };

void addCount(SimpleVec<NameCount>& v, const string& name) {
    for (int i = 0; i < v.size(); ++i) if (v[i].name == name) { ++v[i].count; return; }
    NameCount nc; nc.name = name; nc.count = 1;
    v.push_back(nc);
}
}

FindItService::FindItService(const string& dataDir)
    : files_(dataDir), engine_(graph_), admin_(false) {
    graph_.loadDefaultCampus();
    engine_.rebuildDistances();
    const char* env = getenv("FINDIT_ADMIN_PIN");
    pin_ = (env && *env) ? env : "admin123";
}

// ------------------------------------------------------------------ helpers
Result FindItService::denyUnlessAdmin() const {
    if (admin_) return Result(true);
    return Result(false, "Administrator authentication required.");
}

bool FindItService::adminLogin(const string& pin) { admin_ = (pin == pin_); return admin_; }

void FindItService::logAction(const string& action, int targetId, const string& detail) {
    HistoryEntry h;
    h.seq = meta_.nextSeq++;
    h.timestamp = Date::timestamp();
    h.action = action;
    h.targetId = targetId;
    h.detail = detail;
    history_.push_back(h);
}

Result FindItService::saveAll() {
    string err;
    SimpleVec<Claim> all;
    for (const ClaimQueue::Node* n = pending_.frontNode(); n; n = n->next) all.push_back(n->data);
    for (int i = 0; i < archive_.size(); ++i) all.push_back(archive_[i]);
    SortStats st;
    mergeSort(all.data(), all.size(), ClaimIdLess(), st);
    if (!files_.saveItems(items_, err)) return Result(false, err);
    if (!files_.savePrivate(privates_, err)) return Result(false, err);
    if (!files_.saveClaims(all, err)) return Result(false, err);
    if (!files_.saveHistory(history_, meta_, err)) return Result(false, err);
    return Result(true, "saved");
}

Result FindItService::persist(const string& okMessage) {
    Result r = saveAll();
    if (!r.ok) return Result(true, okMessage + "  [WARNING: could not save to disk: " + r.message + "]");
    return Result(true, okMessage);
}

int FindItService::findPrivateIndex(int foundId) const {
    for (int i = 0; i < privates_.size(); ++i) if (privates_[i].foundId == foundId) return i;
    return -1;
}

int FindItService::daysUnclaimed(const Item& it) const {
    long d = Date::daysBetween(it.date, Date::today());
    return d < 0 ? 0 : static_cast<int>(d);
}

// Keeps the heap in step with one found item: insert / re-prioritise / remove as its status dictates.
void FindItService::syncHeap(const Item& it) {
    if (!it.isFound()) return;
    bool eligible = ItemRules::isUnclaimedEligible(it.status);
    bool in = heap_.contains(it.id);
    if (eligible && in) heap_.updatePriority(it.id, daysUnclaimed(it));
    else if (eligible) heap_.insert(it.id, daysUnclaimed(it));
    else if (in) heap_.remove(it.id);
}

void FindItService::rebuildHeap() {
    SimpleVec<HeapRecord> recs;
    for (const ItemLinkedList::Node* n = items_.head(); n; n = n->next) {
        if (n->data.isFound() && ItemRules::isUnclaimedEligible(n->data.status)) {
            HeapRecord r; r.itemId = n->data.id; r.days = daysUnclaimed(n->data);
            recs.push_back(r);
        }
    }
    heap_.rebuild(recs.data(), recs.size());
}

void FindItService::rebuildBst() {
    index_.clear();
    for (ItemLinkedList::Node* n = items_.head(); n; n = n->next) index_.insert(n->data.id, &n->data);
    index_.rebalance();
}

// IDs are issued in increasing order, which degenerates a plain BST into a chain (O(n) lookups).
// When an insert lands deeper than ~2*log2(n), rebuild the index in balanced form (O(n), rare).
void FindItService::balanceIndexIfNeeded() {
    int lg = 0;
    while ((1 << lg) < index_.size() + 1) ++lg;
    if (index_.lastInsertDepth() > 2 * lg + 1) index_.rebalance();
}

bool FindItService::setReferenceDate(const string& date) {
    if (!Date::setToday(date)) return false;
    rebuildHeap();
    return true;
}

bool FindItService::anyClaimReferences(int itemId) const {
    for (const ClaimQueue::Node* n = pending_.frontNode(); n; n = n->next)
        if (n->data.foundItemId == itemId || n->data.lostItemId == itemId) return true;
    for (int i = 0; i < archive_.size(); ++i)
        if (archive_[i].foundItemId == itemId || archive_[i].lostItemId == itemId) return true;
    return false;
}

bool FindItService::hasApprovedClaim(int foundId) const {
    for (int i = 0; i < archive_.size(); ++i)
        if (archive_[i].foundItemId == foundId && archive_[i].status == ClaimStatus::APPROVED) return true;
    return false;
}

bool FindItService::hasApprovedClaimForLost(int lostId) const {
    for (int i = 0; i < archive_.size(); ++i)
        if (archive_[i].lostItemId == lostId && archive_[i].status == ClaimStatus::APPROVED) return true;
    return false;
}

Claim* FindItService::findArchived(int claimId) {
    for (int i = 0; i < archive_.size(); ++i) if (archive_[i].claimId == claimId) return &archive_[i];
    return nullptr;
}

bool FindItService::getClaim(int claimId, Claim& out) const {
    if (pending_.findById(claimId, out)) return true;
    for (int i = 0; i < archive_.size(); ++i) if (archive_[i].claimId == claimId) { out = archive_[i]; return true; }
    return false;
}

bool FindItService::findDuplicate(const Item& it) const {
    for (const ItemLinkedList::Node* n = items_.head(); n; n = n->next) {
        const Item& o = n->data;
        if (o.reportType == it.reportType && util::equalsIgnoreCase(o.reporter, it.reporter) &&
            util::equalsIgnoreCase(o.name, it.name) && util::equalsIgnoreCase(o.category, it.category) &&
            util::equalsIgnoreCase(o.colour, it.colour) && util::equalsIgnoreCase(o.location, it.location) && o.date == it.date)
            return true;
    }
    return false;
}

void FindItService::pushUndo(OpType t, const Item& before, const Item& after, bool hadPriv, const PrivateDetail& priv) {
    Operation op;
    op.type = t; op.before = before; op.after = after; op.hadPrivate = hadPriv; op.priv = priv;
    op.timestamp = Date::timestamp();
    undo_.push(op);
}

// ------------------------------------------------------------------ items
Item* FindItService::findItem(int id, int* comparisons) { return index_.search(id, comparisons); }

bool FindItService::getPrivateClues(int foundId, string& out) const {
    if (!admin_) return false;                       // private clues are never exposed without admin login
    int i = findPrivateIndex(foundId);
    if (i < 0) return false;
    out = privates_[i].clues;
    return true;
}

Result FindItService::registerItem(Item item, const string& clues, int& newId) {
    newId = 0;
    item.name = util::trim(item.name); item.colour = util::trim(item.colour); item.description = util::trim(item.description);
    item.location = util::trim(item.location); item.date = util::trim(item.date); item.reporter = util::trim(item.reporter);
    item.category = ItemRules::canonicalCategory(item.category);
    if (item.reportType != "LOST" && item.reportType != "FOUND") return Result(false, "Report type must be LOST or FOUND.");
    item.status = item.isLost() ? Status::LOST : Status::FOUND;
    item.id = meta_.nextItemId;
    string err;
    if (!ItemRules::validateItem(item, err)) return Result(false, err);
    if (graph_.resolveLocation(item.location) < 0) return Result(false, "'" + item.location + "' is not a known campus location.");
    if (Date::daysBetween(item.date, Date::today()) < 0) return Result(false, "The date cannot be in the future (today is " + Date::today() + ").");
    string c = util::trim(clues);
    if (item.isFound() && c.size() < 3) return Result(false, "Private identifying details are required for found items (at least 3 characters).");
    if (findDuplicate(item)) return Result(false, "Duplicate report: an identical report already exists.");

    if (!items_.insertEnd(item)) return Result(false, "Could not store the record (duplicate ID).");
    Item* ref = items_.find(item.id);
    index_.insert(item.id, ref);
    balanceIndexIfNeeded();
    PrivateDetail pd;
    bool had = false;
    if (item.isFound()) { pd.foundId = item.id; pd.clues = c; privates_.push_back(pd); had = true; }
    ++meta_.nextItemId;
    syncHeap(*ref);
    pushUndo(OpType::ADD_ITEM, Item(), *ref, had, pd);
    logAction("ADD_ITEM", item.id, item.reportType + " report '" + item.name + "' by " + item.reporter);
    newId = item.id;
    return persist("Registered " + ref->displayId() + " (" + ref->name + ").");
}

Result FindItService::updateStatus(int id, const string& newStatus) {
    Result a = denyUnlessAdmin();
    if (!a.ok) return a;
    Item* it = findItem(id);
    if (!it) return Result(false, "No item with that ID.");
    string ns = util::toUpper(util::trim(newStatus));
    if (!ItemRules::isValidStatusFor(it->reportType, ns)) return Result(false, "'" + ns + "' is not a valid status for a " + it->reportType + " report.");
    if (!ItemRules::canTransition(it->reportType, it->status, ns, true))
        return Result(false, "Transition " + it->status + " -> " + ns + " is not allowed manually (claim workflow controls CLAIM_PENDING/RETURNED/RECOVERED).");
    Item before = *it;
    it->status = ns;
    syncHeap(*it);
    PrivateDetail none;
    pushUndo(OpType::UPDATE_STATUS, before, *it, false, none);
    logAction("UPDATE_STATUS", id, before.status + " -> " + ns);
    return persist(it->displayId() + " status changed: " + before.status + " -> " + ns + ".");
}

Result FindItService::editItem(int id, const Item& edited) {
    Result a = denyUnlessAdmin();
    if (!a.ok) return a;
    Item* it = findItem(id);
    if (!it) return Result(false, "No item with that ID.");
    if (ItemRules::isTerminal(*it) || it->status == Status::CLAIM_PENDING) return Result(false, "Records in status " + it->status + " cannot be edited.");
    Item cand = *it;
    cand.name = util::trim(edited.name); cand.colour = util::trim(edited.colour); cand.description = util::trim(edited.description);
    cand.location = util::trim(edited.location); cand.date = util::trim(edited.date);
    cand.category = ItemRules::canonicalCategory(edited.category);
    string err;
    if (!ItemRules::validateItem(cand, err)) return Result(false, err);
    if (graph_.resolveLocation(cand.location) < 0) return Result(false, "'" + cand.location + "' is not a known campus location.");
    if (Date::daysBetween(cand.date, Date::today()) < 0) return Result(false, "The date cannot be in the future.");
    if (cand.sameContent(*it)) return Result(false, "Nothing was changed.");
    Item before = *it;
    items_.update(id, cand);
    syncHeap(*it);
    PrivateDetail none;
    pushUndo(OpType::EDIT_ITEM, before, *it, false, none);
    logAction("EDIT_ITEM", id, "details edited");
    return persist(it->displayId() + " updated.");
}

Result FindItService::deleteItem(int id) {
    Result a = denyUnlessAdmin();
    if (!a.ok) return a;
    Item* it = findItem(id);
    if (!it) return Result(false, "No item with that ID.");
    if (anyClaimReferences(id)) return Result(false, "Cannot delete " + it->displayId() + ": claim records reference it.");
    if (it->status == Status::RETURNED || it->status == Status::RECOVERED) return Result(false, "Recovery records cannot be deleted.");
    Item snapshot = *it;
    PrivateDetail pd;
    bool had = false;
    int pi = findPrivateIndex(id);
    if (pi >= 0) { pd = privates_[pi]; had = true; }
    index_.remove(id);                  // BST first (it points into the list node) ...
    heap_.remove(id);
    items_.remove(id);                  // ... then the authoritative record
    if (pi >= 0) privates_.removeAt(pi);
    pushUndo(OpType::DELETE_ITEM, snapshot, Item(), had, pd);
    logAction("DELETE_ITEM", id, "'" + snapshot.name + "' removed");
    return persist("Deleted " + snapshot.displayId() + " (" + snapshot.name + ").");
}

Result FindItService::applyUndo(const Operation& op) {
    switch (op.type) {
        case OpType::ADD_ITEM: {
            int id = op.after.id;
            Item* cur = findItem(id);
            if (!cur) return Result(false, "the item no longer exists");
            if (!cur->sameContent(op.after)) return Result(false, "the item was changed after it was added");
            if (anyClaimReferences(id)) return Result(false, "claims now reference the item");
            index_.remove(id);
            heap_.remove(id);
            items_.remove(id);
            int pi = findPrivateIndex(id);
            if (pi >= 0) privates_.removeAt(pi);
            return Result(true, "Removed " + op.after.displayId() + " again.");
        }
        case OpType::DELETE_ITEM: {
            int id = op.before.id;
            if (findItem(id)) return Result(false, "an item with that ID already exists");
            if (!items_.insertEnd(op.before)) return Result(false, "could not re-insert the record");
            Item* ref = items_.find(id);
            index_.insert(id, ref);
            balanceIndexIfNeeded();
            if (op.hadPrivate && findPrivateIndex(id) < 0) privates_.push_back(op.priv);
            syncHeap(*ref);
            return Result(true, "Restored " + op.before.displayId() + " (" + op.before.name + ").");
        }
        case OpType::UPDATE_STATUS:
        case OpType::EDIT_ITEM: {
            int id = op.after.id;
            Item* cur = findItem(id);
            if (!cur) return Result(false, "the item no longer exists");
            if (!cur->sameContent(op.after)) return Result(false, "the item changed again after this operation (e.g. by a claim)");
            items_.update(id, op.before);           // in place: the BST pointer stays valid
            syncHeap(*cur);
            return Result(true, "Restored " + cur->displayId() + " to status " + cur->status + " and its earlier details.");
        }
    }
    return Result(false, "unknown operation");
}

Result FindItService::undoLast() {
    Result a = denyUnlessAdmin();
    if (!a.ok) return a;
    Operation op;
    if (!undo_.pop(op)) return Result(false, "Nothing to undo - the undo stack is empty.");
    Result r = applyUndo(op);
    string what = UndoStack::describe(op);
    if (!r.ok) {
        logAction("UNDO_FAILED", op.type == OpType::DELETE_ITEM ? op.before.id : op.after.id, what + " - " + r.message);
        persist("");
        return Result(false, "Could not undo [" + what + "]: " + r.message + ". The record was discarded from the stack.");
    }
    logAction("UNDO", op.type == OpType::DELETE_ITEM ? op.before.id : op.after.id, what);
    return persist("Undone: " + what + ". " + r.message);
}

SimpleVec<int> FindItService::searchItems(const string& field, const string& term, int* comparisons) {
    SimpleVec<int> out;
    int c = 0;
    string f = util::toLower(field), t = util::trim(term);
    if (f == "id") {
        int id = ItemRules::parseItemRef(t);
        if (id > 0 && findItem(id, &c)) out.push_back(id);
        if (comparisons) *comparisons = c;
        return out;
    }
    for (const ItemLinkedList::Node* n = items_.head(); n; n = n->next) {
        ++c;
        const Item& it = n->data;
        bool hit = false;
        if (f == "name") hit = util::containsIgnoreCase(it.name, t);
        else if (f == "category") hit = util::containsIgnoreCase(it.category, t);
        else if (f == "colour") hit = util::containsIgnoreCase(it.colour, t);
        else if (f == "location") hit = util::containsIgnoreCase(it.location, t);
        else if (f == "status") hit = util::equalsIgnoreCase(it.status, t);
        else hit = util::containsIgnoreCase(it.name, t) || util::containsIgnoreCase(it.category, t) || util::containsIgnoreCase(it.colour, t) ||
                   util::containsIgnoreCase(it.location, t) || util::containsIgnoreCase(it.description, t);
        if (hit) out.push_back(it.id);
    }
    if (comparisons) *comparisons = c;
    return out;
}

// ------------------------------------------------------------------ matching
SimpleVec<MatchResult> FindItService::matchesForLost(int lostId) const {
    const Item* it = items_.find(lostId);
    if (!it || !it->isLost()) return SimpleVec<MatchResult>();
    return engine_.rankForLost(*it, items_);
}

SimpleVec<MatchResult> FindItService::matchesForFound(int foundId) const {
    const Item* it = items_.find(foundId);
    if (!it || !it->isFound()) return SimpleVec<MatchResult>();
    return engine_.rankForFound(*it, items_);
}

// ------------------------------------------------------------------ claims
Result FindItService::submitClaim(int foundId, int lostId, const string& claimantIn, const string& answersIn, int& claimId) {
    claimId = 0;
    string claimant = util::trim(claimantIn), answers = util::trim(answersIn);
    Item* found = findItem(foundId);
    if (!found || !found->isFound()) return Result(false, "No FOUND report with that ID.");
    if (found->status == Status::RETURNED) return Result(false, "This item has already been returned to its owner.");
    if (hasApprovedClaim(foundId)) return Result(false, "A claim for this item has already been approved.");
    if (!ItemRules::isOpenFound(found->status)) return Result(false, "This item is not open for claims (status " + found->status + ").");
    if (claimant.empty() || claimant.size() > 40) return Result(false, "Claimant name is required (max 40 characters).");
    if (answers.size() < 3) return Result(false, "Please describe identifying details that only the owner would know.");
    if (util::equalsIgnoreCase(found->reporter, claimant)) return Result(false, "You cannot claim an item that you reported as found.");
    if (pending_.containsClaimant(foundId, claimant)) return Result(false, "You already have a pending claim for this item.");
    Item* lost = nullptr;
    if (lostId != 0) {
        lost = findItem(lostId);
        if (!lost || !lost->isLost()) return Result(false, "No LOST report with that ID.");
        if (!ItemRules::isOpenLost(lost->status)) return Result(false, "That lost report is already " + lost->status + ".");
        if (!util::equalsIgnoreCase(lost->reporter, claimant)) return Result(false, "That lost report was filed by a different person.");
    }
    Claim c;
    c.claimId = meta_.nextClaimId++;
    c.foundItemId = foundId; c.lostItemId = lostId; c.claimant = claimant; c.claimantAnswers = answers;
    c.submittedDate = Date::today(); c.status = ClaimStatus::PENDING;
    pending_.enqueue(c);                              // joins the back of the FIFO queue
    if (found->status != Status::CLAIM_PENDING) { found->status = Status::CLAIM_PENDING; syncHeap(*found); }
    if (lost && lost->status == Status::LOST) lost->status = Status::MATCH_FOUND;
    logAction("CLAIM_SUBMITTED", c.claimId, "claim C" + to_string(c.claimId) + " on F" + to_string(foundId) + " by " + claimant);
    claimId = c.claimId;
    return persist("Claim C" + to_string(c.claimId) + " submitted. Queue position: " + to_string(pending_.size()) + ".");
}

void FindItService::releaseReservations(const Claim& c) {
    Item* f = findItem(c.foundItemId);
    if (f && f->status == Status::CLAIM_PENDING && !hasApprovedClaim(f->id) && pending_.countForFoundItem(f->id) == 0) {
        f->status = Status::FOUND;
        syncHeap(*f);
    }
    if (c.lostItemId != 0) {
        Item* l = findItem(c.lostItemId);
        if (l && l->status == Status::MATCH_FOUND && pending_.countForLostItem(l->id) == 0 && !hasApprovedClaimForLost(l->id))
            l->status = Status::LOST;
    }
}

Result FindItService::decideClaim(bool approve, const string& note, Claim* decided) {
    Result a = denyUnlessAdmin();
    if (!a.ok) return a;
    Claim c;
    if (!pending_.front(c)) return Result(false, "No pending claims - the queue is empty.");
    Item* found = findItem(c.foundItemId);
    string finalNote = util::trim(note);
    bool autoRejected = false;
    if (!found || found->status == Status::RETURNED || hasApprovedClaim(c.foundItemId)) {
        approve = false;
        autoRejected = true;
        finalNote = "Auto-rejected: the item is no longer available (already approved or returned to another claimant).";
    } else if (!approve && finalNote.empty()) {
        return Result(false, "A reason is required when rejecting a claim.");
    }
    pending_.dequeue(c);                              // FIFO: only the oldest claim is ever processed
    c.status = approve ? ClaimStatus::APPROVED : ClaimStatus::REJECTED;
    c.decisionNote = finalNote;
    archive_.push_back(c);
    if (!approve) releaseReservations(c);
    logAction(approve ? "CLAIM_APPROVED" : (autoRejected ? "CLAIM_AUTO_REJECTED" : "CLAIM_REJECTED"), c.claimId,
              "claim C" + to_string(c.claimId) + " on F" + to_string(c.foundItemId) + ": " + finalNote);
    if (decided) *decided = c;
    string msg = approve ? "Claim C" + to_string(c.claimId) + " APPROVED. Confirm the handover to mark the item as returned."
                              : "Claim C" + to_string(c.claimId) + " REJECTED" + (autoRejected ? " automatically (item no longer available)." : ".");
    return persist(msg);
}

Result FindItService::confirmHandover(int claimId) {
    Result a = denyUnlessAdmin();
    if (!a.ok) return a;
    Claim* c = findArchived(claimId);
    if (!c || c->status != ClaimStatus::APPROVED) return Result(false, "Only an APPROVED claim can be handed over.");
    if (!c->handoverDate.empty()) return Result(false, "This claim was already handed over.");
    Item* f = findItem(c->foundItemId);
    if (!f || f->status != Status::CLAIM_PENDING) return Result(false, "The found item is not in a state that allows handover.");
    f->status = Status::RETURNED;
    syncHeap(*f);                                     // leaves the unclaimed heap
    c->handoverDate = Date::today();
    if (c->lostItemId != 0) {
        Item* l = findItem(c->lostItemId);
        if (l && ItemRules::isOpenLost(l->status)) l->status = Status::RECOVERED;
    }
    logAction("HANDOVER", c->claimId, "F" + to_string(f->id) + " returned to " + c->claimant);
    return persist(f->displayId() + " marked RETURNED to " + c->claimant + ".");
}

Result FindItService::claimStatusFor(int claimId, const string& claimant, Claim& out) const {
    Claim c;
    if (!getClaim(claimId, c) || !util::equalsIgnoreCase(c.claimant, util::trim(claimant)))
        return Result(false, "No claim found with that number for that name.");
    out = c;
    out.claimantAnswers.clear();                      // verification answers are never echoed back
    return Result(true);
}

// ------------------------------------------------------------------ unclaimed property
Result FindItService::markOverdueUnclaimed(int threshold) {
    Result a = denyUnlessAdmin();
    if (!a.ok) return a;
    if (threshold < 1) return Result(false, "Threshold must be at least 1 day.");
    int changed = 0;
    for (ItemLinkedList::Node* n = items_.head(); n; n = n->next) {
        Item& it = n->data;
        if (!it.isFound() || (it.status != Status::FOUND && it.status != Status::IN_CUSTODY)) continue;
        if (daysUnclaimed(it) < threshold) continue;
        Item before = it;
        it.status = Status::UNCLAIMED;
        syncHeap(it);
        PrivateDetail none;
        pushUndo(OpType::UPDATE_STATUS, before, it, false, none);
        logAction("UPDATE_STATUS", it.id, before.status + " -> UNCLAIMED (>= " + to_string(threshold) + " days)");
        ++changed;
    }
    if (changed == 0) return Result(true, "No items waiting " + to_string(threshold) + " days or more.");
    return persist(to_string(changed) + " item(s) marked UNCLAIMED.");
}

// ------------------------------------------------------------------ reporting
void FindItService::sortByCountDesc(SimpleVec<NameCount>& v) {
    SortStats st;
    mergeSort(v.data(), v.size(), CountDesc(), st);
}

Stats FindItService::computeStats() const {
    Stats s;
    for (const ItemLinkedList::Node* n = items_.head(); n; n = n->next) {
        const Item& it = n->data;
        if (it.isLost()) {
            ++s.totalLost;
            if (ItemRules::isOpenLost(it.status)) ++s.openLost;
            if (it.status == Status::RECOVERED) ++s.lostRecovered;
            int v = graph_.resolveLocation(it.location);
            addCount(s.lostLocations, v >= 0 ? graph_.name(v) : it.location);
            addCount(s.lostCategories, it.category);
            if (ItemRules::isOpenLost(it.status)) {
                SimpleVec<MatchResult> m = engine_.rankForLost(it, items_);
                for (int i = 0; i < m.size(); ++i) {
                    if (m[i].score >= MatchingEngine::HIGH_THRESHOLD) ++s.highMatches;
                    else if (m[i].score >= MatchingEngine::MEDIUM_THRESHOLD) ++s.mediumMatches;
                }
            }
        } else {
            ++s.totalFound;
            if (ItemRules::isOpenFound(it.status)) ++s.openFound;
            if (it.status == Status::RETURNED) ++s.foundReturned;
        }
    }
    s.claimsPending = pending_.size();
    for (int i = 0; i < archive_.size(); ++i) {
        if (archive_[i].status == ClaimStatus::APPROVED) ++s.claimsApproved;
        else if (archive_[i].status == ClaimStatus::REJECTED) ++s.claimsRejected;
    }
    s.claimsTotal = s.claimsPending + archive_.size();
    s.recoveryRate = s.totalLost > 0 ? 100.0 * s.lostRecovered / s.totalLost : 0.0;
    sortByCountDesc(s.lostLocations);
    sortByCountDesc(s.lostCategories);
    return s;
}

Result FindItService::verifyConsistency() const {
    StringBuilder bad;
    int problems = 0;
    auto flag = [&](const string& m) { bad << (problems ? "; " : "") << m; ++problems; };

    if (index_.size() != items_.count()) flag("BST size " + to_string(index_.size()) + " != list size " + to_string(items_.count()));
    if (!index_.isOrdered()) flag("BST ordering broken");
    int maxId = 0, eligible = 0;
    for (const ItemLinkedList::Node* n = items_.head(); n; n = n->next) {
        const Item& it = n->data;
        if (it.id > maxId) maxId = it.id;
        if (index_.search(it.id) != &n->data) flag("BST does not point at the list record of " + it.displayId());
        if (it.isFound()) {
            if (findPrivateIndex(it.id) < 0) flag(it.displayId() + " has no private details");
            if (ItemRules::isUnclaimedEligible(it.status)) {
                ++eligible;
                int hi = heap_.findIndex(it.id);
                if (hi < 0) flag(it.displayId() + " missing from the priority heap");
                else if (heap_.at(hi).days != daysUnclaimed(it)) flag(it.displayId() + " has a stale heap priority");
            } else if (heap_.contains(it.id)) flag(it.displayId() + " is in the heap but not eligible");
            if (it.status == Status::CLAIM_PENDING && pending_.countForFoundItem(it.id) == 0 && !hasApprovedClaim(it.id))
                flag(it.displayId() + " is CLAIM_PENDING without any claim");
        }
    }
    if (heap_.size() != eligible) flag("heap size " + to_string(heap_.size()) + " != eligible found items " + to_string(eligible));
    if (!heap_.isValid()) flag("heap property violated");
    for (int i = 0; i < privates_.size(); ++i) {
        const Item* it = items_.find(privates_[i].foundId);
        if (!it || !it->isFound()) flag("private details point at missing found item " + to_string(privates_[i].foundId));
    }
    for (const ClaimQueue::Node* n = pending_.frontNode(); n; n = n->next) {
        const Item* f = items_.find(n->data.foundItemId);
        if (!f) flag("pending claim C" + to_string(n->data.claimId) + " references a missing item");
        else if (f->status != Status::CLAIM_PENDING && f->status != Status::RETURNED) flag("pending claim C" + to_string(n->data.claimId) + " but item " + f->displayId() + " is " + f->status);
    }
    for (int i = 0; i < archive_.size(); ++i) {
        int approved = 0;
        for (int j = 0; j < archive_.size(); ++j)
            if (archive_[j].foundItemId == archive_[i].foundItemId && archive_[j].status == ClaimStatus::APPROVED) ++approved;
        if (approved > 1) { flag("multiple approved claims for F" + to_string(archive_[i].foundItemId)); break; }
    }
    if (meta_.nextItemId <= maxId) flag("ID counter is behind the highest stored ID");
    return problems ? Result(false, bad.str()) : Result(true, "All structures are consistent.");
}

// ------------------------------------------------------------------ loading
LoadReport FindItService::loadAll() {
    items_.clear(); index_.clear(); heap_.clear(); pending_.clear(); archive_.clear();
    privates_.clear(); history_.clear(); undo_.clear();
    meta_ = Meta();
    LoadReport rep;

    SimpleVec<Item> loaded;
    files_.loadItems(loaded, rep);
    int maxId = 0;
    for (int i = 0; i < loaded.size(); ++i) {
        if (!items_.insertEnd(loaded[i])) {
            ++rep.itemsSkipped; --rep.itemsLoaded;
            rep.warnings.push_back("items.csv: duplicate ID " + to_string(loaded[i].id) + " skipped.");
            continue;
        }
        if (loaded[i].id > maxId) maxId = loaded[i].id;
        if (graph_.resolveLocation(loaded[i].location) < 0)
            rep.warnings.push_back(loaded[i].displayId() + ": location '" + loaded[i].location + "' is not on the campus map.");
    }
    rebuildBst();

    SimpleVec<PrivateDetail> pds;
    files_.loadPrivate(pds, rep);
    for (int i = 0; i < pds.size(); ++i) {
        const Item* it = items_.find(pds[i].foundId);
        if (!it || !it->isFound()) { ++rep.privateSkipped; --rep.privateLoaded; rep.warnings.push_back("private_details.csv: no found item " + to_string(pds[i].foundId) + " - skipped."); continue; }
        if (findPrivateIndex(pds[i].foundId) >= 0) { ++rep.privateSkipped; --rep.privateLoaded; rep.warnings.push_back("private_details.csv: duplicate entry skipped."); continue; }
        privates_.push_back(pds[i]);
    }

    SimpleVec<Claim> cl;
    files_.loadClaims(cl, rep);
    SortStats st;
    mergeSort(cl.data(), cl.size(), ClaimIdLess(), st);       // FIFO order = claim ID order
    int maxClaim = 0;
    for (int i = 0; i < cl.size(); ++i) {
        Claim& c = cl[i];
        Claim dummy;
        const Item* f = items_.find(c.foundItemId);
        string why;
        if (getClaim(c.claimId, dummy)) why = "duplicate claim ID";
        else if (!f || !f->isFound()) why = "unknown found item";
        else if (c.lostItemId != 0 && (!items_.find(c.lostItemId) || !items_.find(c.lostItemId)->isLost())) why = "unknown lost item";
        if (!why.empty()) { ++rep.claimsSkipped; --rep.claimsLoaded; rep.warnings.push_back("claims.csv: claim " + to_string(c.claimId) + " skipped (" + why + ")."); continue; }
        if (c.claimId > maxClaim) maxClaim = c.claimId;
        if (c.status == ClaimStatus::PENDING) pending_.enqueue(c); else archive_.push_back(c);
    }

    files_.loadHistory(history_, meta_, rep);
    int maxSeq = 0;
    for (int i = 0; i < history_.size(); ++i) if (history_[i].seq > maxSeq) maxSeq = history_[i].seq;
    if (meta_.nextItemId < maxId + 1) meta_.nextItemId = maxId + 1;
    if (meta_.nextItemId < 101) meta_.nextItemId = 101;
    if (meta_.nextClaimId < maxClaim + 1) meta_.nextClaimId = maxClaim + 1;
    if (meta_.nextSeq < maxSeq + 1) meta_.nextSeq = maxSeq + 1;

    // Repair statuses that disagree with the claim records (reported, never silent).
    for (const ClaimQueue::Node* n = pending_.frontNode(); n; n = n->next) {
        Item* f = findItem(n->data.foundItemId);
        if (f && f->status != Status::CLAIM_PENDING && f->status != Status::RETURNED) {
            rep.warnings.push_back(f->displayId() + " status repaired to CLAIM_PENDING (a pending claim exists).");
            f->status = Status::CLAIM_PENDING;
        }
    }
    for (ItemLinkedList::Node* n = items_.head(); n; n = n->next) {
        Item& it = n->data;
        if (it.isFound() && it.status == Status::CLAIM_PENDING && pending_.countForFoundItem(it.id) == 0 && !hasApprovedClaim(it.id)) {
            rep.warnings.push_back(it.displayId() + " status repaired to FOUND (no claim references it).");
            it.status = Status::FOUND;
        }
    }
    rebuildHeap();
    Result v = verifyConsistency();
    if (!v.ok) rep.warnings.push_back("Consistency check: " + v.message);
    return rep;
}
