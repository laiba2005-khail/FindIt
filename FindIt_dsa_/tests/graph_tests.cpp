// graph_tests.cpp - adjacency list, BFS, DFS, Dijkstra, disconnected graphs.
#include "TestHarness.h"
#include "Application.h"

int main() {
    SECTION("Default campus graph");
    CampusGraph g;
    g.loadDefaultCampus();
    CHECK(g.vertexCount() == 10); CHECK(g.edgeCount() == 15);
    g.displayAdjacency();
    int caf = g.findVertex("cafeteria"), lib = g.findVertex("Library"), gate = g.findVertex("Main Gate"), lab = g.findVertex("Laboratory");
    CHECK(caf >= 0 && lib >= 0 && gate >= 0);
    CHECK(g.edgeWeight(caf, lib) == 10); CHECK(g.edgeWeight(lib, caf) == 10);      // undirected
    CHECK(g.resolveLocation("Near Cafeteria") == caf); CHECK(g.resolveLocation("outside block a") == g.findVertex("Academic Block A"));
    CHECK(g.resolveLocation("Student Centre") == g.findVertex("Student Center")); CHECK(g.resolveLocation("the moon") == -1);

    SECTION("Dijkstra");
    PathResult p;
    CHECK(g.dijkstra(caf, lib, p, true)); CHECK(p.totalDistance == 7); CHECK(p.hops == 2);       // Cafeteria -> Block A -> Library
    CHECK(g.pathToString(p) == "Cafeteria -> Academic Block A -> Library");
    CHECK(g.dijkstra(caf, caf, p)); CHECK(p.totalDistance == 0 && p.path.size() == 1);
    CHECK(g.dijkstra(gate, lab, p)); CHECK(p.totalDistance == 6 + 5 + 4);                         // Gate -> A -> B -> Lab
    CHECK(!g.dijkstra(-1, lib, p));

    SECTION("BFS vs Dijkstra");
    SimpleVec<int> order;
    PathResult bp;
    CHECK(g.bfs(caf, lib, order, &bp, true)); CHECK(bp.hops == 1); CHECK(bp.totalDistance == 10);  // fewest edges, NOT shortest distance
    CHECK(order[0] == caf);
    CHECK(g.bfs(caf, -1, order)); CHECK(order.size() == 10);
    CHECK(!g.bfs(99, -1, order));

    SECTION("DFS");
    g.dfs(gate, order, true);
    CHECK(order.size() == 10); CHECK(order[0] == gate);
    CHECK(g.componentCount() == 1);

    SECTION("Graph data preserved + route options");
    struct EW { const char* a; const char* b; int w; };
    const EW all[15] = {{"Main Gate","Parking Area",4},{"Main Gate","Academic Block A",6},{"Main Gate","Student Center",8},{"Parking Area","Sports Complex",9},
        {"Parking Area","Student Center",5},{"Student Center","Cafeteria",3},{"Student Center","Auditorium",7},{"Cafeteria","Academic Block A",3},
        {"Cafeteria","Library",10},{"Academic Block A","Library",4},{"Academic Block A","Academic Block B",5},{"Library","Academic Block B",6},
        {"Academic Block B","Laboratory",4},{"Laboratory","Auditorium",6},{"Sports Complex","Laboratory",11}};
    for (int i = 0; i < 15; ++i) CHECK(g.edgeWeight(g.findVertex(all[i].a), g.findVertex(all[i].b)) == all[i].w);   // every walkway and weight intact
    int aud = g.findVertex("Auditorium"), libr = g.findVertex("Library");
    PathResult br;
    CHECK(g.bfs(libr, aud, order, &br));                                      // spec example: Library -> Auditorium
    CHECK(g.pathToString(br) == "Library -> Academic Block B -> Laboratory -> Auditorium"); CHECK(br.hops == 3 && br.totalDistance == 16);
    PathResult dr, dj;
    CHECK(g.dfsRoute(libr, aud, order, dr)); CHECK(order.size() == 10); CHECK(dr.hops >= br.hops);   // DFS route is valid, not necessarily short
    CHECK(dr.path[0] == libr && dr.path[dr.path.size() - 1] == aud);
    CHECK(g.dijkstra(libr, aud, dj)); CHECK(dj.totalDistance == 16 && dj.totalDistance <= dr.totalDistance);
    CHECK(g.dijkstra(g.findVertex("Parking Area"), g.findVertex("Cafeteria"), dj)); CHECK(dj.totalDistance == 8);
    SimpleVec<int> unreach;
    CHECK(g.reachableFrom(0, unreach) == 10 && unreach.empty());
    // neighbours are listed alphabetically so BFS/DFS/Dijkstra explore in the same order
    g.dfs(gate, order); CHECK(g.name(order[1]) == "Academic Block A");

    SECTION("Disconnected graph");
    CampusGraph d;
    d.addVertex("A"); d.addVertex("B"); d.addVertex("C"); d.addVertex("Island");
    CHECK(d.addEdge("A", "B", 2)); CHECK(d.addEdge("B", "C", 3));
    CHECK(d.componentCount() == 2);
    PathResult r;
    CHECK(!d.dijkstra(0, 3, r, true)); CHECK(!r.reachable);                      // unreachable destination
    CHECK(!d.bfs(0, 3, order, &r)); CHECK(!r.reachable);
    d.dfs(0, order); CHECK(order.size() == 3);
    d.displayNeighbors(3);
    CHECK(d.reachableFrom(0, unreach) == 3); CHECK(unreach.size() == 1 && d.name(unreach[0]) == "Island");   // disconnected location reported
    PathResult dd; CHECK(!d.dfsRoute(0, 3, order, dd)); CHECK(!dd.reachable);

    SECTION("Validation");
    std::string err;
    CHECK(!d.addEdge("A", "C", 0, &err)); CHECK(!d.addEdge("A", "C", -4, &err));    // positive weights only
    CHECK(!d.addEdge("A", "A", 1, &err)); CHECK(!d.addEdge("A", "Nowhere", 1, &err)); CHECK(!d.addEdge("A", "B", 5, &err));
    CHECK(d.addVertex("A") == -1); CHECK(d.addVertex("  ") == -1);
    CampusGraph empty; CHECK(empty.vertexCount() == 0); CHECK(empty.componentCount() == 0); empty.displayAdjacency();
    return testSummary("graph_tests");
}
