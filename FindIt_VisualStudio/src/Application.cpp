// Application.cpp - FILE 4 of 4: implementation of the console layer, the menus, the Algorithm Lab and main().
#define _CRT_SECURE_NO_WARNINGS
#include <cstdlib>
#include <cstring>
#include <iostream>
#include "Application.h"
// Windows only: Sleep(), console colour support. Included AFTER our own headers so its macros cannot interfere with them.
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <unistd.h>
#endif
using namespace std;

// ======================================================================================
// Console - implementation
// ======================================================================================

namespace {
bool g_eof = false;
}

namespace Console {

bool eof() { return g_eof; }

string readLine(const string& prompt) {
    if (g_eof) return "";
    cout << prompt << flush;
    string s;
    if (!getline(cin, s)) { g_eof = true; cout << "\n"; return ""; }
    return util::trim(s);
}

string readRequired(const string& prompt, size_t maxLen) {
    for (;;) {
        string s = readLine(prompt);
        if (g_eof) return "";
        if (s.empty()) { cout << "  ! This field is required.\n"; continue; }
        if (s.size() > maxLen) { cout << "  ! Too long (max " << maxLen << " characters).\n"; continue; }
        return s;
    }
}

string readOptional(const string& prompt) { return readLine(prompt); }

int readInt(const string& prompt, int lo, int hi) {
    for (;;) {
        string s = readLine(prompt);
        if (g_eof) return -1;
        int v;
        if (util::parseInt(s, v) && v >= lo && v <= hi) return v;
        cout << "  ! Please enter a number between " << lo << " and " << hi << ".\n";
    }
}

int readItemId(const string& prompt) {
    for (;;) {
        string s = readLine(prompt);
        if (g_eof || s.empty()) return 0;
        int id = ItemRules::parseItemRef(s);
        if (id > 0) return id;
        cout << "  ! Enter an ID such as L101, F102 or 102 (blank to cancel).\n";
    }
}

string readDate(const string& prompt, const string& defaultDate) {
    for (;;) {
        string s = readLine(prompt + " [Enter = " + defaultDate + "]: ");
        if (g_eof) return "";
        if (s.empty()) return defaultDate;
        if (Date::isValid(s)) return s;
        cout << "  ! Use the format YYYY-MM-DD (a real calendar date).\n";
    }
}

bool confirm(const string& prompt) {
    for (;;) {
        string s = util::toLower(readLine(prompt + " (y/n): "));
        if (g_eof) return false;
        if (s == "y" || s == "yes") return true;
        if (s == "n" || s == "no") return false;
        cout << "  ! Please answer y or n.\n";
    }
}

void line(char c, int n) { cout << util::repeat(c, n) << "\n"; }

void banner(const string& title) {
    cout << "\n";
    line('=', 60);
    cout << "  " << title << "\n";
    line('=', 60);
}

} // namespace Console

// ======================================================================================
// GraphVisualizer - implementation
// ======================================================================================

// GraphVisualizer.cpp - ASCII drawing of the campus graph and step-by-step / animated algorithm views.

namespace {

const int BOX_W = 15;      // node box: 15 columns x 3 rows (13 characters of text inside)
const int BOX_H = 3;

// Fixed coordinates (top-left corner of each box) on a 95 x 17 character canvas.
struct NodePos { const char* name; int x, y; };
const NodePos NODE_POS[10] = {
    {"Parking Area", 1, 0},       {"Main Gate", 25, 0},     {"Academic Block A", 49, 0}, {"Academic Block B", 73, 0},
    {"Student Center", 25, 6},    {"Cafeteria", 49, 6},     {"Library", 73, 6},
    {"Sports Complex", 1, 12},    {"Auditorium", 49, 12},   {"Laboratory", 73, 12}};

// Each walkway is an orthogonal polyline (fixed coordinates) plus the position of its weight label.
// lc = 1: label centred on (lx,ly) with a space on each side; lc = 0: label starts at (lx,ly).
// The WEIGHT shown is always read from the real graph (CampusGraph::edgeWeight), never hard-coded here.
struct EdgeDef { const char* a; const char* b; int n; int x[4]; int y[4]; int lx, ly, lc; };
const EdgeDef DEFS[15] = {
    {"Parking Area", "Main Gate", 2, {16, 24, 0, 0}, {1, 1, 0, 0}, 20, 1, 1},
    {"Main Gate", "Academic Block A", 2, {40, 48, 0, 0}, {1, 1, 0, 0}, 44, 1, 1},
    {"Academic Block A", "Academic Block B", 2, {64, 72, 0, 0}, {1, 1, 0, 0}, 68, 1, 1},
    {"Main Gate", "Student Center", 2, {32, 32, 0, 0}, {3, 5, 0, 0}, 34, 4, 0},
    {"Parking Area", "Student Center", 3, {11, 11, 24, 0}, {3, 7, 7, 0}, 17, 7, 1},
    {"Parking Area", "Sports Complex", 2, {5, 5, 0, 0}, {3, 11, 0, 0}, 7, 7, 0},
    {"Student Center", "Cafeteria", 2, {40, 48, 0, 0}, {7, 7, 0, 0}, 44, 7, 1},
    {"Cafeteria", "Academic Block A", 2, {56, 56, 0, 0}, {3, 5, 0, 0}, 53, 4, 0},
    {"Cafeteria", "Library", 2, {64, 72, 0, 0}, {7, 7, 0, 0}, 68, 7, 1},
    {"Academic Block A", "Library", 4, {60, 60, 76, 76}, {3, 4, 4, 5}, 68, 4, 1},
    {"Library", "Academic Block B", 2, {80, 80, 0, 0}, {3, 5, 0, 0}, 82, 4, 0},
    {"Academic Block B", "Laboratory", 4, {88, 91, 91, 88}, {1, 1, 13, 13}, 93, 7, 0},
    {"Laboratory", "Auditorium", 2, {64, 72, 0, 0}, {13, 13, 0, 0}, 68, 13, 1},
    {"Sports Complex", "Laboratory", 4, {8, 8, 80, 80}, {15, 16, 16, 15}, 44, 16, 1},
    {"Student Center", "Auditorium", 3, {32, 32, 48, 0}, {9, 13, 13, 0}, 40, 13, 1}};

// style numbers -> ANSI colour codes
enum { ST_DEFAULT = 0, ST_EDGE, ST_TREE, ST_EXAM, ST_PATH, ST_NODE_UN, ST_NODE_FR, ST_NODE_VIS, ST_NODE_CUR, ST_NODE_PATH,
       ST_WEIGHT, ST_WEIGHT_HI, ST_LEVEL0 };
const char* ANSI[] = {"0", "90", "32", "1;35", "1;36", "90", "33", "32", "1;37;41", "1;30;46", "37", "1;33",
                      "32", "36", "34", "35", "94", "92"};

bool onPath(const RouteSnapshot* s, int v) {
    if (!s) return false;
    for (int i = 0; i < s->path.size(); ++i) if (s->path[i] == v) return true;
    return false;
}

}

GraphVisualizer::GraphVisualizer(const CampusGraph& graph, const VizSettings& settings)
    : g_(graph), set_(settings), quiet_(false), autoRest_(false) {
    for (int v = 0; v < g_.vertexCount(); ++v) { nodeX_.push_back(-1); nodeY_.push_back(-1); }
    for (int i = 0; i < 10; ++i) {
        int v = g_.findVertex(NODE_POS[i].name);
        if (v >= 0) { nodeX_[v] = NODE_POS[i].x; nodeY_[v] = NODE_POS[i].y; }
    }
    for (int d = 0; d < 15; ++d) { defA_[d] = g_.findVertex(DEFS[d].a); defB_[d] = g_.findVertex(DEFS[d].b); }
}

bool GraphVisualizer::enableAnsiColors() {
#ifdef _WIN32
    HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD mode = 0;
    if (h == INVALID_HANDLE_VALUE || !GetConsoleMode(h, &mode)) return false;
    return SetConsoleMode(h, mode | 0x0004) != 0;          // ENABLE_VIRTUAL_TERMINAL_PROCESSING
#else
    return true;
#endif
}

void GraphVisualizer::clearScreen() const {
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[H";
#endif
}

void GraphVisualizer::pause(int ms) const {
#ifdef _WIN32
    Sleep(static_cast<DWORD>(ms));
#else
    usleep(static_cast<useconds_t>(ms) * 1000);
#endif
}

string GraphVisualizer::paint(const string& text, int style) const {
    if (!set_.colors || style <= 0) return text;
    return string("\033[") + ANSI[style] + "m" + text + "\033[0m";
}

int GraphVisualizer::drawnEdgeCount() const {
    int c = 0;
    for (int d = 0; d < 15; ++d) if (defA_[d] >= 0 && defB_[d] >= 0 && g_.edgeWeight(defA_[d], defB_[d]) > 0) ++c;
    return c;
}

// ------------------------------------------------------------------ labels
string GraphVisualizer::shortName(const string& full) const {
    string s = full;
    size_t p;
    if (s.rfind("Academic ", 0) == 0) s = s.substr(9);
    if ((p = s.find(" Complex")) != string::npos) s.erase(p, 8);
    if ((p = s.find(" Area")) != string::npos) s.erase(p, 5);
    if ((p = s.find("Center")) != string::npos) s.replace(p, 6, "Ctr");
    return s;
}

string GraphVisualizer::nodeLabel(int v) const {
    string l = to_string(v + 1) + " " + shortName(g_.name(v));
    return l.size() > 13 ? l.substr(0, 13) : l;
}

// Small text written on the bottom border of a box: DFS visit number, BFS level or Dijkstra distance.
string GraphVisualizer::nodeTag(int v, const RouteSnapshot* s) const {
    if (!s || s->n != g_.vertexCount()) return "";
    if (s->algorithm == "DFS") {
        for (int i = 0; i < s->order.size(); ++i) if (s->order[i] == v) return "#" + to_string(i + 1);
    } else if (s->algorithm == "BFS") {
        if (s->level.size() > v && s->level[v] >= 0) return "L" + to_string(s->level[v]);
    } else if (s->dist.size() > v && s->dist[v] < CampusGraph::INF) {
        return "d=" + to_string(s->dist[v]) + (s->state[v] == 2 ? "*" : "") + (s->updated == v ? "^" : "");
    }
    return "";
}

int GraphVisualizer::edgeState(int a, int b, const RouteSnapshot* s) const {
    if (!s) return 0;
    for (int i = 0; i + 1 < s->path.size(); ++i)
        if ((s->path[i] == a && s->path[i + 1] == b) || (s->path[i] == b && s->path[i + 1] == a)) return 3;   // final route
    if ((s->edgeFrom == a && s->edgeTo == b) || (s->edgeFrom == b && s->edgeTo == a)) return 2;               // examined now
    if (s->parent.size() == g_.vertexCount() && s->state.size() == g_.vertexCount()) {
        if (s->parent[b] == a && s->state[b] > 0) return 1;                                                    // selected (tree) edge
        if (s->parent[a] == b && s->state[a] > 0) return 1;
    }
    return 0;
}

// ------------------------------------------------------------------ canvas
void GraphVisualizer::buildCanvas(Cell* cv, const RouteSnapshot* snap) const {
    const int W = CANVAS_W, H = CANVAS_H;
    for (int i = 0; i < W * H; ++i) { cv[i].ch = ' '; cv[i].sty = 0; }
    struct Put {
        Cell* cv;
        void operator()(int x, int y, char ch, int sty) const {
            if (x < 0 || x >= CANVAS_W || y < 0 || y >= CANVAS_H) return;
            cv[y * CANVAS_W + x].ch = ch;
            cv[y * CANVAS_W + x].sty = sty;
        }
    } put = {cv};

    // 1. walkways (edges), weights read from the real graph
    for (int d = 0; d < 15; ++d) {
        int a = defA_[d], b = defB_[d];
        if (a < 0 || b < 0) continue;
        int w = g_.edgeWeight(a, b);
        if (w <= 0) continue;
        int st = edgeState(a, b, snap);
        char hc = "-=*#"[st], vc = "|!*#"[st];
        int sty = st == 0 ? ST_EDGE : (st == 1 ? ST_TREE : (st == 2 ? ST_EXAM : ST_PATH));
        const EdgeDef& e = DEFS[d];
        for (int k = 0; k + 1 < e.n; ++k) {
            int x0 = e.x[k], y0 = e.y[k], x1 = e.x[k + 1], y1 = e.y[k + 1];
            if (y0 == y1) { for (int x = (x0 < x1 ? x0 : x1); x <= (x0 < x1 ? x1 : x0); ++x) put(x, y0, hc, sty); }
            else          { for (int y = (y0 < y1 ? y0 : y1); y <= (y0 < y1 ? y1 : y0); ++y) put(x0, y, vc, sty); }
        }
        for (int k = 1; k + 1 < e.n; ++k) put(e.x[k], e.y[k], '+', sty);          // bends
        string num = to_string(w);
        string text = e.lc ? " " + num + " " : num;
        int sx = e.lc ? e.lx - static_cast<int>(text.size()) / 2 : e.lx;
        int lsty = st == 0 ? ST_WEIGHT : (st == 3 ? ST_PATH : ST_WEIGHT_HI);
        for (size_t i = 0; i < text.size(); ++i) put(sx + static_cast<int>(i), e.ly, text[i], lsty);
    }

    // 2. locations (boxes) drawn last so they are always on top
    bool haveSnap = snap && snap->n == g_.vertexCount() && snap->state.size() == g_.vertexCount();
    for (int v = 0; v < g_.vertexCount(); ++v) {
        int x0 = nodeX_[v], y0 = nodeY_[v];
        if (x0 < 0) continue;
        int stt = haveSnap ? snap->state[v] : 0;
        char hc, vc, cc;
        int sty;
        if (onPath(snap, v)) { hc = vc = cc = '#'; sty = ST_NODE_PATH; }
        else if (haveSnap && snap->current == v) { hc = vc = cc = '*'; sty = ST_NODE_CUR; }
        else if (stt == 2) {
            hc = '='; vc = '|'; cc = '+';
            sty = (snap->algorithm == "BFS" && snap->level.size() > v && snap->level[v] >= 0) ? ST_LEVEL0 + snap->level[v] % 6 : ST_NODE_VIS;
        }
        else if (stt == 1) { hc = '.'; vc = ':'; cc = '.'; sty = ST_NODE_FR; }
        else { hc = '-'; vc = '|'; cc = '+'; sty = ST_NODE_UN; }
        for (int dx = 0; dx < BOX_W; ++dx) { put(x0 + dx, y0, hc, sty); put(x0 + dx, y0 + 2, hc, sty); }
        put(x0, y0, cc, sty); put(x0 + BOX_W - 1, y0, cc, sty); put(x0, y0 + 2, cc, sty); put(x0 + BOX_W - 1, y0 + 2, cc, sty);
        put(x0, y0 + 1, vc, sty); put(x0 + BOX_W - 1, y0 + 1, vc, sty);
        string lab = nodeLabel(v);
        int lx = x0 + 1 + (13 - static_cast<int>(lab.size())) / 2;
        for (int dx = 1; dx < BOX_W - 1; ++dx) put(x0 + dx, y0 + 1, ' ', sty);
        for (size_t i = 0; i < lab.size(); ++i) put(lx + static_cast<int>(i), y0 + 1, lab[i], sty);
        string tag = nodeTag(v, snap);
        if (!tag.empty()) {
            tag = " " + tag + " ";
            int tx = x0 + 1 + (13 - static_cast<int>(tag.size())) / 2;
            for (size_t i = 0; i < tag.size(); ++i) put(tx + static_cast<int>(i), y0 + 2, tag[i], haveSnap && snap->updated == v ? ST_WEIGHT_HI : sty);
        }
    }
}

string GraphVisualizer::canvasToText(const Cell* cv) const {
    string out;
    for (int y = 0; y < CANVAS_H; ++y) {
        int last = CANVAS_W - 1;
        while (last >= 0 && cv[y * CANVAS_W + last].ch == ' ') --last;      // trim trailing blanks
        int cur = 0;
        for (int x = 0; x <= last; ++x) {
            const Cell& c = cv[y * CANVAS_W + x];
            if (set_.colors && c.sty != cur) {
                out += c.sty <= 0 ? string("\033[0m") : string("\033[") + ANSI[c.sty] + "m";
                cur = c.sty;
            }
            out += c.ch;
        }
        if (set_.colors && cur != 0) out += "\033[0m";
        out += "\n";
    }
    return out;
}

// ------------------------------------------------------------------ panels under the map
// Wraps `items` over at most `maxLines` lines. Width is measured on the plain text; styles[i] (0 = none) adds colour.
static string wrapItems(const string& prefix, const SimpleVec<string>& items, const SimpleVec<int>& styles, const string& sep,
                        size_t width, int maxLines, bool colors) {
    SimpleVec<string> lines;
    string cur = prefix;
    size_t visible = prefix.size();
    bool first = true;
    for (int i = 0; i < items.size(); ++i) {
        string piece = items[i];
        if (colors && i < styles.size() && styles[i] > 0) piece = string("\033[") + ANSI[styles[i]] + "m" + items[i] + "\033[0m";
        size_t add = items[i].size() + (first ? 0 : sep.size());
        if (!first && visible + add > width) {
            lines.push_back(cur);
            cur = string(prefix.size(), ' ');
            visible = prefix.size();
            first = true;
            add = items[i].size();
        }
        if (!first) cur += sep;
        cur += piece;
        visible += add;
        first = false;
    }
    lines.push_back(cur);
    string out;
    for (int i = 0; i < lines.size() && i < maxLines; ++i) out += lines[i] + "\n";
    if (lines.size() > maxLines) out.insert(out.size() - 1, " ...");
    return out;
}

string GraphVisualizer::panels(const RouteSnapshot* snap) const {
    StringBuilder out;
    out << " Node border: *current  =finished  .:waiting  -unvisited  #final route   Edge: -- normal  == selected  ** examined  ## route\n";
    if (!snap) {
        out << " Number in a box = location number in the menus; number on a line = walkway distance (units).\n";
        return out.str();
    }
    out << " Tag under a box: #n = DFS visit order, Ln = BFS level, d=x = Dijkstra distance (* final, ^ just updated)\n";
    const bool col = set_.colors;
    SimpleVec<string> items;
    SimpleVec<int> styles;
    SimpleVec<int> noStyle;

    string op = ">> " + snap->operation;
    while (op.size() > 118) { out << paint(op.substr(0, 118), ST_WEIGHT_HI) << "\n"; op = "   " + op.substr(118); }
    out << paint(op, ST_WEIGHT_HI) << "\n";

    if (snap->algorithm == "DFS") {
        for (int i = 0; i < snap->structure.size(); ++i) items.push_back(g_.name(snap->structure[i]) + (i + 1 == snap->structure.size() ? " <-TOP" : ""));
        if (items.empty()) items.push_back("(empty)");
        out << wrapItems(" STACK (bottom -> top): ", items, noStyle, " > ", 112, 2, col);
        items.clear();
        for (int i = 0; i < snap->order.size(); ++i) items.push_back(g_.name(snap->order[i]));
        out << " Visited: " << snap->order.size() << " of " << snap->n << "\n";
        out << wrapItems(" Traversal order: ", items, noStyle, " -> ", 112, 2, col);
    } else if (snap->algorithm == "BFS") {
        for (int i = 0; i < snap->structure.size(); ++i) items.push_back(g_.name(snap->structure[i]));
        if (items.empty()) items.push_back("(empty)");
        out << wrapItems(" QUEUE (front -> rear): ", items, noStyle, " | ", 112, 2, col);
        items.clear();
        int maxL = -1;
        for (int i = 0; i < snap->level.size(); ++i) if (snap->level[i] > maxL) maxL = snap->level[i];
        for (int L = 0; L <= maxL; ++L) {
            string s = "L" + to_string(L) + ": ";
            bool any = false;
            for (int v = 0; v < snap->level.size(); ++v)
                if (snap->level[v] == L) { s += (any ? ", " : "") + g_.name(v); any = true; }
            items.push_back(s);
        }
        out << wrapItems(" Levels: ", items, noStyle, "   ", 112, 2, col);
        items.clear();
        for (int i = 0; i < snap->order.size(); ++i) items.push_back(g_.name(snap->order[i]));
        if (items.empty()) items.push_back("(none yet)");
        out << wrapItems(" Dequeued (visited) order: ", items, noStyle, " -> ", 112, 1, col);
    } else {
        for (int v = 0; v < snap->dist.size(); ++v) {
            string d = snap->dist[v] >= CampusGraph::INF ? "INF" : to_string(snap->dist[v]);
            items.push_back(to_string(v + 1) + " " + shortName(g_.name(v)) + "=" + d + (snap->state[v] == 2 ? "*" : "") + (snap->updated == v ? "^" : ""));
            styles.push_back(snap->updated == v ? ST_WEIGHT_HI : (snap->state[v] == 2 ? ST_NODE_VIS : 0));
        }
        out << wrapItems(" Distances: ", items, styles, "  ", 112, 2, col);
        items.clear();
        for (int i = 0; i < snap->structure.size(); ++i)
            items.push_back("(" + g_.name(snap->structure[i]) + ", " + to_string(snap->structureKeys[i]) + ")");
        if (items.empty()) items.push_back("(empty)");
        out << wrapItems(" PRIORITY QUEUE (heap array): ", items, noStyle, " ", 112, 2, col);
        items.clear();
        for (int i = 0; i < snap->order.size(); ++i) items.push_back(g_.name(snap->order[i]));
        if (items.empty()) items.push_back("(none yet)");
        out << wrapItems(" Settled order: ", items, noStyle, " -> ", 112, 1, col);
    }
    if (snap->finished && snap->algorithm != "DFS") {
        if (snap->path.size() > 1) {
            int dist = 0;
            string r;
            for (int i = 0; i < snap->path.size(); ++i) {
                r += (i ? " -> " : "") + g_.name(snap->path[i]);
                if (i) dist += g_.edgeWeight(snap->path[i - 1], snap->path[i]);
            }
            out << paint(" ROUTE: " + r + "   walkways: " + to_string(snap->path.size() - 1) + "   distance: " + to_string(dist) + " units", ST_PATH) << "\n";
        } else out << paint(" No route exists between the chosen locations.", ST_EXAM) << "\n";
    }
    return out.str();
}

string GraphVisualizer::render(const RouteSnapshot* snap) const {
    Cell cv[CANVAS_W * CANVAS_H];
    buildCanvas(cv, snap);
    string title;
    if (!snap) title = "  FINDIT CAMPUS MAP (ASCII)";
    else {
        string full = snap->algorithm == "DFS" ? "DFS VISUALIZATION (Depth First Search)"
                    : snap->algorithm == "BFS" ? "BFS VISUALIZATION (Breadth First Search)" : "DIJKSTRA VISUALIZATION (shortest distance)";
        title = "  " + full + "   Step " + to_string(snap->step) + "   Start: " + g_.name(snap->source);
        if (snap->target >= 0) title += "   Destination: " + g_.name(snap->target);
    }
    return paint(title, ST_WEIGHT_HI) + "\n" + canvasToText(cv) + panels(snap);
}

void GraphVisualizer::showStatic() const { cout << "\n" << render(nullptr); }

// ------------------------------------------------------------------ observer: draw, then wait
void GraphVisualizer::onStep(const RouteSnapshot& s) {
    if (quiet_) return;                           // user quit: let the algorithm finish silently
    clearScreen();
    cout << render(&s);
    if (set_.stepMode && !autoRest_) {
        string in = util::toLower(Console::readLine(s.finished ? " Finished. Press Enter to return to the menu... "
                                                               : " [Enter] next step   a = auto-play   q = quit > "));
        if (Console::eof() || in == "q") { quiet_ = true; return; }
        if (in == "a" && !s.finished) autoRest_ = true;
    } else if (s.finished) {
        string in = Console::readLine(" Finished. Press Enter to return to the menu... ");
    } else {
        cout << " (automatic animation - " << set_.delayMs << " ms per step)\n" << flush;
        pause(set_.delayMs);
    }
}

// ------------------------------------------------------------------ layout self-check
string GraphVisualizer::selfCheck() const {
    StringBuilder bad;
    int problems = 0;
    int owner[CANVAS_W * CANVAS_H];
    for (int i = 0; i < CANVAS_W * CANVAS_H; ++i) owner[i] = -1;
    auto problem = [&](const string& m) { bad << (problems ? "; " : "") << m; ++problems; };
    auto claim = [&](int x, int y, int who, const string& what) {
        if (x < 0 || x >= CANVAS_W || y < 0 || y >= CANVAS_H) { problem(what + " is outside the canvas"); return; }
        int& o = owner[y * CANVAS_W + x];
        if (o != -1 && o != who) problem(what + " overlaps another drawing at (" + to_string(x) + "," + to_string(y) + ")");
        o = who;
    };
    for (int v = 0; v < g_.vertexCount(); ++v) {
        if (nodeX_[v] < 0) { problem("location '" + g_.name(v) + "' has no fixed position"); continue; }
        for (int dx = 0; dx < BOX_W; ++dx) for (int dy = 0; dy < BOX_H; ++dy) claim(nodeX_[v] + dx, nodeY_[v] + dy, 100 + v, "box of " + g_.name(v));
    }
    // every walkway of the graph must have a drawing, every drawing must be a real walkway
    for (int a = 0; a < g_.vertexCount(); ++a)
        for (int b = a + 1; b < g_.vertexCount(); ++b) {
            if (g_.edgeWeight(a, b) <= 0) continue;
            bool found = false;
            for (int d = 0; d < 15; ++d) if ((defA_[d] == a && defB_[d] == b) || (defA_[d] == b && defB_[d] == a)) found = true;
            if (!found) problem("walkway " + g_.name(a) + " - " + g_.name(b) + " is not drawn");
        }
    for (int d = 0; d < 15; ++d) {
        const EdgeDef& e = DEFS[d];
        if (defA_[d] < 0 || defB_[d] < 0) { problem(string("unknown location in layout edge ") + e.a + " - " + e.b); continue; }
        if (g_.edgeWeight(defA_[d], defB_[d]) <= 0) { problem(string("layout edge ") + e.a + " - " + e.b + " is not a walkway of the graph"); continue; }
        string nm = string("edge ") + e.a + " - " + e.b;
        for (int k = 0; k + 1 < e.n; ++k) {
            int x0 = e.x[k], y0 = e.y[k], x1 = e.x[k + 1], y1 = e.y[k + 1];
            if (x0 != x1 && y0 != y1) problem(nm + " has a diagonal segment");
            if (y0 == y1) for (int x = (x0 < x1 ? x0 : x1); x <= (x0 < x1 ? x1 : x0); ++x) claim(x, y0, d, nm);
            else for (int y = (y0 < y1 ? y0 : y1); y <= (y0 < y1 ? y1 : y0); ++y) claim(x0, y, d, nm);
        }
        // the two ends of the line must touch the borders of its two boxes (in either order)
        auto touches = [&](int px, int py, int v) {
            int bx = nodeX_[v], by = nodeY_[v];
            return (py >= by && py < by + BOX_H && (px == bx - 1 || px == bx + BOX_W)) ||
                   (px >= bx && px < bx + BOX_W && (py == by - 1 || py == by + BOX_H));
        };
        int sx0 = e.x[0], sy0 = e.y[0], sx1 = e.x[e.n - 1], sy1 = e.y[e.n - 1];
        bool ok = (touches(sx0, sy0, defA_[d]) && touches(sx1, sy1, defB_[d])) || (touches(sx0, sy0, defB_[d]) && touches(sx1, sy1, defA_[d]));
        if (!ok) problem(nm + " does not touch both of its boxes");
        string num = to_string(g_.edgeWeight(defA_[d], defB_[d]));
        string text = e.lc ? " " + num + " " : num;
        int sx = e.lc ? e.lx - static_cast<int>(text.size()) / 2 : e.lx;
        for (size_t i = 0; i < text.size(); ++i) claim(sx + static_cast<int>(i), e.ly, d, nm + " weight label");
    }
    return problems ? bad.str() : string("");
}

// ======================================================================================
// FindItApplication - menus (student + administrator portals, campus routes)
// ======================================================================================

namespace {
struct ItemByDate {
    bool operator()(const Item* a, const Item* b) const {
        long x = Date::toDayNumber(a->date), y = Date::toDayNumber(b->date);
        return x != y ? x < y : a->id < b->id;
    }
};
struct ItemById { bool operator()(const Item* a, const Item* b) const { return a->id < b->id; } };

const char* reminderLabel(int days) {
    if (days >= 30) return "30-day reminder";
    if (days >= 14) return "14-day reminder";
    if (days >= 7) return "7-day reminder";
    return "-";
}
}

FindItApplication::FindItApplication(const string& dataDir) : svc_(dataDir) {
    viz_.colors = GraphVisualizer::enableAnsiColors();   // ANSI colours only where the console supports them
}

void FindItApplication::report(const Result& r) { cout << (r.ok ? "  [OK] " : "  [FAILED] ") << r.message << "\n"; }

// ------------------------------------------------------------------ main loop
void FindItApplication::showMenu() const {
    cout << "\n==========================================\n"
              << "                 FINDIT\n"
              << "        CAMPUS LOST & FOUND SYSTEM\n"
              << "==========================================\n"
              << "  Reference date: " << Date::today() << (svc_.isAdmin() ? "   |  Admin session: ACTIVE" : "   |  Admin session: locked") << "\n\n"
              << "              STUDENT PORTAL\n\n"
              << " 1. Report a Lost Item\n 2. Report a Found Item\n 3. Search for an Item / View Available Found Items\n"
              << " 4. View Potential Matches\n 5. Submit Ownership Claim\n 6. Check Claim Status\n\n"
              << "           ADMINISTRATOR PORTAL\n\n"
              << " 7. View All Lost Items\n 8. View All Found Items\n 9. Review Ownership Claims\n"
              << "10. Approve / Reject Claims (and confirm handover)\n11. View Unclaimed Items\n12. Prioritize Unclaimed Items\n"
              << "13. Find Item by ID (details, update, delete)\n14. View Campus Routes (BFS / DFS / Dijkstra)\n"
              << "15. Recovery Statistics & Algorithm Lab\n16. View Transaction History\n17. Undo Last Operation\n\n"
              << "18. Exit\n\n";
}

int FindItApplication::run() {
    LoadReport rep = svc_.loadAll();
    cout << "\nFindIt started. Loaded " << svc_.items().count() << " item record(s), "
              << svc_.pending().size() + svc_.archive().size() << " claim record(s).\n";
    if (rep.itemsSkipped + rep.claimsSkipped + rep.privateSkipped + rep.historySkipped > 0)
        cout << "  ! Some malformed rows were skipped (see rejected_records.log).\n";
    int shown = 0;
    for (int i = 0; i < rep.warnings.size() && shown < 8; ++i, ++shown) cout << "  ! " << rep.warnings[i] << "\n";
    if (rep.warnings.size() > 8) cout << "  ! ... and " << rep.warnings.size() - 8 << " more warning(s).\n";

    for (;;) {
        showMenu();
        int choice = Console::readInt("Enter your choice: ", 1, 18);
        if (choice == -1 || choice == 18) break;
        switch (choice) {
            case 1: reportItem(true); break;
            case 2: reportItem(false); break;
            case 3: searchMenu(); break;
            case 4: viewMatches(); break;
            case 5: submitClaim(); break;
            case 6: checkClaimStatus(); break;
            case 7: viewAll(true); break;
            case 8: viewAll(false); break;
            case 9: reviewClaims(); break;
            case 10: processClaims(); break;
            case 11: viewUnclaimed(); break;
            case 12: prioritizeUnclaimed(); break;
            case 13: findById(); break;
            case 14: campusRoutes(); break;
            case 15: statisticsAndLab(); break;
            case 16: transactionHistory(); break;
            case 17: undoLast(); break;
        }
        if (Console::eof()) break;
    }
    Result s = svc_.saveAll();
    cout << (s.ok ? "\nAll records saved. Goodbye!\n" : "\nWARNING: could not save: " + s.message + "\n");
    return s.ok ? 0 : 1;
}

bool FindItApplication::requireAdmin() {
    if (svc_.isAdmin()) return true;
    cout << "\n  This section is for administrators only.\n";
    for (int attempt = 1; attempt <= 3; ++attempt) {
        string pin = Console::readLine("  Enter administrator PIN (attempt " + to_string(attempt) + "/3): ");
        if (Console::eof()) return false;
        if (svc_.adminLogin(pin)) { cout << "  Access granted.\n"; return true; }
        cout << "  ! Incorrect PIN.\n";
    }
    cout << "  Too many failed attempts - returning to the main menu.\n";
    return false;
}

// ------------------------------------------------------------------ helpers
string FindItApplication::pickCategory() const {
    cout << "  Categories:\n";
    for (int i = 0; i < ItemRules::CATEGORY_COUNT; ++i) cout << "    " << i + 1 << ". " << ItemRules::CATEGORIES[i] << "\n";
    int c = Console::readInt("  Choose category: ", 1, ItemRules::CATEGORY_COUNT);
    return c < 1 ? "" : ItemRules::CATEGORIES[c - 1];
}

string FindItApplication::pickLocation() const {
    cout << "  Campus locations:\n";
    for (int i = 0; i < svc_.graph().vertexCount(); ++i) cout << "    " << i + 1 << ". " << svc_.graph().name(i) << "\n";
    int c = Console::readInt("  Choose location: ", 1, svc_.graph().vertexCount());
    return c < 1 ? "" : svc_.graph().name(c - 1);
}

// Numbered location list (1-10); the prompt re-asks until a valid number is typed. Returns -1 at end of input.
int FindItApplication::pickVertex(const string& prompt) const {
    for (int i = 0; i < svc_.graph().vertexCount(); ++i) cout << i + 1 << ". " << svc_.graph().name(i) << "\n";
    int c = Console::readInt(prompt, 1, svc_.graph().vertexCount());
    return c < 1 ? -1 : c - 1;
}

void FindItApplication::printMatches(const SimpleVec<MatchResult>& m, bool forLost, bool withBreakdown, int maxShown) const {
    if (m.empty()) { cout << "  No potential matches found (candidates scoring below " << MatchingEngine::MIN_LISTED << "/100 are not listed).\n"; return; }
    int n = m.size() < maxShown ? m.size() : maxShown;
    for (int i = 0; i < n; ++i) {
        const MatchResult& r = m[i];
        int otherId = forLost ? r.foundItemId : r.lostItemId;
        const Item* other = svc_.items().find(otherId);
        cout << "\n  #" << i + 1 << "  Potential Match Found\n"
                  << "    Lost Item  : L" << r.lostItemId << "\n    Found Item : F" << r.foundItemId << "\n"
                  << "    Similarity Score: " << r.score << "/100\n    Confidence: " << r.confidence << "\n";
        if (other) cout << "    Candidate  : " << other->name << " | " << other->colour << " | " << other->location << " | " << other->date << " | " << other->status << "\n";
        if (withBreakdown) cout << r.explanation << "\n";
    }
    if (m.size() > n) cout << "\n  ... " << m.size() - n << " more candidate(s) not shown.\n";
    cout << "\n  NOTE: a score only suggests candidates. It is NOT proof of ownership - the administrator must verify.\n";
}

// ------------------------------------------------------------------ student portal
void FindItApplication::reportItem(bool lost) {
    Console::banner(lost ? "REPORT A LOST ITEM" : "REPORT A FOUND ITEM");
    Item it;
    it.reportType = lost ? "LOST" : "FOUND";
    it.name = Console::readRequired("  Item name (e.g. Leather Wallet): ", 60);
    if (Console::eof()) return;
    it.category = pickCategory();
    it.colour = Console::readRequired("  Colour: ", 30);
    it.description = Console::readRequired("  Public description (visible to everyone): ", 200);
    it.location = pickLocation();
    it.date = Console::readDate(lost ? "  Date lost" : "  Date found", Date::today());
    it.reporter = Console::readRequired("  Your name: ", 40);
    string clues;
    if (!lost) {
        cout << "\n  PRIVATE details are shown ONLY to the administrator and are used to verify the real owner.\n"
                  << "  Examples: scratches, stickers, engravings, contents of the bag/wallet. Do NOT repeat them in the public description.\n";
        clues = Console::readRequired("  Private identifying details: ", 200);
    }
    if (Console::eof()) return;
    int id = 0;
    Result r = svc_.registerItem(it, clues, id);
    report(r);
    if (!r.ok) return;
    cout << "\n  Looking for potential matches...\n";
    SimpleVec<MatchResult> m = lost ? svc_.matchesForLost(id) : svc_.matchesForFound(id);
    printMatches(m, lost, false, 3);
}

void FindItApplication::printAvailableFound() const {
    printItemHeader();
    int k = 0;
    for (const ItemLinkedList::Node* n = svc_.items().head(); n; n = n->next)
        if (n->data.isFound() && ItemRules::isUnclaimedEligible(n->data.status)) { printItemRow(n->data); ++k; }
    if (k == 0) cout << "  (no found items are currently available)\n";
}

void FindItApplication::searchMenu() {
    for (;;) {
        Console::banner("SEARCH FOR AN ITEM");
        cout << " 1. By ID (BST index)\n 2. By name\n 3. By category\n 4. By colour\n 5. By location\n 6. By status\n"
                  << " 7. Keyword (any field)\n 8. View available found items\n 0. Back\n";
        int c = Console::readInt("Choice: ", 0, 8);
        if (c <= 0) return;
        if (c == 8) { printAvailableFound(); continue; }
        static const char* fields[] = {"", "id", "name", "category", "colour", "location", "status", "any"};
        string term = Console::readRequired("  Search for: ", 60);
        if (Console::eof()) return;
        int cmp = 0;
        SimpleVec<int> ids = svc_.searchItems(fields[c], term, &cmp);
        if (ids.empty()) { cout << "  No matching reports (" << cmp << " comparison(s)).\n"; continue; }
        printItemHeader();
        for (int i = 0; i < ids.size(); ++i) { const Item* it = svc_.items().find(ids[i]); if (it) printItemRow(*it); }
        cout << "  " << ids.size() << " result(s); " << cmp << " comparison(s) using "
                  << (c == 1 ? "the BST index" : "a sequential scan of the linked list") << ". Private details are never shown here.\n";
    }
}

void FindItApplication::viewMatches() {
    Console::banner("VIEW POTENTIAL MATCHES");
    cout << " 1. Find found-items that may match MY LOST report\n 2. Find lost reports that may match a FOUND item\n 0. Back\n";
    int c = Console::readInt("Choice: ", 0, 2);
    if (c <= 0) return;
    int id = Console::readItemId(c == 1 ? "  Your lost report ID (e.g. L101): " : "  Found item ID (e.g. F102): ");
    if (id == 0) return;
    const Item* it = svc_.items().find(id);
    if (!it || it->isLost() != (c == 1)) { cout << "  [FAILED] No " << (c == 1 ? "LOST" : "FOUND") << " report with that ID.\n"; return; }
    cout << "\n  Matching against " << it->displayId() << " (" << it->name << ", " << it->colour << ", " << it->location << ", " << it->date << ")\n";
    SimpleVec<MatchResult> m = (c == 1) ? svc_.matchesForLost(id) : svc_.matchesForFound(id);
    printMatches(m, c == 1, true, 10);
}

void FindItApplication::submitClaim() {
    Console::banner("SUBMIT OWNERSHIP CLAIM");
    cout << "  Available found items:\n";
    printAvailableFound();
    int fid = Console::readItemId("\n  Found item ID you are claiming (e.g. F102, blank to cancel): ");
    if (fid == 0) return;
    const Item* f = svc_.items().find(fid);
    if (!f || !f->isFound()) { cout << "  [FAILED] No FOUND report with that ID.\n"; return; }
    cout << "\n  Public details of the item:\n";
    printItemDetails(*f);
    int lid = Console::readItemId("\n  Your LOST report ID for this item (Enter to skip): ");
    string name = Console::readRequired("  Your name: ", 40);
    cout << "  Describe identifying details only the owner would know (marks, stickers, contents...).\n"
              << "  These will be compared by an administrator with private notes you cannot see.\n";
    string answers = Console::readRequired("  Your identifying details: ", 200);
    if (Console::eof()) return;
    int cid = 0;
    Result r = svc_.submitClaim(fid, lid, name, answers, cid);
    report(r);
    if (r.ok) cout << "  Keep your claim number C" << cid << " and your name to check the status later (menu 6).\n";
}

void FindItApplication::checkClaimStatus() {
    Console::banner("CHECK CLAIM STATUS");
    int cid = Console::readInt("  Claim number (digits only, e.g. 1): ", 1, 999999);
    if (cid < 1) return;
    string name = Console::readRequired("  Name used on the claim: ", 40);
    if (Console::eof()) return;
    Claim c;
    Result r = svc_.claimStatusFor(cid, name, c);
    if (!r.ok) { report(r); return; }
    cout << "  Claim C" << c.claimId << " for item F" << c.foundItemId << " submitted " << c.submittedDate << "\n  Status: " << c.status << "\n";
    int pos = svc_.pending().positionOf(cid);
    if (pos > 0) cout << "  Queue position: " << pos << " of " << svc_.pending().size() << " (claims are processed first-in, first-out)\n";
    if (!c.decisionNote.empty()) cout << "  Administrator note: " << c.decisionNote << "\n";
    if (c.status == ClaimStatus::APPROVED) cout << (c.handoverDate.empty() ? "  Next step: collect the item from the lost-and-found office.\n" : "  Item handed over on " + c.handoverDate + ".\n");
}

// ------------------------------------------------------------------ administrator portal
void FindItApplication::viewAll(bool lost) {
    if (!requireAdmin()) return;
    Console::banner(lost ? "ALL LOST ITEMS" : "ALL FOUND ITEMS");
    cout << " 1. Insertion order (linked list traversal)\n 2. Sorted by date (merge sort)\n 3. Sorted by ID descending (merge sort)\n";
    int c = Console::readInt("Choice: ", 1, 3);
    if (c < 1) return;
    SimpleVec<const Item*> v;
    for (const ItemLinkedList::Node* n = svc_.items().head(); n; n = n->next) if (n->data.isLost() == lost) v.push_back(&n->data);
    if (v.empty()) { cout << "  (no records)\n"; return; }
    SortStats st;
    if (c == 2) mergeSort(v.data(), v.size(), ItemByDate(), st);
    else if (c == 3) { mergeSort(v.data(), v.size(), ItemById(), st); for (int i = 0, j = v.size() - 1; i < j; ++i, --j) { const Item* t = v[i]; v[i] = v[j]; v[j] = t; } }
    printItemHeader();
    for (int i = 0; i < v.size(); ++i) printItemRow(*v[i]);
    cout << "  " << v.size() << " record(s)";
    if (c != 1) cout << "  | merge sort: " << st.comparisons << " comparisons, " << st.swaps << " moves";
    cout << "\n";
}

void FindItApplication::showFrontClaim() {
    Claim c;
    if (!svc_.pending().front(c)) { cout << "  (the claim queue is empty)\n"; return; }
    const Item* f = svc_.items().find(c.foundItemId);
    cout << "\n  FRONT OF QUEUE - Claim C" << c.claimId << " by " << c.claimant << " (submitted " << c.submittedDate << ")\n";
    if (f) { cout << "  --- Found item (public) ---\n"; printItemDetails(*f); }
    string clues;
    if (svc_.getPrivateClues(c.foundItemId, clues)) cout << "  --- PRIVATE clues recorded by the finder (admin only) ---\n    " << clues << "\n";
    cout << "  --- What the claimant says identifies the item ---\n    " << c.claimantAnswers << "\n";
    if (c.lostItemId) {
        const Item* l = svc_.items().find(c.lostItemId);
        if (l && f) {
            MatchResult m = svc_.engine().score(*l, *f);
            cout << "  --- Linked lost report " << l->displayId() << " ('" << l->name << "', " << l->colour << ", " << l->location << ", " << l->date << ") ---\n"
                      << "    Match score " << m.score << "/100 (" << m.confidence << ") - advisory only, ownership must still be verified.\n";
        }
    }
    if (f && svc_.hasApprovedClaim(f->id)) cout << "  ! Another claim for this item was already approved - this claim will be auto-rejected.\n";
}

void FindItApplication::reviewClaims() {
    if (!requireAdmin()) return;
    Console::banner("REVIEW OWNERSHIP CLAIMS");
    cout << "  Pending claims in FIFO order (front = oldest):\n";
    svc_.pending().displayAll();
    showFrontClaim();
    bool any = false;
    for (int i = 0; i < svc_.archive().size(); ++i) {
        const Claim& c = svc_.archive()[i];
        if (c.status == ClaimStatus::APPROVED && c.handoverDate.empty()) {
            if (!any) cout << "\n  Approved claims awaiting handover:\n";
            any = true;
            cout << "    C" << c.claimId << " -> F" << c.foundItemId << " for " << c.claimant << "\n";
        }
    }
}

void FindItApplication::processClaims() {
    if (!requireAdmin()) return;
    for (;;) {
        Console::banner("APPROVE / REJECT CLAIMS");
        cout << "  " << svc_.pending().size() << " pending claim(s).\n 1. Process the next claim (front of queue)\n 2. Confirm handover of an approved claim\n 0. Back\n";
        int c = Console::readInt("Choice: ", 0, 2);
        if (c <= 0) return;
        if (c == 1) {
            if (svc_.pending().isEmpty()) { cout << "  The queue is empty - nothing to process.\n"; continue; }
            showFrontClaim();
            cout << "\n 1. Approve   2. Reject   0. Cancel (claim stays at the front)\n";
            int d = Console::readInt("Decision: ", 0, 2);
            if (d <= 0) continue;
            string note = Console::readOptional(d == 1 ? "  Note (optional, visible to the claimant): " : "  Reason for rejection (visible to the claimant - do NOT reveal private clues): ");
            if (Console::eof()) return;
            Claim decided;
            Result r = svc_.decideClaim(d == 1, note, &decided);
            report(r);
            if (r.ok && decided.status == ClaimStatus::APPROVED && Console::confirm("  Hand the item over to the claimant now?"))
                report(svc_.confirmHandover(decided.claimId));
        } else {
            bool any = false;
            for (int i = 0; i < svc_.archive().size(); ++i) {
                const Claim& cl = svc_.archive()[i];
                if (cl.status == ClaimStatus::APPROVED && cl.handoverDate.empty()) { any = true; cout << "    C" << cl.claimId << " -> F" << cl.foundItemId << " for " << cl.claimant << "\n"; }
            }
            if (!any) { cout << "  No approved claims are waiting for handover.\n"; continue; }
            int cid = Console::readInt("  Claim number to hand over: ", 1, 999999);
            if (cid > 0) report(svc_.confirmHandover(cid));
        }
        if (Console::eof()) return;
    }
}

void FindItApplication::viewUnclaimed() {
    if (!requireAdmin()) return;
    Console::banner("UNCLAIMED FOUND ITEMS (oldest first)");
    SimpleVec<const Item*> v;
    for (const ItemLinkedList::Node* n = svc_.items().head(); n; n = n->next)
        if (n->data.isFound() && ItemRules::isUnclaimedEligible(n->data.status)) v.push_back(&n->data);
    if (v.empty()) { cout << "  (no unclaimed found items)\n"; return; }
    SortStats st;
    mergeSort(v.data(), v.size(), ItemByDate(), st);
    cout << util::padRight("ID", 7) << util::padRight("Name", 22) << util::padRight("Location", 19) << util::padRight("Found", 12)
              << util::padRight("Days", 6) << util::padRight("Status", 12) << "Reminder\n" << util::repeat('-', 96) << "\n";
    for (int i = 0; i < v.size(); ++i) {
        int d = svc_.daysUnclaimed(*v[i]);
        cout << util::padRight(v[i]->displayId(), 7) << util::padRight(v[i]->name, 22) << util::padRight(v[i]->location, 19)
                  << util::padRight(v[i]->date, 12) << util::padRight(to_string(d), 6) << util::padRight(v[i]->status, 12) << reminderLabel(d) << "\n";
    }
    cout << "  " << v.size() << " item(s). Sorted with merge sort (" << st.comparisons << " comparisons).\n";
}

void FindItApplication::printReminderReport() const {
    for (int t = 2; t >= 0; --t) {
        int th = FindItService::REMINDER_DAYS[t];
        cout << "  Waiting >= " << th << " days:";
        int k = 0;
        for (const ItemLinkedList::Node* n = svc_.items().head(); n; n = n->next)
            if (n->data.isFound() && ItemRules::isUnclaimedEligible(n->data.status) && svc_.daysUnclaimed(n->data) >= th) { cout << " " << n->data.displayId() << "(" << svc_.daysUnclaimed(n->data) << "d)"; ++k; }
        cout << (k ? "" : " none") << "\n";
    }
}

void FindItApplication::prioritizeUnclaimed() {
    if (!requireAdmin()) return;
    for (;;) {
        Console::banner("PRIORITIZE UNCLAIMED ITEMS (Max Heap)");
        cout << "  Reference date: " << Date::today() << "   | items in heap: " << svc_.heap().size() << "\n"
                  << " 1. Show items in priority order (repeated extract-max on a copy of the heap)\n 2. Peek at the highest-priority item\n"
                  << " 3. Show the heap structure (array + levels)\n 4. Reminder report (7 / 14 / 30 days)\n"
                  << " 5. Mark items waiting >= N days as UNCLAIMED\n 6. Change the reference date (demo)\n 7. About Min Heap deadline prioritisation\n 0. Back\n";
        int c = Console::readInt("Choice: ", 0, 7);
        if (c <= 0) return;
        if (c == 1) {
            if (svc_.heap().isEmpty()) { cout << "  (heap is empty)\n"; continue; }
            PriorityHeap copy = svc_.heap();          // work on a copy so the live heap is untouched
            HeapRecord r;
            int rank = 1;
            cout << util::padRight("Rank", 6) << util::padRight("ID", 7) << util::padRight("Name", 22) << util::padRight("Days waiting", 14) << "Location\n" << util::repeat('-', 70) << "\n";
            while (copy.extractMax(r)) {
                const Item* it = svc_.items().find(r.itemId);
                cout << util::padRight(to_string(rank++), 6) << util::padRight("F" + to_string(r.itemId), 7)
                          << util::padRight(it ? it->name : "?", 22) << util::padRight(to_string(r.days), 14) << (it ? it->location : "") << "\n";
            }
        } else if (c == 2) {
            HeapRecord r;
            if (!svc_.heap().peekMax(r)) { cout << "  (heap is empty)\n"; continue; }
            const Item* it = svc_.items().find(r.itemId);
            cout << "  Highest priority: F" << r.itemId << " waiting " << r.days << " day(s)\n";
            if (it) printItemDetails(*it);
        } else if (c == 3) {
            svc_.heap().display();
        } else if (c == 4) {
            printReminderReport();
        } else if (c == 5) {
            int n = Console::readInt("  Mark items waiting at least how many days (1-3650)? ", 1, 3650);
            if (n > 0) report(svc_.markOverdueUnclaimed(n));
        } else if (c == 6) {
            string d = Console::readDate("  New reference date", Date::today());
            if (!Console::eof() && svc_.setReferenceDate(d)) cout << "  [OK] Reference date is now " << d << "; heap priorities rebuilt (Floyd build, O(n)).\n";
        } else {
            cout << "  A Min Heap would keep the SMALLEST key at the root. If each found item had a hand-in DEADLINE\n"
                      << "  (e.g. the date it must be sent to storage), a Min Heap on the deadline date would surface the item\n"
                      << "  whose deadline comes first. FindIt instead uses a MAX heap on 'days unclaimed', because the policy\n"
                      << "  here is 'longest-waiting first'. Only the comparator changes: HigherDaysFirst -> EarlierDeadlineFirst.\n";
        }
        if (Console::eof()) return;
    }
}

void FindItApplication::itemActions(int id) {
    for (;;) {
        Item* it = svc_.findItem(id);
        if (!it) return;
        cout << "\n 1. Update status\n 2. Edit details\n 3. Delete this record\n 4. Show potential matches\n 0. Back\n";
        int c = Console::readInt("Choice: ", 0, 4);
        if (c <= 0) return;
        if (c == 1) {
            cout << "  Current status: " << it->status << "\n  Allowed manual changes: "
                      << (it->isLost() ? "CLOSED" : "FOUND, IN_CUSTODY, UNCLAIMED") << "\n";
            string s = Console::readRequired("  New status: ", 20);
            if (!Console::eof()) report(svc_.updateStatus(id, s));
        } else if (c == 2) {
            Item e = *it;
            string v;
            cout << "  (press Enter to keep the current value)\n";
            v = Console::readOptional("  Name [" + it->name + "]: "); if (!v.empty()) e.name = v;
            cout << "  Category now: " << it->category << "\n";
            v = Console::readOptional("  Change category? (y/n): ");
            if (util::toLower(v) == "y") e.category = pickCategory();
            v = Console::readOptional("  Colour [" + it->colour + "]: "); if (!v.empty()) e.colour = v;
            v = Console::readOptional("  Description [" + it->description + "]: "); if (!v.empty()) e.description = v;
            v = Console::readOptional("  Change location? (y/n) [" + it->location + "]: ");
            if (util::toLower(v) == "y") e.location = pickLocation();
            v = Console::readOptional("  Date [" + it->date + "]: "); if (!v.empty()) e.date = v;
            if (!Console::eof()) report(svc_.editItem(id, e));
        } else if (c == 3) {
            if (Console::confirm("  Delete " + it->displayId() + " (" + it->name + ")?")) { report(svc_.deleteItem(id)); return; }
        } else {
            SimpleVec<MatchResult> m = it->isLost() ? svc_.matchesForLost(id) : svc_.matchesForFound(id);
            printMatches(m, it->isLost(), true, 5);
        }
        if (Console::eof()) return;
    }
}

void FindItApplication::findById() {
    if (!requireAdmin()) return;
    Console::banner("FIND ITEM BY ID");
    int id = Console::readItemId("  Item ID (e.g. L101, F102 or 102): ");
    if (id == 0) return;
    int bstCmp = 0, listCmp = 0;
    Item* it = svc_.findItem(id, &bstCmp);
    svc_.items().find(id, &listCmp);
    if (!it) { cout << "  [FAILED] No item with ID " << id << ". (BST: " << bstCmp << " comparison(s); linked list: " << listCmp << ")\n"; return; }
    printItemDetails(*it);
    string clues;
    if (it->isFound() && svc_.getPrivateClues(id, clues)) cout << "  PRIVATE clues (admin only): " << clues << "\n";
    cout << "  Lookup cost: BST index " << bstCmp << " comparison(s) vs sequential list scan " << listCmp << " comparison(s)  (BST height " << svc_.index().height() << ", " << svc_.index().size() << " nodes)\n";
    itemActions(id);
}

// ------------------------------------------------------------------ campus routes (menu 14)
bool FindItApplication::pickStartAndDestination(int& start, int& dest) const {
    cout << "\nSelect starting location:\n";
    start = pickVertex("Choose: ");
    if (start < 0) return false;
    cout << "\nSelect destination:\n";
    dest = pickVertex("Choose: ");
    return dest >= 0;
}

// Prints "A -> B -> C", the number of walkways and the total walking distance of a route.
void FindItApplication::printRoute(const PathResult& p) const {
    cout << svc_.graph().pathToString(p) << "\n\nTotal walkways: " << p.hops << "\nTotal distance: " << p.totalDistance << " units\n";
}

void FindItApplication::routeBfs() const {
    const CampusGraph& g = svc_.graph();
    int s, t;
    if (!pickStartAndDestination(s, t)) return;
    cout << "\nBFS SHORTEST ROUTE (FEWEST WALKWAYS)\n\n";
    if (s == t) { cout << "Start and destination are the same location (" << g.name(s) << ").\nTotal walkways: 0\nTotal distance: 0 units\n"; return; }
    SimpleVec<int> order;
    PathResult p;
    g.bfs(s, t, order, &p, false);
    if (!p.reachable) { cout << "No route exists from " << g.name(s) << " to " << g.name(t) << ".\n"; return; }
    printRoute(p);
    cout << "\nBFS visiting order: ";
    for (int i = 0; i < order.size(); ++i) cout << (i ? ", " : "") << g.name(order[i]);
    cout << "\nNote: BFS minimises the NUMBER of walkways and ignores their lengths. Use Dijkstra (option 5) for the shortest distance.\n";
}

void FindItApplication::routeDfs() const {
    const CampusGraph& g = svc_.graph();
    cout << "\nSelect starting location:\n";
    int s = pickVertex("Choose: ");
    if (s < 0) return;
    cout << "\nDFS EXPLORATION (REACHABLE LOCATIONS) from " << g.name(s) << "\n\n";
    SimpleVec<int> order;
    g.dfs(s, order, true);                       // recursive; the trace shows every visit, skip and backtrack
    cout << "\nTraversal order: ";
    for (int i = 0; i < order.size(); ++i) cout << (i ? " -> " : "") << g.name(order[i]);
    cout << "\n\nTotal reachable locations: " << order.size() << " of " << g.vertexCount() << " (each visited exactly once)\n"
         << "Note: DFS explores as deep as possible before backtracking. It is an exploration algorithm, NOT a shortest-path algorithm.\n";
}

void FindItApplication::routeDijkstra() const {
    const CampusGraph& g = svc_.graph();
    int s, t;
    if (!pickStartAndDestination(s, t)) return;
    cout << "\nDIJKSTRA SHORTEST ROUTE (MINIMUM WALKING DISTANCE)\n";
    if (s == t) { cout << "\nStart and destination are the same location (" << g.name(s) << ").\nTotal walkways: 0\nTotal distance: 0 units\n"; return; }
    cout << "(distances marked * are final; INF = not reached yet)\n\n";
    PathResult p;
    g.dijkstra(s, t, p, true);                   // min-heap + predecessor tracking, step-by-step trace
    cout << "\n";
    if (!p.reachable) { cout << "No route exists from " << g.name(s) << " to " << g.name(t) << ".\n"; return; }
    cout << "Shortest route: ";
    printRoute(p);
}

void FindItApplication::routeCompare() const {
    const CampusGraph& g = svc_.graph();
    int s, t;
    if (!pickStartAndDestination(s, t)) return;
    cout << "\nCOMPARE BFS, DFS AND DIJKSTRA: " << g.name(s) << " to " << g.name(t) << "\n";
    if (s == t) { cout << "\nStart and destination are the same location, so every algorithm gives 0 walkways and 0 units.\n"; return; }
    SimpleVec<int> order;
    PathResult bfsP, dfsP, dijP;
    g.bfs(s, t, order, &bfsP, false);
    cout << "\n1) BFS (fewest walkways)\n";
    if (bfsP.reachable) { cout << "   Route: "; printRoute(bfsP); } else cout << "   No route exists.\n";
    g.dfsRoute(s, t, order, dfsP, false);
    cout << "\n2) DFS (explores deeply, no guarantee of an optimal route)\n   Traversal order: ";
    for (int i = 0; i < order.size(); ++i) cout << (i ? " -> " : "") << g.name(order[i]);
    if (dfsP.reachable) { cout << "\n   DFS route found to the destination: "; printRoute(dfsP); }
    else cout << "\n   DFS did not reach the destination.\n";
    g.dijkstra(s, t, dijP, false);
    cout << "\n3) Dijkstra (minimum total distance)\n";
    if (dijP.reachable) { cout << "   Route: "; printRoute(dijP); } else cout << "   No route exists.\n";
    if (!bfsP.reachable || !dijP.reachable) { cout << "\nThe destination cannot be reached from the start location.\n"; return; }
    cout << "\nSummary\n  " << util::padRight("Algorithm", 12) << util::padRight("Walkways", 10) << "Distance\n"
         << "  " << util::padRight("BFS", 12) << util::padRight(to_string(bfsP.hops), 10) << bfsP.totalDistance << " units\n"
         << "  " << util::padRight("DFS", 12) << util::padRight(dfsP.reachable ? to_string(dfsP.hops) : "-", 10) << (dfsP.reachable ? to_string(dfsP.totalDistance) + " units" : "-") << "\n"
         << "  " << util::padRight("Dijkstra", 12) << util::padRight(to_string(dijP.hops), 10) << dijP.totalDistance << " units\n"
         << "\nWhat the results mean:\n"
         << "  - BFS found the route with the fewest walkways (" << bfsP.hops << ")"
         << (bfsP.totalDistance > dijP.totalDistance ? ", but it is " + to_string(bfsP.totalDistance - dijP.totalDistance) + " units longer than the shortest walk." : (bfsP.totalDistance == dijP.totalDistance ? "; here it is also the shortest walk." : "."))
         << "\n  - DFS went as deep as it could first; its route" << (dfsP.reachable ? " (" + to_string(dfsP.hops) + " walkways, " + to_string(dfsP.totalDistance) + " units)" : "") << " is simply the first one it found, so it can be long.\n"
         << "  - Dijkstra found the minimum total walking distance (" << dijP.totalDistance << " units) using " << dijP.hops << " walkway(s).\n";
}

void FindItApplication::routeConnectivity() const {
    const CampusGraph& g = svc_.graph();
    SimpleVec<int> unreachable;
    int reach = g.reachableFrom(0, unreachable);   // walkways are two-way, so one start is enough
    cout << "\nCONNECTIVITY CHECK (starting from " << g.name(0) << ")\n\n"
         << "Graph connected: " << (unreachable.empty() ? "YES - every location can reach every other location" : "NO") << "\n"
         << "Reachable locations: " << reach << " of " << g.vertexCount() << "\n";
    if (!unreachable.empty()) {
        cout << "Disconnected locations: ";
        for (int i = 0; i < unreachable.size(); ++i) cout << (i ? ", " : "") << g.name(unreachable[i]);
        cout << "\n";
    }
    cout << "Connected components: " << g.componentCount() << "\n";
}

// ------------------------------------------------------------------ ASCII graph visualisation
void FindItApplication::showAsciiMap() {
    GraphVisualizer vz(svc_.graph(), viz_);
    vz.showStatic();
    string problems = vz.selfCheck();
    cout << "\n" << vz.drawnEdgeCount() << " of " << svc_.graph().edgeCount() << " walkways drawn"
         << (problems.empty() ? "." : "  (layout warning: " + problems + ")") << "\n";
}

void FindItApplication::vizSettings() {
    cout << "\nVISUALIZATION SETTINGS\n\nColours are currently " << (viz_.colors ? "ON" : "OFF") << ".\n"
         << "1. Colours ON (needs a console with ANSI support, e.g. Windows 10+)\n2. Colours OFF (plain ASCII markers only)\n0. Back\n";
    int c = Console::readInt("Choose: ", 0, 2);
    if (c == 1) { viz_.colors = GraphVisualizer::enableAnsiColors(); if (!viz_.colors) cout << "This console does not support colours - they stay OFF.\n"; }
    else if (c == 2) viz_.colors = false;
}

// Runs the REAL algorithm from CampusGraph with a GraphVisualizer attached as observer.
void FindItApplication::visualizeRoute(int kind) {
    const CampusGraph& g = svc_.graph();
    int s = -1, t = -1;
    if (kind == 1) {
        cout << "\nSelect starting location:\n";
        s = pickVertex("Choose: ");
        if (s < 0) return;
    } else {
        if (!pickStartAndDestination(s, t)) return;
        if (s == t) { cout << "\nStart and destination are the same location (" << g.name(s) << "): 0 walkways, 0 units.\n"; return; }
    }
    cout << "\nAnimation mode:\n1. Step-by-step (press Enter for every operation)\n2. Automatic animation\n";
    int mode = Console::readInt("Choose: ", 1, 2);
    if (mode < 1) return;
    VizSettings vs = viz_;
    vs.stepMode = (mode == 1);
    if (mode == 2) {
        int d = Console::readInt("Delay per operation in milliseconds (100-3000): ", 100, 3000);
        if (d < 1) return;
        vs.delayMs = d;
    }
    GraphVisualizer vz(g, vs);
    SimpleVec<int> order;
    PathResult p;
    if (kind == 1) g.dfs(s, order, false, &vz);
    else if (kind == 2) g.bfs(s, t, order, &p, false, &vz);
    else g.dijkstra(s, t, p, false, &vz);

    cout << "\n" << (kind == 1 ? "DFS RESULT" : kind == 2 ? "BFS RESULT (FEWEST WALKWAYS)" : "DIJKSTRA RESULT (SHORTEST DISTANCE)") << "\n";
    if (vz.wasStopped()) cout << "(visualisation stopped - the algorithm still ran to completion)\n";
    if (kind == 1) {
        cout << "Traversal order: ";
        for (int i = 0; i < order.size(); ++i) cout << (i ? " -> " : "") << g.name(order[i]);
        cout << "\nTotal reachable locations: " << order.size() << " of " << g.vertexCount() << "\n";
    } else if (!p.reachable) {
        cout << "No route exists from " << g.name(s) << " to " << g.name(t) << ".\n";
    } else {
        printRoute(p);
    }
}

void FindItApplication::campusRoutes() {
    if (!requireAdmin()) return;
    const CampusGraph& g = svc_.graph();
    for (;;) {
        Console::banner("CAMPUS ROUTES");
        cout << " 1. Show adjacency list\n 2. Show the neighbours of a location\n 3. BFS - route with the fewest walkways\n"
             << " 4. DFS - explore everything reachable from a location\n 5. Dijkstra - shortest walking distance (step by step)\n"
             << " 6. Compare BFS, DFS and Dijkstra for two locations\n 7. Connectivity check\n"
             << " 8. ASCII campus map (static graph)\n 9. Visualize DFS (stack)\n10. Visualize BFS (queue, levels, route)\n"
             << "11. Visualize Dijkstra (priority queue, distances)\n12. Visualization settings (colours)\n 0. Back\n";
        int c = Console::readInt("Choice: ", 0, 12);
        if (c <= 0) return;
        switch (c) {
            case 1: g.displayAdjacency(); break;
            case 2: {
                cout << "\nSelect location:\n";
                int v = pickVertex("Choose: ");
                if (v < 0) return;
                cout << "\n";
                g.displayNeighbors(v);
                break;
            }
            case 3: routeBfs(); break;
            case 4: routeDfs(); break;
            case 5: routeDijkstra(); break;
            case 6: routeCompare(); break;
            case 7: routeConnectivity(); break;
            case 8: showAsciiMap(); break;
            case 9: visualizeRoute(1); break;
            case 10: visualizeRoute(2); break;
            case 11: visualizeRoute(3); break;
            case 12: vizSettings(); break;
        }
        if (Console::eof()) return;
    }
}

void FindItApplication::transactionHistory() {
    if (!requireAdmin()) return;
    Console::banner("TRANSACTION HISTORY");
    const SimpleVec<HistoryEntry>& h = svc_.history();
    if (h.empty()) { cout << "  (no recorded actions yet)\n"; return; }
    int n = Console::readInt("  How many of the latest entries to show (0 = all, " + to_string(h.size()) + " recorded)? ", 0, 100000);
    if (n < 0) return;
    int start = (n == 0 || n >= h.size()) ? 0 : h.size() - n;
    cout << util::padRight("Seq", 6) << util::padRight("Timestamp", 21) << util::padRight("Action", 22) << util::padRight("Target", 8) << "Detail\n" << util::repeat('-', 100) << "\n";
    for (int i = start; i < h.size(); ++i)
        cout << util::padRight(to_string(h[i].seq), 6) << util::padRight(h[i].timestamp, 21) << util::padRight(h[i].action, 22)
                  << util::padRight(to_string(h[i].targetId), 8) << h[i].detail << "\n";
}

void FindItApplication::undoLast() {
    if (!requireAdmin()) return;
    Console::banner("UNDO LAST OPERATION");
    Operation op;
    if (!svc_.undoStack().peek(op)) { cout << "  Nothing to undo - the undo stack is empty.\n"; return; }
    cout << "  Undo stack (top = most recent):\n";
    svc_.undoStack().display();
    cout << "\n  Latest supported operation: " << UndoStack::describe(op) << "\n";
    if (Console::confirm("  Undo it?")) report(svc_.undoLast());
}

// ======================================================================================
// Statistics and Algorithm Lab
// ======================================================================================

// AlgorithmLab.cpp - statistics and the Algorithm Lab submenu (part of FindItApplication).

namespace {
struct IntLess { bool operator()(int a, int b) const { return a < b; } };
struct ItemByDateLab {
    bool operator()(const Item* a, const Item* b) const {
        long x = Date::toDayNumber(a->date), y = Date::toDayNumber(b->date);
        return x != y ? x < y : a->id < b->id;
    }
};
struct ItemByIdLab { bool operator()(const Item* a, const Item* b) const { return a->id < b->id; } };

void printSortRow(const char* name, const SortStats& s) {
    cout << "  " << util::padRight(name, 16) << util::padRight(to_string(s.comparisons), 14)
              << util::padRight(to_string(s.swaps), 14) << s.micros << " us\n";
}
}

void FindItApplication::statisticsAndLab() {
    if (!requireAdmin()) return;
    for (;;) {
        Console::banner("RECOVERY STATISTICS & ALGORITHM LAB");
        cout << " 1. Recovery statistics\n 2. Benchmark suite (100 / 500 / 1000 / 5000 records)\n"
                  << " 3. Search lab: Linear vs Binary vs BST on live data\n 4. Sorting lab: Bubble vs Selection vs Merge on live records\n"
                  << " 5. Recursion lab: traced recursive BST + linked-list traversal\n 6. BST lab: traversals, tree picture, skewed-tree demo\n"
                  << " 7. Heap lab: traced insert / extract on sample data\n 8. Queue and Stack view (claims queue, undo stack)\n"
                  << " 9. Consistency check (list / BST / heap / claims)\n 0. Back\n";
        int c = Console::readInt("Choice: ", 0, 9);
        if (c <= 0) return;
        switch (c) {
            case 1: showStatistics(); break;
            case 2: Benchmark::runAll(cout); break;
            case 3: searchLab(); break;
            case 4: sortLab(); break;
            case 5: recursionLab(); break;
            case 6: bstLab(); break;
            case 7: heapDemo(); break;
            case 8: queueStackView(); break;
            case 9: report(svc_.verifyConsistency()); break;
        }
        if (Console::eof()) return;
    }
}

void FindItApplication::showStatistics() const {
    Stats s = svc_.computeStats();
    cout << "\n  Lost reports      : " << s.totalLost << " (open " << s.openLost << ", recovered " << s.lostRecovered << ")\n"
              << "  Found reports     : " << s.totalFound << " (open " << s.openFound << ", returned " << s.foundReturned << ")\n"
              << "  Claims            : " << s.claimsTotal << " (pending " << s.claimsPending << ", approved " << s.claimsApproved << ", rejected " << s.claimsRejected << ")\n"
              << "  Potential matches : " << s.highMatches << " high, " << s.mediumMatches << " medium (open lost vs open found)\n"
              << "  Recovery rate     : " << static_cast<int>(s.recoveryRate * 10 + 0.5) / 10.0 << "% of lost reports recovered\n";
    cout << "  Most common lost locations :";
    for (int i = 0; i < s.lostLocations.size() && i < 3; ++i) cout << " " << s.lostLocations[i].name << " (" << s.lostLocations[i].count << ")";
    cout << "\n  Most common lost categories:";
    for (int i = 0; i < s.lostCategories.size() && i < 3; ++i) cout << " " << s.lostCategories[i].name << " (" << s.lostCategories[i].count << ")";
    cout << "\n";
}

void FindItApplication::searchLab() const {
    int n = svc_.items().count();
    if (n == 0) { cout << "  (no records to search)\n"; return; }
    int* ids = new int[n];
    int k = 0;
    for (const ItemLinkedList::Node* p = svc_.items().head(); p; p = p->next) ids[k++] = p->data.id;
    Benchmark::shuffleInts(ids, n, 99u);                    // an UNSORTED collection
    int target = Console::readItemId("  ID to look for (e.g. 103): ");
    if (target == 0) { delete[] ids; return; }
    long lin = 0, bin = 0, sortCmp = 0;
    int idx = Search::linearSearchInt(ids, n, target, lin);
    cout << "\n  Unsorted array of " << n << " IDs. Linear search: " << (idx >= 0 ? "found at index " + to_string(idx) : string("not found")) << " after " << lin << " comparison(s)  [O(n)]\n";
    cout << "  Binary search on the SAME unsorted array (wrong!): ";
    int wrong = Search::binarySearchInt(ids, n, target, bin);
    cout << (wrong >= 0 ? "found" : "NOT found") << " in " << bin << " comparison(s)"
              << ((wrong >= 0) == (idx >= 0) ? " (lucky agreement)" : "  <- binary search needs sorted data, so it can miss items that exist") << "\n";
    SortStats st;
    mergeSort(ids, n, IntLess(), st);
    sortCmp = st.comparisons;
    cout << "  Sorted with merge sort first (" << sortCmp << " comparisons). Binary search trace:\n";
    int good = Search::binarySearchInt(ids, n, target, bin, true);
    cout << "  Binary search: " << (good >= 0 ? "found" : "not found") << " after " << bin << " comparison(s)  [O(log n)]\n";
    int bstCmp = 0, listCmp = 0;
    svc_.index().search(target, &bstCmp);
    svc_.items().find(target, &listCmp);
    cout << "  BST index lookup: " << bstCmp << " comparison(s) (height " << svc_.index().height() << ");  linked-list scan: " << listCmp << " comparison(s)\n";
    delete[] ids;
}

void FindItApplication::sortLab() const {
    SimpleVec<const Item*> base;
    for (const ItemLinkedList::Node* p = svc_.items().head(); p; p = p->next) base.push_back(&p->data);
    int n = base.size();
    if (n < 2) { cout << "  (need at least 2 records)\n"; return; }
    // shuffle so the order is not already sorted by ID
    unsigned s = 4242u;
    for (int i = n - 1; i > 0; --i) {
        s = s * 1664525u + 1013904223u;
        int j = static_cast<int>((s >> 8) % static_cast<unsigned>(i + 1));
        const Item* t = base[i]; base[i] = base[j]; base[j] = t;
    }
    cout << " 1. Sort by date   2. Sort by ID\n";
    int key = Console::readInt("Choice: ", 1, 2);
    if (key < 1) return;
    cout << "\n  " << n << " records, identical shuffled input for each algorithm:\n  " << util::padRight("Algorithm", 16) << util::padRight("Comparisons", 14) << util::padRight("Swaps/Moves", 14) << "Time\n";
    SortStats st[3];
    SimpleVec<const Item*> result;
    for (int a = 0; a < 3; ++a) {
        SimpleVec<const Item*> w = base;
        if (key == 1) { if (a == 0) bubbleSort(w.data(), n, ItemByDateLab(), st[0]); else if (a == 1) selectionSort(w.data(), n, ItemByDateLab(), st[1]); else mergeSort(w.data(), n, ItemByDateLab(), st[2]); }
        else { if (a == 0) bubbleSort(w.data(), n, ItemByIdLab(), st[0]); else if (a == 1) selectionSort(w.data(), n, ItemByIdLab(), st[1]); else mergeSort(w.data(), n, ItemByIdLab(), st[2]); }
        if (a == 2) result = w;
    }
    printSortRow("Bubble Sort", st[0]);
    printSortRow("Selection Sort", st[1]);
    printSortRow("Merge Sort", st[2]);
    cout << "  (Swaps/Moves: swaps for bubble and selection, element moves for merge sort. Bubble/Selection are O(n^2), Merge is O(n log n).)\n\n  Result:\n";
    printItemHeader();
    for (int i = 0; i < result.size() && i < 15; ++i) printItemRow(*result[i]);
    if (result.size() > 15) cout << "  ... " << result.size() - 15 << " more\n";
}

void FindItApplication::recursionLab() const {
    cout << "\n  --- Recursive linked-list traversal (base case: node == nullptr) ---\n";
    svc_.items().displayRecursive(true);
    cout << "\n  --- Recursive count ---\n";
    int c = svc_.items().countRecursive(svc_.items().count() <= 12);
    cout << "  countRecursive() = " << c << "\n";
    cout << "\n  --- Recursive BST inorder traversal (base case: null child) ---\n";
    if (svc_.index().size() > 15 && !Console::confirm("  The tree has " + to_string(svc_.index().size()) + " nodes; the trace will be long. Continue")) return;
    svc_.index().traceInorder();
}

void FindItApplication::bstLab() const {
    const ItemBST& t = svc_.index();
    SimpleVec<int> in, pre, post;
    t.inorder(in); t.preorder(pre); t.postorder(post);
    auto show = [](const char* name, const SimpleVec<int>& v) {
        cout << "  " << util::padRight(name, 11) << ":";
        for (int i = 0; i < v.size(); ++i) cout << " " << v[i];
        cout << "\n";
    };
    cout << "\n  Live index: " << t.size() << " node(s), height " << t.height() << "\n";
    show("Inorder", in); show("Preorder", pre); show("Postorder", post);
    if (t.size() <= 25) { cout << "\n"; t.displayTree(); }
    // skew demo on throw-away trees
    const int N = 15;
    static Item dummy[N];
    for (int i = 0; i < N; ++i) dummy[i].id = i + 1;
    ItemBST sorted, balanced;
    for (int i = 0; i < N; ++i) sorted.insert(i + 1, &dummy[i]);
    const int order[N] = {8, 4, 12, 2, 6, 10, 14, 1, 3, 5, 7, 9, 11, 13, 15};
    for (int i = 0; i < N; ++i) balanced.insert(order[i], &dummy[order[i] - 1]);
    int cs = 0, cb = 0;
    sorted.search(N, &cs);
    balanced.search(N, &cb);
    cout << "\n  SKEW DEMO with the same 15 IDs:\n"
              << "    inserted in ascending order  -> height " << sorted.height() << ", searching ID 15 takes " << cs << " comparisons (a chain: O(n))\n"
              << "    inserted in a balanced order -> height " << balanced.height() << ", searching ID 15 takes " << cb << " comparisons (O(log n))\n"
              << "  An ordinary BST does not rebalance itself, so its O(log n) is an AVERAGE-case claim only.\n";
}

void FindItApplication::heapDemo() const {
    cout << "\n  Max Heap demo on sample 'days unclaimed' values (array positions shown by the trace)\n";
    PriorityHeap h;
    h.setTrace(true);
    const int days[7] = {5, 12, 3, 30, 18, 25, 9};
    for (int i = 0; i < 7; ++i) { cout << "  INSERT F" << 201 + i << " with " << days[i] << " days:\n"; h.insert(201 + i, days[i]); }
    cout << "\n  Heap after all insertions:\n";
    h.display();
    HeapRecord r;
    for (int i = 0; i < 3; ++i) {
        cout << "\n  EXTRACT MAX:\n";
        h.extractMax(r);
        cout << "    -> returned " << r.describe() << "\n";
        h.display();
    }
    cout << "\n  Heap property still valid: " << (h.isValid() ? "yes" : "NO") << ".  insert/extract are O(log n), peek is O(1).\n";
}

void FindItApplication::queueStackView() const {
    cout << "\n  CLAIM QUEUE (FIFO): front = oldest claim, new claims join at the rear. size = " << svc_.pending().size() << "\n";
    svc_.pending().displayAll();
    cout << "\n  UNDO STACK (LIFO): size = " << svc_.undoStack().size() << "\n";
    svc_.undoStack().display();
}

// ======================================================================================
// main()
// ======================================================================================

// FindIt - Intelligent Campus Lost & Found Management System (CS2003 capstone)

#ifndef FINDIT_NO_MAIN        // the test programs define FINDIT_NO_MAIN because they have their own main()
int main(int argc, char** argv) {
    string dataDir = "data";
    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--data") && i + 1 < argc) dataDir = argv[++i];
        else if (!strcmp(argv[i], "--today") && i + 1 < argc) {
            if (!Date::setToday(argv[++i])) { cerr << "Invalid --today date (use YYYY-MM-DD).\n"; return 2; }
        } else {
            cout << "Usage: findit [--data DIRECTORY] [--today YYYY-MM-DD]\n"
                      << "  --data   folder holding items.csv, claims.csv, private_details.csv, history.csv (default: data)\n"
                      << "  --today  override the reference date (useful for repeatable demos)\n";
            return strcmp(argv[i], "--help") == 0 ? 0 : 2;
        }
    }
    FindItApplication app(dataDir);
    return app.run();
}
#endif
