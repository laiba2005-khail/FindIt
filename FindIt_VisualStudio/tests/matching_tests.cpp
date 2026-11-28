// matching_tests.cpp - weighted rule-based matching engine.
#include "TestHarness.h"
#include "Application.h"

static Item mk(int id, const char* type, const char* name, const char* cat, const char* col, const char* desc, const char* loc, const char* date, const char* status) {
    Item it; it.id = id; it.reportType = type; it.name = name; it.category = cat; it.colour = col; it.description = desc;
    it.location = loc; it.date = date; it.status = status; it.reporter = "T";
    return it;
}

int main() {
    CampusGraph g; g.loadDefaultCampus();
    MatchingEngine e(g);
    Item lost = mk(101, "LOST", "Wallet", "Personal Belongings", "Black", "Black leather wallet with card holder", "Cafeteria", "2026-11-20", "LOST");

    SECTION("Exact / strong match (spec example)");
    Item f1 = mk(201, "FOUND", "Leather Wallet", "Personal Belongings", "Black", "Black leather wallet found on a table", "Near Cafeteria", "2026-11-20", "FOUND");
    MatchResult r = e.score(lost, f1);
    std::cout << r.explanation << "\n";
    CHECK(r.categoryPts == 25 && r.colourPts == 20 && r.locationPts == 20 && r.datePts == 20);
    CHECK(r.score >= 90 && r.score <= 100); CHECK(r.confidence == "High");

    SECTION("Perfect duplicate wording scores 100");
    Item same = lost; same.id = 202; same.reportType = "FOUND"; same.status = "FOUND";
    CHECK(e.score(lost, same).score == 100);

    SECTION("Partial match: nearby location, one day later, similar colour");
    Item f2 = mk(203, "FOUND", "Wallet", "Personal Belongings", "Charcoal", "Dark wallet", "Student Center", "2026-11-21", "FOUND");
    MatchResult p = e.score(lost, f2);
    CHECK(p.colourPts == 10); CHECK(p.locationPts == 15); CHECK(p.datePts == 17); CHECK(p.score < r.score && p.score >= 50);

    SECTION("Different colour lowers the score");
    Item f3 = mk(204, "FOUND", "Wallet", "Personal Belongings", "Red", "Red wallet", "Cafeteria", "2026-11-20", "FOUND");
    CHECK(e.score(lost, f3).colourPts == 0); CHECK(e.score(lost, f3).score < r.score);

    SECTION("Different category is rejected");
    Item f4 = mk(205, "FOUND", "Wallet", "Electronics", "Black", "Black wallet", "Cafeteria", "2026-11-20", "FOUND");
    MatchResult c = e.score(lost, f4); CHECK(c.score == 0); CHECK(c.confidence == "N/A");

    SECTION("Far location and distant date");
    Item f5 = mk(206, "FOUND", "Wallet", "Personal Belongings", "Black", "Black wallet", "Sports Complex", "2026-11-05", "FOUND");
    MatchResult far = e.score(lost, f5);
    CHECK(far.locationPts == 0); CHECK(far.datePts == 0); CHECK(far.score < MatchingEngine::HIGH_THRESHOLD); CHECK(far.confidence != "High");
    Item before = mk(207, "FOUND", "Wallet", "Personal Belongings", "Black", "Black wallet", "Cafeteria", "2026-11-10", "FOUND");
    CHECK(e.score(lost, before).datePts == 0);                       // found 10 days BEFORE it was lost

    SECTION("Weak descriptions do not earn full text points");
    Item f6 = mk(208, "FOUND", "Notebook", "Personal Belongings", "Black", "Spiral pages", "Cafeteria", "2026-11-20", "FOUND");
    CHECK(e.score(lost, f6).textPts <= 3);

    SECTION("Synonyms and plurals");
    Item ph = mk(110, "LOST", "Mobile Phone", "Electronics", "Black", "", "Library", "2026-11-20", "LOST");
    Item fp = mk(210, "FOUND", "Smartphone", "Electronics", "Black", "", "Library", "2026-11-20", "FOUND");
    std::string why; CHECK(e.textPoints(ph, fp, why) >= 9);

    SECTION("Ranking, multiple candidates, exclusions");
    ItemLinkedList list;
    list.insertEnd(lost);
    list.insertEnd(f2); list.insertEnd(f1); list.insertEnd(f3); list.insertEnd(f4); list.insertEnd(f5);
    Item returned = f1; returned.id = 299; returned.status = "RETURNED"; list.insertEnd(returned);
    SimpleVec<MatchResult> ranked = e.rankForLost(lost, list);
    CHECK(ranked.size() >= 3);
    for (int i = 1; i < ranked.size(); ++i) CHECK(ranked[i - 1].score >= ranked[i].score);      // descending
    CHECK(ranked[0].foundItemId == 201);
    bool sawReturned = false, sawElectronics = false;
    for (int i = 0; i < ranked.size(); ++i) { if (ranked[i].foundItemId == 299) sawReturned = true; if (ranked[i].foundItemId == 205) sawElectronics = true; }
    CHECK(!sawReturned); CHECK(!sawElectronics);
    Item closedLost = lost; closedLost.id = 150; closedLost.status = "CLOSED";
    CHECK(e.score(closedLost, f1).score == 0);                       // closed lost reports are not compared
    Item nothing = mk(120, "LOST", "Violin", "Other", "Purple", "Violin case", "Auditorium", "2026-11-20", "LOST");
    CHECK(e.rankForLost(nothing, list).empty());                     // no matching record
    SimpleVec<MatchResult> rev = e.rankForFound(f1, list);
    CHECK(rev.size() == 1 && rev[0].lostItemId == 101);
    CHECK(MatchingEngine::confidenceLabel(80) == "High"); CHECK(MatchingEngine::confidenceLabel(79) == "Medium"); CHECK(MatchingEngine::confidenceLabel(49) == "Low");
    return testSummary("matching_tests");
}
