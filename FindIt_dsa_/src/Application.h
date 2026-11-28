// Application.h - FILE 4 of 4: console layer (input helpers, ASCII graph visualiser, menus).
#ifndef FINDIT_APPLICATION_H
#define FINDIT_APPLICATION_H
#include <string>
using namespace std;
#include "DataStructures.h"
#include "CampusGraph.h"
#include "Services.h"

// ======================================================================================
// Console - safe input helpers
// ======================================================================================

// Console.h - safe console input helpers (every function copes with bad input and with end-of-input).

namespace Console {
bool eof();                                                     // true once stdin is exhausted
string readLine(const string& prompt);                // trimmed line ("" on EOF)
string readRequired(const string& prompt, size_t maxLen = 80);  // re-asks until non-empty
string readOptional(const string& prompt);
int readInt(const string& prompt, int lo, int hi);          // re-asks until valid; -1 on EOF
int readItemId(const string& prompt);                       // accepts "L101", "f102" or "101"; 0 on EOF/blank
string readDate(const string& prompt, const string& defaultDate); // YYYY-MM-DD, Enter = default
bool confirm(const string& prompt);                         // y/n, false on EOF
void banner(const string& title);
void line(char c = '-', int n = 60);
}

// ======================================================================================
// GraphVisualizer - ASCII campus graph and live algorithm views
// ======================================================================================

// GraphVisualizer.h - console (ASCII) drawing of the campus graph and live view of BFS / DFS / Dijkstra.
// Uses only standard C++ plus (on Windows) Sleep(), system("cls") and ANSI colours. It is a RouteObserver: the
// real algorithms in CampusGraph call onStep() after every operation with their ACTUAL stack / queue / heap.

struct VizSettings {
    bool colors;      // ANSI colours on/off
    bool stepMode;    // true = press Enter for every operation, false = automatic animation
    int delayMs;      // pause between operations in automatic mode
    VizSettings() : colors(true), stepMode(true), delayMs(700) {}
};

class GraphVisualizer : public RouteObserver {
public:
    static const int CANVAS_W = 95;
    static const int CANVAS_H = 17;

    GraphVisualizer(const CampusGraph& graph, const VizSettings& settings);
    static bool enableAnsiColors();                       // Windows: switch on ANSI support; true if colours work

    string render(const RouteSnapshot* snap) const;       // one complete frame (map + legend + panels) as text
    void showStatic() const;                              // prints the plain campus map and legend
    void onStep(const RouteSnapshot& snap) override;      // draws a frame, then waits (Enter or delay)
    bool wasStopped() const { return quiet_; }            // user pressed q (or input ended)

    string selfCheck() const;                             // "" when the layout is valid (no overlaps, all walkways drawn)
    int drawnEdgeCount() const;

private:
    struct Cell { char ch; int sty; };
    struct EdgeSlot { int a, b, def; };

    const CampusGraph& g_;
    VizSettings set_;
    bool quiet_;
    bool autoRest_;
    SimpleVec<int> nodeX_, nodeY_;                        // fixed box position per location (-1 = no position)
    int defA_[15], defB_[15];                             // vertex indices of each layout polyline (-1 = unknown name)

    void buildCanvas(Cell* cv, const RouteSnapshot* snap) const;
    int edgeState(int a, int b, const RouteSnapshot* snap) const;
    string paint(const string& text, int style) const;
    string canvasToText(const Cell* cv) const;
    string panels(const RouteSnapshot* snap) const;
    string nodeLabel(int v) const;
    string shortName(const string& full) const;
    string nodeTag(int v, const RouteSnapshot* snap) const;
    void clearScreen() const;
    void pause(int ms) const;
};

// ======================================================================================
// FindItApplication - menus
// ======================================================================================

// FindItApplication.h - menu-driven console front end. Contains NO business rules: it collects input,
// calls FindItService and prints the results.

class FindItApplication {
public:
    explicit FindItApplication(const string& dataDir);
    int run();

private:
    FindItService svc_;
    VizSettings viz_;                 // colours / animation speed for the ASCII graph views

    void showMenu() const;
    bool requireAdmin();
    static void report(const Result& r);

    // student portal
    void reportItem(bool lost);
    void searchMenu();
    void viewMatches();
    void submitClaim();
    void checkClaimStatus();

    // administrator portal
    void viewAll(bool lost);
    void reviewClaims();
    void processClaims();
    void viewUnclaimed();
    void prioritizeUnclaimed();
    void findById();
    void campusRoutes();
    void statisticsAndLab();
    void transactionHistory();
    void undoLast();

    // helpers
    string pickCategory() const;
    string pickLocation() const;
    int pickVertex(const string& prompt) const;
    // campus routes (menu 14)
    bool pickStartAndDestination(int& start, int& dest) const;
    void printRoute(const PathResult& p) const;
    void routeBfs() const;
    void routeDfs() const;
    void routeDijkstra() const;
    void routeCompare() const;
    void routeConnectivity() const;
    // ASCII graph visualisation (menu 14, options 8-12)
    void showAsciiMap();
    void visualizeRoute(int kind);    // 1 = DFS, 2 = BFS, 3 = Dijkstra
    void vizSettings();
    void printMatches(const SimpleVec<MatchResult>& m, bool forLost, bool withBreakdown, int maxShown) const;
    void showFrontClaim();
    void itemActions(int id);
    void printAvailableFound() const;
    void printReminderReport() const;

    // statistics + algorithm lab
    void showStatistics() const;
    void searchLab() const;
    void sortLab() const;
    void recursionLab() const;
    void bstLab() const;
    void heapDemo() const;
    void queueStackView() const;
};

#endif
