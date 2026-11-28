// visual_tests.cpp - ASCII graph layout + proof that the visualised stack / queue / priority queue are the real ones.
#include "TestHarness.h"
#include "Application.h"
#include <string>

class Recorder : public RouteObserver {
public:
    SimpleVec<RouteSnapshot> snaps;
    void onStep(const RouteSnapshot& s) override { snaps.push_back(s); }
};

static bool startsWith(const string& s, const char* p) { return s.rfind(p, 0) == 0; }
static bool contains(const string& s, const string& p) { return s.find(p) != string::npos; }

int main() {
    CampusGraph g; g.loadDefaultCampus();
    VizSettings plain; plain.colors = false;

    SECTION("Static ASCII layout");
    GraphVisualizer viz(g, plain);
    CHECK(viz.selfCheck().empty());                       // no overlaps, no diagonals, every line touches its boxes
    CHECK(viz.drawnEdgeCount() == 15);                    // all 15 walkways are drawn
    string map = viz.render(nullptr);
    for (int v = 0; v < g.vertexCount(); ++v) {
        string key = to_string(v + 1) + " ";
        CHECK(contains(map, key));                        // location numbers appear
    }
    CHECK(contains(map, "Main Gate")); CHECK(contains(map, "Cafeteria")); CHECK(contains(map, "Auditorium")); CHECK(contains(map, "Student Ctr"));
    CHECK(!contains(map, "\033"));                        // colours off -> no escape codes at all
    int lines = 0; for (size_t i = 0; i < map.size(); ++i) if (map[i] == '\n') ++lines;
    CHECK(lines <= 25);                                   // fits a 30-row console

    SECTION("Weights come from the real graph, not from the layout");
    CampusGraph g2;                                       // same map but Parking Area - Main Gate = 77
    const char* names[10] = {"Main Gate", "Library", "Cafeteria", "Academic Block A", "Academic Block B", "Parking Area", "Sports Complex", "Student Center", "Laboratory", "Auditorium"};
    for (int i = 0; i < 10; ++i) g2.addVertex(names[i]);
    g2.addEdge("Main Gate", "Parking Area", 77); g2.addEdge("Main Gate", "Academic Block A", 6); g2.addEdge("Main Gate", "Student Center", 8);
    g2.addEdge("Parking Area", "Sports Complex", 9); g2.addEdge("Parking Area", "Student Center", 5); g2.addEdge("Student Center", "Cafeteria", 3);
    g2.addEdge("Student Center", "Auditorium", 7); g2.addEdge("Cafeteria", "Academic Block A", 3); g2.addEdge("Cafeteria", "Library", 10);
    g2.addEdge("Academic Block A", "Library", 4); g2.addEdge("Academic Block A", "Academic Block B", 5); g2.addEdge("Library", "Academic Block B", 6);
    g2.addEdge("Academic Block B", "Laboratory", 4); g2.addEdge("Laboratory", "Auditorium", 6); g2.addEdge("Sports Complex", "Laboratory", 11);
    GraphVisualizer viz2(g2, plain);
    CHECK(contains(viz2.render(nullptr), " 77 ")); CHECK(!contains(viz.render(nullptr), " 77 ")); CHECK(viz2.selfCheck().empty());

    SECTION("DFS: the displayed stack IS the algorithm's stack");
    for (int start = 0; start < g.vertexCount(); ++start) {
        Recorder rec; SimpleVec<int> order;
        g.dfs(start, order, false, &rec);
        SimpleVec<int> ref; PathResult pr;
        g.dfsRoute(start, start, ref, pr);                // independent recursive implementation
        CHECK(order.size() == ref.size());
        bool same = order.size() == ref.size();
        for (int i = 0; same && i < order.size(); ++i) same = order[i] == ref[i];
        CHECK(same);                                      // iterative stack version visits in exactly the recursive order
        int pushes = 0, pops = 0, prevSize = 0, maxDepth = 0;
        bool consistent = true;
        for (int i = 0; i < rec.snaps.size(); ++i) {
            const RouteSnapshot& s = rec.snaps[i];
            const SimpleVec<int>& st = s.structure;
            if (st.size() > maxDepth) maxDepth = st.size();
            for (int k = 0; k + 1 < st.size(); ++k) if (g.edgeWeight(st[k], st[k + 1]) <= 0) consistent = false;   // stack is a real walk
            if (startsWith(s.operation, "PUSH")) { ++pushes; if (st.size() != prevSize + 1 || st[st.size() - 1] != s.current) consistent = false; }
            if (startsWith(s.operation, "POP")) { ++pops; if (st.size() != prevSize - 1) consistent = false; }
            prevSize = st.size();
        }
        CHECK(consistent); CHECK(pushes == g.vertexCount()); CHECK(pops == g.vertexCount());
        CHECK(rec.snaps[rec.snaps.size() - 1].finished); CHECK(rec.snaps[rec.snaps.size() - 1].structure.empty());
        CHECK(rec.snaps[rec.snaps.size() - 1].order.size() == g.vertexCount()); CHECK(maxDepth >= 2);
    }

    SECTION("BFS: the displayed queue IS the algorithm's queue");
    {
        Recorder rec; SimpleVec<int> order; PathResult p;
        int lib = g.findVertex("Library"), aud = g.findVertex("Auditorium");
        g.bfs(lib, aud, order, &p, false, &rec);
        CHECK(p.reachable && p.hops == 3 && p.totalDistance == 16);
        CHECK(rec.snaps[0].structure.size() == 1 && rec.snaps[0].structure[0] == lib);   // queue starts with the start location
        int prev = 0; bool ok = true, monotone = true;
        SimpleVec<int> lastState;
        for (int i = 0; i < rec.snaps.size(); ++i) {
            const RouteSnapshot& s = rec.snaps[i];
            if (startsWith(s.operation, "ENQUEUE") && i > 0 && s.structure.size() != prev + 1) ok = false;
            if (startsWith(s.operation, "DEQUEUE") && s.structure.size() != prev - 1) ok = false;
            prev = s.structure.size();
            for (int k = 0; k < lastState.size(); ++k) if (s.state[k] < lastState[k]) monotone = false;   // a location never goes backwards
            lastState = s.state;
            for (int v = 0; v < s.n; ++v) if (s.state[v] == 1) {                                         // waiting => really in the queue
                bool inQ = false; for (int k = 0; k < s.structure.size(); ++k) if (s.structure[k] == v) inQ = true;
                if (!inQ) ok = false;
            }
        }
        CHECK(ok); CHECK(monotone);
        const RouteSnapshot& last = rec.snaps[rec.snaps.size() - 1];
        CHECK(last.finished && last.path.size() == 4 && last.path[0] == lib && last.path[3] == aud);
        CHECK(last.level[lib] == 0 && last.level[aud] == 3);
        Recorder rec2; SimpleVec<int> o2; PathResult p2;
        g.bfs(lib, aud, o2, &p2, false, nullptr);          // same result with and without a visualiser
        CHECK(p2.totalDistance == p.totalDistance && o2.size() == order.size());
    }

    SECTION("Dijkstra: displayed distances and priority queue are real");
    {
        Recorder rec; PathResult p;
        int lib = g.findVertex("Library"), aud = g.findVertex("Auditorium");
        CHECK(g.dijkstra(lib, aud, p, false, &rec)); CHECK(p.totalDistance == 16);
        bool ok = true, nonIncreasing = true, heapOk = true;
        SimpleVec<int> lastDist;
        for (int i = 0; i < rec.snaps.size(); ++i) {
            const RouteSnapshot& s = rec.snaps[i];
            for (int k = 0; k < lastDist.size(); ++k) if (s.dist[k] > lastDist[k]) nonIncreasing = false;
            lastDist = s.dist;
            for (int k = 0; k < s.structure.size(); ++k) {
                if (s.structureKeys[k] < s.dist[s.structure[k]]) ok = false;                       // a queue key can't be below the best distance
                if (k > 0 && s.structureKeys[(k - 1) / 2] > s.structureKeys[k]) heapOk = false;  // min-heap order of the real array
            }
        }
        CHECK(ok); CHECK(nonIncreasing); CHECK(heapOk);
        const RouteSnapshot& last = rec.snaps[rec.snaps.size() - 1];
        CHECK(last.finished && last.dist[aud] == 16 && last.path.size() == 4);
        bool sawUpdate = false; for (int i = 0; i < rec.snaps.size(); ++i) if (rec.snaps[i].updated >= 0 && startsWith(rec.snaps[i].operation, "UPDATE")) sawUpdate = true;
        CHECK(sawUpdate);
        string frame = GraphVisualizer(g, plain).render(&last);
        CHECK(contains(frame, "ROUTE: Library -> Academic Block B -> Laboratory -> Auditorium")); CHECK(contains(frame, "d=16*"));
    }

    SECTION("Unreachable destination is visualised too");
    {
        CampusGraph d; d.addVertex("A"); d.addVertex("B"); d.addVertex("Island"); d.addEdge("A", "B", 2);
        Recorder r1, r2; SimpleVec<int> order; PathResult p;
        CHECK(!d.dijkstra(0, 2, p, false, &r1)); CHECK(r1.snaps[r1.snaps.size() - 1].finished); CHECK(r1.snaps[r1.snaps.size() - 1].path.empty());
        d.bfs(0, 2, order, &p, false, &r2); CHECK(!p.reachable); CHECK(r2.snaps[r2.snaps.size() - 1].path.empty());
    }
    return testSummary("visual_tests");
}
