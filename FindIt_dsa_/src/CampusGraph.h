// CampusGraph.h - FILE 2 of 4: the weighted campus graph and the BFS / DFS / Dijkstra algorithms.
#ifndef FINDIT_CAMPUSGRAPH_H
#define FINDIT_CAMPUSGRAPH_H
#include <string>
using namespace std;
#include "DataStructures.h"

// ======================================================================================
// RouteSnapshot / RouteObserver - lets a visualiser watch the real algorithms
// ======================================================================================

// RouteObserver.h - lets a visualiser WATCH the real BFS / DFS / Dijkstra while they run.
// The algorithms in CampusGraph fill a RouteSnapshot from their ACTUAL variables (stack, queue, heap, distance
// arrays) after every operation and hand it to the observer. Nothing here simulates an algorithm.

struct RouteSnapshot {
    string algorithm;                 // "DFS", "BFS" or "DIJKSTRA"
    string operation;                 // what has just happened, e.g. "PUSH Library"
    int step;                         // 1, 2, 3 ...
    int n;                            // number of locations
    int source;
    int target;                       // -1 when the algorithm has no destination (DFS)
    int current;                      // location being processed, -1 if none
    int edgeFrom, edgeTo;             // walkway examined in this step, -1 if none
    int updated;                      // location whose tentative distance changed, -1 if none
    bool finished;                    // last snapshot of the run
    SimpleVec<int> state;             // per location: 0 unvisited, 1 waiting in the stack/queue/heap, 2 finished
    SimpleVec<int> level;             // BFS level per location (-1 = not reached)
    SimpleVec<int> dist;              // Dijkstra tentative distances (CampusGraph::INF = unknown); empty otherwise
    SimpleVec<int> parent;            // predecessor per location (-1 = none) = selected "tree" edges
    string structureName;             // "STACK", "QUEUE" or "PRIORITY QUEUE"
    SimpleVec<int> structure;         // real contents: stack bottom->top, queue front->rear, heap array order
    SimpleVec<int> structureKeys;     // priority-queue keys (distance) parallel to `structure`
    SimpleVec<int> order;             // visiting / dequeue / settle order so far
    SimpleVec<int> path;              // final route (only in the last snapshot)
    RouteSnapshot() : step(0), n(0), source(-1), target(-1), current(-1), edgeFrom(-1), edgeTo(-1), updated(-1), finished(false) {}
};

class RouteObserver {
public:
    virtual ~RouteObserver() {}
    virtual void onStep(const RouteSnapshot& snapshot) = 0;
};

// ======================================================================================
// CampusGraph - adjacency-list graph, BFS, DFS, Dijkstra
// ======================================================================================

// CampusGraph.h - undirected weighted graph (adjacency list of singly linked edge nodes).
// Vertices = campus locations, edge weight = fictional walking distance (always > 0).

struct PathResult {
    bool reachable = false;
    SimpleVec<int> path;        // vertex indices from source to destination
    int totalDistance = 0;      // sum of edge weights along `path`
    int hops = 0;               // number of edges
    long steps = 0;             // vertices settled / dequeued (work done)
};

class CampusGraph {
public:
    CampusGraph();
    ~CampusGraph();
    CampusGraph(const CampusGraph&) = delete;
    CampusGraph& operator=(const CampusGraph&) = delete;

    int addVertex(const string& name);                 // returns index, -1 if empty/duplicate
    bool addEdge(const string& a, const string& b, int weight, string* err = nullptr);
    void loadDefaultCampus();                               // the fixed demo campus map

    int vertexCount() const { return names_.size(); }
    int edgeCount() const { return edges_; }
    const string& name(int v) const { return names_[v]; }
    int findVertex(const string& name) const;          // exact, case-insensitive
    int resolveLocation(const string& text) const;     // tolerant: "Near Cafeteria" -> Cafeteria
    int edgeWeight(int a, int b) const;                     // 0 when no edge
    int degree(int v) const;

    void displayAdjacency() const;
    void displayNeighbors(int v) const;

    // BFS: fewest edges. target = -1 -> full traversal. `order` receives the visiting order.
    bool bfs(int start, int target, SimpleVec<int>& order, PathResult* path = nullptr, bool trace = false, RouteObserver* obs = nullptr) const;
    // DFS (recursive): `order` receives the visiting order of every vertex reachable from start.
    void dfs(int start, SimpleVec<int>& order, bool trace = false, RouteObserver* obs = nullptr) const;
    // DFS that also remembers HOW each vertex was reached. Returns true if `target` was reached and fills
    // `path` with the route inside the DFS tree (a valid route, but NOT guaranteed to be short or cheap).
    bool dfsRoute(int start, int target, SimpleVec<int>& order, PathResult& path, bool trace = false) const;
    // Dijkstra with a manual min-heap. Weights are positive, so greedy settling is correct.
    bool dijkstra(int source, int target, PathResult& out, bool trace = false, RouteObserver* obs = nullptr) const;
    // Silent single-source distances (INF for unreachable) - used by the matching engine.
    void distancesFrom(int source, SimpleVec<int>& dist) const;
    int componentCount() const;
    // Number of locations reachable from `start` (including itself); `unreachable` receives the others.
    int reachableFrom(int start, SimpleVec<int>& unreachable) const;
    static const int INF;
    string pathToString(const PathResult& p) const;

private:
    struct Edge { int to; int weight; Edge* next; };
    struct DfsFrame { int v; Edge* next; };   // one entry of the explicit DFS stack: a location + the next walkway to try
    SimpleVec<string> names_;
    SimpleVec<Edge*> heads_;
    int edges_;
    void dfsRec(int v, bool* visited, SimpleVec<int>& order, int depth, bool trace, int* parent) const;
    void addDirected(int from, int to, int weight);
};

#endif
