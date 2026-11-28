// workflow_tests.cpp - end-to-end service tests: registration, matching, claims, undo, persistence, consistency.
#include "TestHarness.h"
#include "Application.h"
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

static std::string freshDir(const char* name) {
    fs::path p = fs::temp_directory_path() / (std::string("findit_test_") + name);
    std::error_code ec;
    fs::remove_all(p, ec);
    fs::create_directories(p, ec);   // the application expects the data folder to exist
    return p.string();
}

static Item mk(const char* type, const char* name, const char* cat, const char* col, const char* desc, const char* loc, const char* date, const char* who) {
    Item it; it.reportType = type; it.name = name; it.category = cat; it.colour = col; it.description = desc; it.location = loc; it.date = date; it.reporter = who;
    return it;
}

static void consistent(FindItService& s) { Result r = s.verifyConsistency(); if (!r.ok) std::cout << "    inconsistent: " << r.message << "\n"; CHECK(r.ok); }

int main() {
    Date::setToday("2026-11-23");

    SECTION("BST index stays shallow although IDs are sequential");
    {
        FindItService s(freshDir("bst"));
        s.loadAll();
        for (int i = 0; i < 60; ++i) { int id = 0; s.registerItem(mk("LOST", ("Item" + std::to_string(i)).c_str(), "Other", "Red", "thing", "Library", "2026-11-20", "Z"), "", id); }
        CHECK(s.index().size() == 60); CHECK(s.index().height() <= 14);      // a plain chain would be 60
        consistent(s);
    }

    SECTION("Registration, validation and private clues");
    {
        FindItService s(freshDir("reg"));
        LoadReport rep = s.loadAll();
        CHECK(rep.filesMissing == 4);                                  // missing files handled
        int lid = 0, fid = 0, x = 0;
        CHECK(s.registerItem(mk("LOST", "Wallet", "Personal Belongings", "Black", "Black leather wallet", "Cafeteria", "2026-11-20", "Ayesha"), "", lid).ok);
        CHECK(lid == 101);
        CHECK(s.registerItem(mk("FOUND", "Leather Wallet", "personal belongings", "Black", "Black wallet on a table", "Near Cafeteria", "2026-11-20", "Imran"), "cut inside flap", fid).ok);
        CHECK(fid == 102);
        CHECK(!s.registerItem(mk("FOUND", "", "Other", "Red", "d", "Library", "2026-11-20", "A"), "x", x).ok);                    // empty name
        CHECK(!s.registerItem(mk("LOST", "Pen", "Other", "Red", "d", "Library", "2026-02-30", "A"), "", x).ok);                    // bad date
        CHECK(!s.registerItem(mk("LOST", "Pen", "Other", "Red", "d", "Library", "2026-12-25", "A"), "", x).ok);                    // future date
        CHECK(!s.registerItem(mk("LOST", "Pen", "Other", "Red", "d", "The Moon", "2026-11-20", "A"), "", x).ok);                   // unknown location
        CHECK(!s.registerItem(mk("LOST", "Pen", "Spaceships", "Red", "d", "Library", "2026-11-20", "A"), "", x).ok);               // bad category
        CHECK(!s.registerItem(mk("FOUND", "Pen", "Other", "Red", "d", "Library", "2026-11-20", "A"), "", x).ok);                   // found without private clues
        CHECK(!s.registerItem(mk("LOST", "Wallet", "Personal Belongings", "Black", "Black leather wallet", "Cafeteria", "2026-11-20", "ayesha"), "", x).ok);   // duplicate
        CHECK(s.items().count() == 2 && s.index().size() == 2);
        std::string clues;
        CHECK(!s.getPrivateClues(fid, clues));                         // not logged in
        CHECK(!s.updateStatus(fid, "UNCLAIMED").ok);                    // admin operations are gated
        CHECK(!s.adminLogin("wrong")); CHECK(s.adminLogin("admin123"));
        CHECK(s.getPrivateClues(fid, clues) && clues == "cut inside flap");
        CHECK(!s.getPrivateClues(lid, clues));
        SimpleVec<MatchResult> m = s.matchesForLost(lid);
        CHECK(m.size() == 1 && m[0].foundItemId == fid && m[0].score >= 80);
        CHECK(s.matchesForFound(fid).size() == 1);
        SimpleVec<int> ids = s.searchItems("name", "wallet"); CHECK(ids.size() == 2);
        CHECK(s.searchItems("id", "F102").size() == 1); CHECK(s.searchItems("id", "999").empty());
        consistent(s);
    }

    SECTION("Claims: FIFO, approval, auto-reject, handover");
    {
        FindItService s(freshDir("claims"));
        s.loadAll(); s.adminLogin("admin123");
        int lid = 0, fid = 0, c1 = 0, c2 = 0, c3 = 0, x = 0;
        s.registerItem(mk("LOST", "Wallet", "Personal Belongings", "Black", "Black wallet", "Cafeteria", "2026-11-20", "Ayesha"), "", lid);
        s.registerItem(mk("FOUND", "Wallet", "Personal Belongings", "Black", "Black wallet", "Cafeteria", "2026-11-20", "Imran"), "library card inside", fid);
        CHECK(s.heap().contains(fid));
        CHECK(s.submitClaim(fid, lid, "Ayesha", "library card", c1).ok);
        CHECK(s.items().find(fid)->status == "CLAIM_PENDING"); CHECK(s.items().find(lid)->status == "MATCH_FOUND"); CHECK(!s.heap().contains(fid));
        CHECK(s.submitClaim(fid, 0, "Usman", "some cash", c2).ok);
        CHECK(s.submitClaim(fid, 0, "Bilal", "a photo", c3).ok);
        CHECK(!s.submitClaim(fid, 0, "usman", "again", x).ok);          // duplicate pending claim
        CHECK(!s.submitClaim(fid, 0, "Imran", "i found it", x).ok);     // finder cannot claim own item
        CHECK(!s.submitClaim(fid, lid, "Hamza", "x1x", x).ok);           // someone else's lost report
        CHECK(s.pending().size() == 3 && s.pending().positionOf(c1) == 1);
        Claim st;
        CHECK(s.claimStatusFor(c1, "AYESHA", st).ok && st.claimantAnswers.empty());   // answers never echoed
        CHECK(!s.claimStatusFor(c1, "Usman", st).ok);                                   // wrong name
        Claim d;
        CHECK(!s.decideClaim(false, "", &d).ok);                        // rejection needs a reason
        CHECK(s.decideClaim(true, "matched private notes", &d).ok && d.claimId == c1);     // FIFO: oldest first
        CHECK(s.hasApprovedClaim(fid));
        CHECK(s.decideClaim(true, "", &d).ok && d.claimId == c2 && d.status == "REJECTED");  // second approval impossible -> auto-reject
        CHECK(s.decideClaim(true, "", &d).ok && d.claimId == c3 && d.status == "REJECTED");
        CHECK(!s.decideClaim(true, "", &d).ok);                         // empty queue
        CHECK(s.items().find(fid)->status == "CLAIM_PENDING");           // reserved until handover
        consistent(s);
        CHECK(s.confirmHandover(c1).ok); CHECK(!s.confirmHandover(c1).ok); CHECK(!s.confirmHandover(c2).ok);
        CHECK(s.items().find(fid)->status == "RETURNED"); CHECK(s.items().find(lid)->status == "RECOVERED");
        CHECK(!s.submitClaim(fid, 0, "Zed", "abc", x).ok);               // item already returned
        CHECK(!s.deleteItem(fid).ok);                                    // recovery records protected
        Stats stt = s.computeStats();
        CHECK(stt.lostRecovered == 1 && stt.foundReturned == 1 && stt.claimsApproved == 1 && stt.claimsRejected == 2);
        consistent(s);
    }

    SECTION("Claim rejection releases the item");
    {
        FindItService s(freshDir("reject"));
        s.loadAll(); s.adminLogin("admin123");
        int lid = 0, fid = 0, c1 = 0;
        s.registerItem(mk("LOST", "Bag", "Bags", "Blue", "Blue bag", "Library", "2026-11-20", "Sara"), "", lid);
        s.registerItem(mk("FOUND", "Bag", "Bags", "Blue", "Blue bag", "Library", "2026-11-20", "Imran"), "red keychain", fid);
        s.submitClaim(fid, lid, "Sara", "blue", c1);
        CHECK(s.decideClaim(false, "details did not match").ok);
        CHECK(s.items().find(fid)->status == "FOUND"); CHECK(s.items().find(lid)->status == "LOST"); CHECK(s.heap().contains(fid));
        consistent(s);
    }

    SECTION("Heap prioritisation by days unclaimed");
    {
        FindItService s(freshDir("heap"));
        s.loadAll(); s.adminLogin("admin123");
        int a = 0, b = 0, c = 0;
        s.registerItem(mk("FOUND", "Umbrella", "Other", "Red", "Red umbrella", "Library", "2026-10-20", "X"), "handle initials", a);   // 34 days
        s.registerItem(mk("FOUND", "Bottle", "Other", "Green", "Green bottle", "Library", "2026-11-18", "X"), "sticker", b);            // 5 days
        s.registerItem(mk("FOUND", "Scarf", "Clothing & Accessories", "Grey", "Grey scarf", "Library", "2026-11-05", "X"), "tag", c);   // 18 days
        HeapRecord r;
        CHECK(s.heap().peekMax(r) && r.itemId == a && r.days == 34);
        PriorityHeap copy = s.heap();
        copy.extractMax(r); CHECK(r.itemId == a); copy.extractMax(r); CHECK(r.itemId == c); copy.extractMax(r); CHECK(r.itemId == b);
        CHECK(s.markOverdueUnclaimed(10).ok); CHECK(s.items().find(a)->status == "UNCLAIMED"); CHECK(s.items().find(c)->status == "UNCLAIMED"); CHECK(s.items().find(b)->status == "FOUND");
        CHECK(s.heap().size() == 3);
        CHECK(s.setReferenceDate("2026-12-01")); CHECK(s.heap().peekMax(r) && r.days == 42);
        consistent(s);
        s.setReferenceDate("2026-11-23");
    }

    SECTION("Undo: add, update, edit, delete");
    {
        FindItService s(freshDir("undo"));
        s.loadAll(); s.adminLogin("admin123");
        int f = 0;
        CHECK(!s.undoLast().ok);                                        // empty stack
        s.registerItem(mk("FOUND", "Keys", "Keys", "Silver", "Three keys", "Library", "2026-11-10", "X"), "red tag", f);
        CHECK(s.undoStack().size() == 1);
        CHECK(s.updateStatus(f, "UNCLAIMED").ok); CHECK(s.items().find(f)->status == "UNCLAIMED");
        CHECK(!s.updateStatus(f, "RETURNED").ok);                       // not a manual transition
        CHECK(s.undoLast().ok); CHECK(s.items().find(f)->status == "FOUND");              // update undone
        Item e = *s.items().find(f); e.colour = "Gold";
        CHECK(s.editItem(f, e).ok); CHECK(s.items().find(f)->colour == "Gold");
        CHECK(s.undoLast().ok); CHECK(s.items().find(f)->colour == "Silver");              // edit undone
        CHECK(s.deleteItem(f).ok); CHECK(s.findItem(f) == nullptr); CHECK(!s.heap().contains(f)); consistent(s);
        CHECK(s.undoLast().ok); CHECK(s.findItem(f) != nullptr); CHECK(s.heap().contains(f));   // delete undone: list, BST, heap
        std::string cl; CHECK(s.getPrivateClues(f, cl) && cl == "red tag");                       // private clues restored
        consistent(s);
        CHECK(s.undoLast().ok); CHECK(s.findItem(f) == nullptr); CHECK(s.items().count() == 0);   // add undone
        CHECK(s.index().size() == 0 && s.heap().isEmpty());
        CHECK(!s.undoLast().ok);
        consistent(s);
        // stale undo is refused instead of corrupting state
        int f2 = 0, l2 = 0, cid = 0;
        s.registerItem(mk("LOST", "Bag", "Bags", "Blue", "Blue bag", "Library", "2026-11-20", "Sara"), "", l2);
        s.registerItem(mk("FOUND", "Bag", "Bags", "Blue", "Blue bag", "Library", "2026-11-20", "Imran"), "tag", f2);
        s.updateStatus(f2, "IN_CUSTODY");
        s.submitClaim(f2, l2, "Sara", "blue strap", cid);                // changes f2 after the status update
        CHECK(!s.undoLast().ok);                                         // the update can no longer be reversed safely
        CHECK(s.items().find(f2)->status == "CLAIM_PENDING");
        consistent(s);
    }

    SECTION("Persistence across restarts");
    {
        std::string dir = freshDir("persist");
        int lid = 0, fid = 0, c1 = 0, c2 = 0;
        {
            FindItService s(dir); s.loadAll(); s.adminLogin("admin123");
            s.registerItem(mk("LOST", "Wallet", "Personal Belongings", "Black", "Black wallet, pipes | and\nnewlines", "Cafeteria", "2026-11-20", "Ayesha"), "", lid);
            s.registerItem(mk("FOUND", "Wallet", "Personal Belongings", "Black", "Black wallet", "Cafeteria", "2026-11-20", "Imran"), "cut | inside", fid);
            s.submitClaim(fid, lid, "Ayesha", "cut inside", c1);
            s.submitClaim(fid, 0, "Usman", "cash", c2);
            s.deleteItem(lid);                                           // refused (claim references it) -> still stored
        }
        {
            FindItService s(dir);
            LoadReport rep = s.loadAll();
            CHECK(rep.itemsLoaded == 2 && rep.claimsLoaded == 2 && rep.itemsSkipped == 0);
            CHECK(s.items().count() == 2); CHECK(s.pending().size() == 2);
            CHECK(s.items().find(lid)->description == "Black wallet, pipes | and\nnewlines");
            CHECK(s.items().find(fid)->status == "CLAIM_PENDING");
            Claim c; CHECK(s.pending().front(c) && c.claimId == c1);     // FIFO order survives the restart
            s.adminLogin("admin123");
            std::string cl; CHECK(s.getPrivateClues(fid, cl) && cl == "cut | inside");
            CHECK(s.history().size() >= 4);
            int nid = 0;
            s.registerItem(mk("LOST", "Pen", "Other", "Red", "Red pen", "Library", "2026-11-21", "Z"), "", nid);
            CHECK(nid == 103);                                           // ID counter persisted
            consistent(s);
        }
        {   // IDs are never reused even after deleting the newest record
            FindItService s(dir); s.loadAll(); s.adminLogin("admin123");
            s.deleteItem(103);
            int nid = 0; s.registerItem(mk("LOST", "Pen", "Other", "Blue", "Blue pen", "Library", "2026-11-21", "Z"), "", nid);
            CHECK(nid == 104);
        }
        {
            FindItService s(dir); s.loadAll(); CHECK(s.nextItemId() == 105);
        }
    }

    SECTION("Malformed and partial files");
    {
        std::string dir = freshDir("bad");
        fs::create_directories(dir);
        {
            std::ofstream f(dir + "/items.csv");
            f << "id|type|name|category|colour|description|location|date|status|reporter\n"
              << "101|LOST|Wallet|Personal Belongings|Black|Black wallet|Cafeteria|2026-11-20|LOST|Ayesha\n"
              << "garbage line without enough fields\n"
              << "abc|LOST|Wallet|Other|Black|d|Library|2026-11-20|LOST|X\n"
              << "103|LOST|Pen|Other|Black|d|Library|2026-99-99|LOST|X\n"
              << "104|FOUND|Pen|Other|Black|d|Library|2026-11-20|LOST|X\n"
              << "101|LOST|Duplicate|Other|Black|d|Library|2026-11-20|LOST|X\n"
              << "105|FOUND|Pen|Other|Black|d|Library|2026-11-20|FOUND|Imran\n";
            std::ofstream c(dir + "/claims.csv");
            c << "claimId|foundItemId|lostItemId|claimant|submittedDate|status|decisionNote|claimantAnswers|handoverDate\n"
              << "1|105|0|Zed|2026-11-21|PENDING||cash|\n" << "2|999|0|Ghost|2026-11-21|PENDING||x|\n" << "bad|row\n";
            std::ofstream p(dir + "/private_details.csv");
            p << "foundId|clues\n" << "105|blue tag\n" << "777|orphan\n";
        }
        FindItService s(dir);
        LoadReport rep = s.loadAll();
        CHECK(rep.itemsLoaded == 2); CHECK(rep.itemsSkipped >= 4);
        CHECK(rep.claimsLoaded == 1 && rep.claimsSkipped == 2);
        CHECK(rep.privateLoaded == 1 && rep.privateSkipped == 1);
        CHECK(s.items().find(105)->status == "CLAIM_PENDING");           // repaired to agree with the pending claim
        consistent(s);
        CHECK(fs::exists(dir + "/rejected_records.log"));
    }
    return testSummary("workflow_tests");
}
