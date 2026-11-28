// CampusGraph.cpp - FILE 2 of 4: implementation of the graph algorithms.
#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include "CampusGraph.h"
using namespace std;

// ======================================================================================
// CampusGraph - implementation
// ======================================================================================

const int CampusGraph::INF = 500000000;   // larger than any real distance

namespace {
struct DistEntry {
    int vertex = 0;
    int dist = 0;
    string describe() const { return "v" + to_string(vertex) + "(" + to_string(dist) + ")"; }
};
struct CloserFirst {   // Min Heap rule: smaller tentative distance first
    bool operator()(const DistEntry& a, const DistEntry& b) const {
        if (a.dist != b.dist) return a.dist < b.dist;
        return a.vertex < b.vertex;
    }
};
}

CampusGraph::CampusGraph() : edges_(0) {}

CampusGraph::~CampusGraph() {
    for (int v = 0; v < heads_.size(); ++v) {
        Edge* e = heads_[v];
        while (e) { Edge* n = e->next; delete e; e = n; }
    }
}

int CampusGraph::addVertex(const string& nm) {
    string name = util::trim(nm);
    if (name.empty() || findVertex(name) >= 0) return -1;
    names_.push_back(name);
    heads_.push_back(nullptr);
    return names_.size() - 1;
}

int CampusGraph::findVertex(const string& nm) const {
    for (int i = 0; i < names_.size(); ++i) if (util::equalsIgnoreCase(names_[i], util::trim(nm))) return i;
    return -1;
}

// Tolerant lookup: exact name first, then the longest vertex name (or alias) contained in the text.
int CampusGraph::resolveLocation(const string& text) const {
    int exact = findVertex(text);
    if (exact >= 0) return exact;
    string t = util::toLower(text);
    int best = -1;
    size_t bestLen = 0;
    for (int i = 0; i < names_.size(); ++i) {
        string n = util::toLower(names_[i]);
        string alias = n;
        if (n.rfind("academic ", 0) == 0) alias = n.substr(9);           // "block a"
        string centre = n;
        size_t p = centre.find("center");
        if (p != string::npos) centre.replace(p, 6, "centre");       // British spelling
        const string* cands[3] = {&n, &alias, &centre};
        for (int k = 0; k < 3; ++k)
            if (t.find(*cands[k]) != string::npos && cands[k]->size() > bestLen) { best = i; bestLen = cands[k]->size(); }
    }
    return best;
}

// Neighbours are kept in ALPHABETICAL order of their names. The locations, walkways and weights are exactly
// the same as before; only the order in which neighbours are listed is now fixed, so BFS, DFS and Dijkstra
// all explore neighbours in the same predictable order and their results can be compared fairly.
void CampusGraph::addDirected(int from, int to, int weight) {
    Edge* e = new Edge{to, weight, nullptr};
    string key = util::toLower(names_[to]);
    Edge* prev = nullptr;
    Edge* cur = heads_[from];
    while (cur && util::toLower(names_[cur->to]) < key) { prev = cur; cur = cur->next; }
    e->next = cur;
    if (prev) prev->next = e; else heads_[from] = e;
}

bool CampusGraph::addEdge(const string& a, const string& b, int weight, string* err) {
    int u = findVertex(a), v = findVertex(b);
    if (u < 0 || v < 0) { if (err) *err = "Unknown location in edge."; return false; }
    if (u == v) { if (err) *err = "Self-loops are not allowed."; return false; }
    if (weight <= 0) { if (err) *err = "Edge weights must be positive (Dijkstra requirement)."; return false; }
    if (edgeWeight(u, v) > 0) { if (err) *err = "Edge already exists."; return false; }
    addDirected(u, v, weight);
    addDirected(v, u, weight);
    ++edges_;
    return true;
}

int CampusGraph::edgeWeight(int a, int b) const {
    if (a < 0 || a >= heads_.size()) return 0;
    for (Edge* e = heads_[a]; e; e = e->next) if (e->to == b) return e->weight;
    return 0;
}

int CampusGraph::degree(int v) const {
    int d = 0;
    for (Edge* e = heads_[v]; e; e = e->next) ++d;
    return d;
}

void CampusGraph::loadDefaultCampus() {
    const char* places[] = {"Main Gate", "Library", "Cafeteria", "Academic Block A", "Academic Block B",
                            "Parking Area", "Sports Complex", "Student Center", "Laboratory", "Auditorium"};
    for (int i = 0; i < 10; ++i) addVertex(places[i]);
    struct E { const char* a; const char* b; int w; };
    const E es[] = {
        {"Main Gate", "Parking Area", 4},       {"Main Gate", "Academic Block A", 6}, {"Main Gate", "Student Center", 8},
        {"Parking Area", "Sports Complex", 9},  {"Parking Area", "Student Center", 5},
        {"Student Center", "Cafeteria", 3},     {"Student Center", "Auditorium", 7},
        {"Cafeteria", "Academic Block A", 3},   {"Cafeteria", "Library", 10},
        {"Academic Block A", "Library", 4},     {"Academic Block A", "Academic Block B", 5},
        {"Library", "Academic Block B", 6},     {"Academic Block B", "Laboratory", 4},
        {"Laboratory", "Auditorium", 6},        {"Sports Complex", "Laboratory", 11}};
    for (size_t i = 0; i < sizeof(es) / sizeof(es[0]); ++i) addEdge(es[i].a, es[i].b, es[i].w);
}

void CampusGraph::displayAdjacency() const {
    cout << "  Adjacency list (" << vertexCount() << " locations, " << edgeCount() << " walkways):\n";
    for (int v = 0; v < names_.size(); ++v) {
        cout << "  " << util::padRight(names_[v], 18) << "-> ";
        if (!heads_[v]) cout << "(no connections)";
        for (Edge* e = heads_[v]; e; e = e->next)
            cout << "[" << names_[e->to] << ", " << e->weight << "]" << (e->next ? " -> " : "");
        cout << "\n";
    }
}

void CampusGraph::displayNeighbors(int v) const {
    cout << "  " << names_[v] << " connects to:\n";
    if (!heads_[v]) cout << "    (nothing)\n";
    for (Edge* e = heads_[v]; e; e = e->next) cout << "    " << names_[e->to] << "  (" << e->weight << " units)\n";
}

string CampusGraph::pathToString(const PathResult& p) const {
    string s;
    for (int i = 0; i < p.path.size(); ++i) s += (i ? " -> " : "") + names_[p.path[i]];
    return s;
}

bool CampusGraph::bfs(int start, int target, SimpleVec<int>& order, PathResult* path, bool trace, RouteObserver* obs) const {
    int n = vertexCount();
    order.clear();
    if (start < 0 || start >= n) return false;
    int* state = new int[n];                      // 0 unvisited, 1 waiting in the queue, 2 dequeued (visited)
    int* level = new int[n];                      // number of walkways from the start
    int* parent = new int[n];
    for (int i = 0; i < n; ++i) { state[i] = 0; level[i] = -1; parent[i] = -1; }
    LinkedQueue<int> q;                           // manual queue (not std::queue)

    RouteSnapshot snap;                           // only used when a visualiser is attached
    snap.algorithm = "BFS"; snap.n = n; snap.source = start; snap.target = target;
    snap.structureName = "QUEUE (front -> rear)";
    // copies the REAL variables (queue contents, states, levels, parents) into the snapshot
    auto emit = [&](const string& op, int cur, int ef, int et, bool fin) {
        if (!obs) return;
        ++snap.step; snap.operation = op; snap.current = cur; snap.edgeFrom = ef; snap.edgeTo = et; snap.finished = fin;
        snap.state.clear(); snap.level.clear(); snap.parent.clear(); snap.structure.clear();
        for (int i = 0; i < n; ++i) { snap.state.push_back(state[i]); snap.level.push_back(level[i]); snap.parent.push_back(parent[i]); }
        for (const LinkedQueue<int>::Node* p = q.frontNode(); p; p = p->next) snap.structure.push_back(p->data);
        snap.order = order;
        obs->onStep(snap);
    };

    state[start] = 1; level[start] = 0;
    q.enqueue(start);
    emit("ENQUEUE " + names_[start] + "  (start location, level 0)", -1, -1, -1, false);
    bool found = (start == target);
    long steps = 0;
    while (!q.isEmpty() && !found) {
        int u;
        q.dequeue(u);
        ++steps;
        state[u] = 2;
        order.push_back(u);
        if (trace) cout << "    dequeue " << names_[u] << "\n";
        emit("DEQUEUE " + names_[u] + "  (level " + to_string(level[u]) + ")", u, -1, -1, false);
        for (Edge* e = heads_[u]; e; e = e->next) {
            if (state[e->to] != 0) continue;
            state[e->to] = 1;                     // mark when enqueued so a location is queued only once
            level[e->to] = level[u] + 1;
            parent[e->to] = u;
            q.enqueue(e->to);
            if (trace) cout << "      enqueue " << names_[e->to] << " (discovered from " << names_[u] << ")\n";
            emit("ENQUEUE " + names_[e->to] + "  (discovered from " + names_[u] + ", level " + to_string(level[e->to]) + ")", u, u, e->to, false);
            if (e->to == target) { found = true; break; }
        }
    }
    bool ok = true;
    PathResult local;
    PathResult* pr = path ? path : &local;
    *pr = PathResult();
    pr->steps = steps;
    if (target >= 0 && found) {
        SimpleVec<int> rev;
        for (int v = target; v != -1; v = parent[v]) rev.push_back(v);
        for (int i = rev.size() - 1; i >= 0; --i) pr->path.push_back(rev[i]);
        pr->reachable = true;
        pr->hops = pr->path.size() - 1;
        for (int i = 0; i + 1 < pr->path.size(); ++i) pr->totalDistance += edgeWeight(pr->path[i], pr->path[i + 1]);
    }
    if (path) ok = pr->reachable || target < 0;
    if (obs) {
        snap.path = pr->path;
        string msg = target < 0 ? "BFS COMPLETE: every reachable location was visited"
                   : (pr->reachable ? "ROUTE FOUND with the fewest walkways" : "NO ROUTE: the destination cannot be reached");
        emit(msg, -1, -1, -1, true);
    }
    delete[] state;
    delete[] level;
    delete[] parent;
    return ok;
}

void CampusGraph::dfsRec(int v, bool* visited, SimpleVec<int>& order, int depth, bool trace, int* parent) const {
    visited[v] = true;                            // mark on entry, so no location is ever visited twice
    order.push_back(v);
    if (trace) cout << util::repeat(' ', depth * 2) << "visit " << names_[v] << "\n";
    for (Edge* e = heads_[v]; e; e = e->next) {
        if (!visited[e->to]) {
            if (parent) parent[e->to] = v;        // remember how we got here (used to rebuild a DFS route)
            dfsRec(e->to, visited, order, depth + 1, trace, parent);   // recursive case
        }
        else if (trace) cout << util::repeat(' ', depth * 2 + 2) << "(" << names_[e->to] << " already visited - skip)\n";
    }
    if (trace) cout << util::repeat(' ', depth * 2) << "backtrack from " << names_[v] << "\n";
}

// Iterative DFS with an explicit (manual) stack. Each stack frame remembers which walkway to try next, which
// reproduces the recursive version's visiting order exactly. PUSH = go deeper, POP = backtrack.
void CampusGraph::dfs(int start, SimpleVec<int>& order, bool trace, RouteObserver* obs) const {
    order.clear();
    int n = vertexCount();
    if (start < 0 || start >= n) return;
    int* state = new int[n];                      // 0 unvisited, 1 visited and still on the stack, 2 visited and finished
    int* parent = new int[n];
    for (int i = 0; i < n; ++i) { state[i] = 0; parent[i] = -1; }
    LinkedStack<DfsFrame> stack;

    RouteSnapshot snap;
    snap.algorithm = "DFS"; snap.n = n; snap.source = start;
    snap.structureName = "STACK (bottom -> top)";
    auto emit = [&](const string& op, int cur, int ef, int et, bool fin) {
        if (!obs) return;
        ++snap.step; snap.operation = op; snap.current = cur; snap.edgeFrom = ef; snap.edgeTo = et; snap.finished = fin;
        snap.state.clear(); snap.parent.clear(); snap.structure.clear();
        for (int i = 0; i < n; ++i) { snap.state.push_back(state[i]); snap.parent.push_back(parent[i]); }
        SimpleVec<int> topDown;                   // read the real stack from the top, then reverse to bottom -> top
        for (const LinkedStack<DfsFrame>::Node* p = stack.topNode(); p; p = p->next) topDown.push_back(p->data.v);
        for (int i = topDown.size() - 1; i >= 0; --i) snap.structure.push_back(topDown[i]);
        snap.order = order;
        obs->onStep(snap);
    };

    DfsFrame first; first.v = start; first.next = heads_[start];
    state[start] = 1;
    order.push_back(start);
    stack.push(first);
    if (trace) cout << "visit " << names_[start] << "\n";
    emit("PUSH " + names_[start] + "  (start location, marked visited)", start, -1, -1, false);

    while (!stack.isEmpty()) {
        DfsFrame* top = stack.topPtr();
        int depth = stack.size() - 1;
        Edge* e = top->next;
        while (e && state[e->to] != 0) {          // skip neighbours that were already visited
            if (trace) cout << util::repeat(' ', depth * 2 + 2) << "(" << names_[e->to] << " already visited - skip)\n";
            e = e->next;
        }
        if (e) {                                  // an unvisited neighbour: go deeper
            top->next = e->next;
            int from = top->v;
            state[e->to] = 1;
            parent[e->to] = from;
            order.push_back(e->to);
            DfsFrame f; f.v = e->to; f.next = heads_[e->to];
            stack.push(f);
            if (trace) cout << util::repeat(' ', (depth + 1) * 2) << "visit " << names_[e->to] << "\n";
            emit("PUSH " + names_[e->to] + "  (walkway from " + names_[from] + ", visit #" + to_string(order.size()) + ")", e->to, from, e->to, false);
        } else {                                  // no unvisited neighbour left: backtrack
            DfsFrame done; done.v = -1; done.next = nullptr;
            stack.pop(done);
            state[done.v] = 2;
            if (trace) cout << util::repeat(' ', depth * 2) << "backtrack from " << names_[done.v] << "\n";
            DfsFrame* now = stack.topPtr();
            string op = "POP " + names_[done.v] + "  (all its walkways explored -> BACKTRACK";
            op += now ? " to " + names_[now->v] + ")" : "; stack is empty)";
            emit(op, now ? now->v : -1, now ? now->v : -1, done.v, false);
        }
    }
    if (obs) emit("DFS COMPLETE: " + to_string(order.size()) + " location(s) visited, stack is empty", -1, -1, -1, true);
    delete[] state;
    delete[] parent;
}

bool CampusGraph::dfsRoute(int start, int target, SimpleVec<int>& order, PathResult& path, bool trace) const {
    int n = vertexCount();
    order.clear();
    path = PathResult();
    if (start < 0 || start >= n || target < 0 || target >= n) return false;
    bool* visited = new bool[n]();
    int* parent = new int[n];
    for (int i = 0; i < n; ++i) parent[i] = -1;
    dfsRec(start, visited, order, 0, trace, parent);
    path.steps = order.size();
    if (visited[target]) {
        SimpleVec<int> rev;
        for (int v = target; v != -1; v = parent[v]) rev.push_back(v);
        for (int i = rev.size() - 1; i >= 0; --i) path.path.push_back(rev[i]);
        path.reachable = true;
        path.hops = path.path.size() - 1;
        for (int i = 0; i + 1 < path.path.size(); ++i) path.totalDistance += edgeWeight(path.path[i], path.path[i + 1]);
    }
    delete[] visited;
    delete[] parent;
    return path.reachable;
}

// Prints the current tentative distance of every location ('*' = final, already settled).
static void printDistanceTableImpl(const SimpleVec<string>& names, const int* dist, const bool* done, int n, int inf) {
    cout << "      Tentative distances: ";
    for (int v = 0; v < n; ++v) {
        cout << names[v] << "=";
        if (dist[v] >= inf) cout << "INF"; else cout << dist[v] << (done[v] ? "*" : "");
        if (v + 1 < n) cout << ", ";
    }
    cout << "\n";
}

bool CampusGraph::dijkstra(int source, int target, PathResult& out, bool trace, RouteObserver* obs) const {
    int n = vertexCount();
    out = PathResult();
    if (source < 0 || source >= n || target < 0 || target >= n) return false;
    int* dist = new int[n];
    int* prev = new int[n];
    bool* done = new bool[n]();
    for (int i = 0; i < n; ++i) { dist[i] = INF; prev[i] = -1; }
    dist[source] = 0;
    BinaryHeap<DistEntry, CloserFirst> pq;        // manual Min Heap (not std::priority_queue)
    SimpleVec<int> settleOrder;

    RouteSnapshot snap;
    snap.algorithm = "DIJKSTRA"; snap.n = n; snap.source = source; snap.target = target;
    snap.structureName = "PRIORITY QUEUE (min-heap array, smallest distance at the root)";
    auto emit = [&](const string& op, int cur, int ef, int et, int upd, bool fin) {
        if (!obs) return;
        ++snap.step; snap.operation = op; snap.current = cur; snap.edgeFrom = ef; snap.edgeTo = et; snap.updated = upd; snap.finished = fin;
        snap.state.clear(); snap.dist.clear(); snap.parent.clear(); snap.structure.clear(); snap.structureKeys.clear();
        for (int i = 0; i < n; ++i) {
            snap.state.push_back(done[i] ? 2 : (dist[i] < INF ? 1 : 0));
            snap.dist.push_back(dist[i]);
            snap.parent.push_back(prev[i]);
        }
        for (int i = 0; i < pq.size(); ++i) { snap.structure.push_back(pq.at(i).vertex); snap.structureKeys.push_back(pq.at(i).dist); }
        snap.order = settleOrder;
        obs->onStep(snap);
    };

    if (trace) { cout << "  START: distance to " << names_[source] << " = 0, every other location = INF (unknown)\n"; printDistanceTableImpl(names_, dist, done, n, INF); }
    DistEntry first; first.vertex = source; first.dist = 0;
    pq.insert(first);
    emit("INSERT (" + names_[source] + ", 0) into the priority queue  (start location)", -1, -1, -1, source, false);
    while (!pq.isEmpty()) {
        DistEntry cur;
        pq.extract(cur);                          // closest unsettled location
        if (done[cur.vertex]) {                   // stale heap entry (a shorter route was already settled)
            emit("POP-MIN (" + names_[cur.vertex] + ", " + to_string(cur.dist) + ")  - stale entry, ignored", -1, -1, -1, -1, false);
            continue;
        }
        done[cur.vertex] = true;
        settleOrder.push_back(cur.vertex);
        ++out.steps;
        if (trace) cout << "\n  STEP " << out.steps << ": current node = " << names_[cur.vertex] << "  (shortest distance from the start = " << cur.dist << ", now final)\n";
        emit("POP-MIN (" + names_[cur.vertex] + ", " + to_string(cur.dist) + ")  -> " + names_[cur.vertex] + " is the current node; distance " + to_string(cur.dist) + " is now FINAL", cur.vertex, -1, -1, -1, false);
        if (cur.vertex == target) { if (trace) printDistanceTableImpl(names_, dist, done, n, INF); break; }
        for (Edge* e = heads_[cur.vertex]; e; e = e->next) {
            if (done[e->to]) continue;
            int nd = dist[cur.vertex] + e->weight;
            if (nd < dist[e->to]) {
                string old = dist[e->to] >= INF ? string("INF") : to_string(dist[e->to]);
                if (trace) cout << "      check " << names_[cur.vertex] << " -> " << names_[e->to] << ": " << dist[cur.vertex]
                                << " + " << e->weight << " = " << nd << " < " << old << "  -> UPDATED\n";
                dist[e->to] = nd;
                prev[e->to] = cur.vertex;
                DistEntry de; de.vertex = e->to; de.dist = nd;
                pq.insert(de);
                emit("UPDATE " + names_[e->to] + ": " + to_string(dist[cur.vertex]) + " + " + to_string(e->weight) + " = " + to_string(nd) + " is less than " + old + "  -> new distance; INSERT (" + names_[e->to] + ", " + to_string(nd) + ")",
                     cur.vertex, cur.vertex, e->to, e->to, false);
            } else {
                if (trace) cout << "      check " << names_[cur.vertex] << " -> " << names_[e->to] << ": " << nd
                                << " is not better than " << dist[e->to] << "  -> no change\n";
                emit("CHECK " + names_[cur.vertex] + " -> " + names_[e->to] + ": " + to_string(nd) + " is not better than " + to_string(dist[e->to]) + "  -> no change",
                     cur.vertex, cur.vertex, e->to, -1, false);
            }
        }
        if (trace) printDistanceTableImpl(names_, dist, done, n, INF);
    }
    if (dist[target] < INF) {
        SimpleVec<int> rev;
        for (int v = target; v != -1; v = prev[v]) rev.push_back(v);
        for (int i = rev.size() - 1; i >= 0; --i) out.path.push_back(rev[i]);
        out.reachable = true;
        out.totalDistance = dist[target];
        out.hops = out.path.size() - 1;
    }
    if (obs) {
        snap.path = out.path;
        emit(out.reachable ? "SHORTEST ROUTE FOUND: " + to_string(out.totalDistance) + " units" : "NO ROUTE: the destination cannot be reached",
             -1, -1, -1, -1, true);
    }
    delete[] dist;
    delete[] prev;
    delete[] done;
    return out.reachable;
}

void CampusGraph::distancesFrom(int source, SimpleVec<int>& distOut) const {
    int n = vertexCount();
    distOut.clear();
    for (int i = 0; i < n; ++i) distOut.push_back(INF);
    if (n <= 0 || source < 0 || source >= n) return;
    bool* done = new bool[n]();
    distOut[source] = 0;
    BinaryHeap<DistEntry, CloserFirst> pq;
    DistEntry first; first.vertex = source; first.dist = 0;
    pq.insert(first);
    while (!pq.isEmpty()) {
        DistEntry cur;
        pq.extract(cur);
        if (done[cur.vertex]) continue;
        done[cur.vertex] = true;
        for (Edge* e = heads_[cur.vertex]; e; e = e->next) {
            int nd = distOut[cur.vertex] + e->weight;
            if (!done[e->to] && nd < distOut[e->to]) {
                distOut[e->to] = nd;
                DistEntry de; de.vertex = e->to; de.dist = nd;
                pq.insert(de);
            }
        }
    }
    delete[] done;
}

int CampusGraph::componentCount() const {
    int n = vertexCount(), comps = 0;
    if (n <= 0) return 0;
    bool* visited = new bool[n]();
    SimpleVec<int> tmp;
    for (int v = 0; v < n; ++v) {
        if (visited[v]) continue;
        ++comps;
        tmp.clear();
        dfsRec(v, visited, tmp, 0, false, nullptr);
    }
    delete[] visited;
    return comps;
}

int CampusGraph::reachableFrom(int start, SimpleVec<int>& unreachable) const {
    unreachable.clear();
    int n = vertexCount();
    if (start < 0 || start >= n) return 0;
    bool* visited = new bool[n]();
    SimpleVec<int> order;
    dfsRec(start, visited, order, 0, false, nullptr);
    for (int v = 0; v < n; ++v) if (!visited[v]) unreachable.push_back(v);
    delete[] visited;
    return order.size();
}
