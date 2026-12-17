// graph.cpp - campus network as an adjacency matrix (Sadaan)
// matrix[u][v] holds the road between location u and location v (status NO_ROAD if there is none).
//
// MAIN IDEAS IN THIS FILE:
//   - the cost rule: how long a road takes, depending on its status (getCost)
//   - Dijkstra: the fastest walking time from one place to every other place
//   - buildPath: turns Dijkstra's parent[] array into the actual list of places (uses a Stack)
#include "graph.h"
#include "stack.h"

// Constructor: make n places with no roads yet.
// matrix is an array of n row pointers; each row is an array of n Roads.
Graph::Graph(int numNodes) : matrix(nullptr), type(nullptr), n(numNodes < 0 ? 0 : numNodes) {
    matrix = new Road*[n];
    type = new LocationType[n];
    for (int i = 0; i < n; i++) {
        matrix[i] = new Road[n];
        for (int j = 0; j < n; j++) matrix[i][j] = Road{NO_ROAD, 0, 0, 0};   // no road yet
        type[i] = JUNCTION;                             // the loader sets the real type later
    }
}

// Destructor: give back all memory made with new (each row first, then the row list).
Graph::~Graph() {
    for (int i = 0; i < n; i++) delete[] matrix[i];
    delete[] matrix;
    delete[] type;
}

int Graph::size() const { return n; }

void Graph::setType(int v, LocationType t) {
    if (v >= 0 && v < n) type[v] = t;                   // ignore a bad index instead of crashing
}

LocationType Graph::getType(int v) const { return (v >= 0 && v < n) ? type[v] : JUNCTION; }

// Add a two-way road. Refuses bad ends, a road to itself, cost/capacity <= 0, or a road that already exists.
bool Graph::addRoad(int u, int v, int baseCost, int capacity, RoadStatus s) {
    if (u < 0 || u >= n || v < 0 || v >= n || u == v) return false;
    if (baseCost <= 0 || capacity <= 0 || s == NO_ROAD || hasRoad(u, v)) return false;
    matrix[u][v] = Road{s, baseCost, capacity, 0};
    matrix[v][u] = matrix[u][v];                        // roads work both ways
    return true;
}

bool Graph::removeRoad(int u, int v) {
    if (!hasRoad(u, v)) return false;
    matrix[u][v] = Road{NO_ROAD, 0, 0, 0};
    matrix[v][u] = matrix[u][v];
    return true;
}

// Change a road's status (OPEN, CONGESTED, BLOCKED, HAZARDOUS) in both directions.
bool Graph::setStatus(int u, int v, RoadStatus s) {
    if (!hasRoad(u, v) || s == NO_ROAD) return false;
    matrix[u][v].status = s;
    matrix[v][u].status = s;
    return true;
}

RoadStatus Graph::getStatus(int u, int v) const {
    if (u < 0 || u >= n || v < 0 || v >= n) return NO_ROAD;   // outside the map: no road
    return matrix[u][v].status;
}

bool Graph::hasRoad(int u, int v) const { return getStatus(u, v) != NO_ROAD; }

const Road& Graph::getRoad(int u, int v) const {
    static const Road none = {NO_ROAD, 0, 0, 0};        // returned for a bad index (one shared empty road)
    if (u < 0 || u >= n || v < 0 || v >= n) return none;
    return matrix[u][v];
}

// Count `people` walking on road u-v (used by the bottleneck report).
void Graph::addLoad(int u, int v, int people) {
    if (!hasRoad(u, v)) return;
    matrix[u][v].load += people;
    matrix[v][u].load += people;
}

void Graph::clearLoads() {
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) matrix[i][j].load = 0;
}

// Time to walk road u-v right now, in seconds.
// Example: baseCost 10 -> OPEN 10, CONGESTED 15, HAZARDOUS 30, BLOCKED INF (cannot be used).
int Graph::getCost(int u, int v) const {
    if (!hasRoad(u, v)) return INF;
    int c = matrix[u][v].baseCost;
    switch (matrix[u][v].status) {
        case OPEN:      return c;
        case CONGESTED: return (c * 3 + 1) / 2;         // x 1.5, rounded (only whole numbers: no float needed)
        case HAZARDOUS: return c * 3;
        default:        return INF;                     // BLOCKED
    }
}

// Dijkstra with an array (no heap): each round picks the closest unfinished node.  O(V^2)
//
// HOW IT WORKS (in simple words):
//   1. Every place starts at "infinitely far" (INF), except src which is 0 seconds away.
//   2. Each round: pick the closest place u that is not "done" yet. Its time is now final.
//   3. Look at every road u-v. If going through u reaches v faster than before, save the new
//      time in dist[v] and remember u in parent[v] ("I reached v from u").
//   4. Repeat until every reachable place is done.
//   Picking the closest place takes O(V) and happens V times, so the total is O(V^2).
void Graph::dijkstra(int src, int dist[], int parent[]) const {
    bool* done = new bool[n];                           // done[v] = shortest time to v is final
    for (int i = 0; i < n; i++) {
        dist[i] = INF;
        parent[i] = -1;
        done[i] = false;
    }
    if (src < 0 || src >= n) {                          // bad start: everything stays unreachable
        delete[] done;
        return;
    }
    dist[src] = 0;
    for (int round = 0; round < n; round++) {
        int u = -1;                                     // closest node not finished yet
        for (int i = 0; i < n; i++)
            if (!done[i] && dist[i] < INF && (u == -1 || dist[i] < dist[u])) u = i;
        if (u == -1) break;                             // everything left is unreachable
        done[u] = true;
        if (!canExpand(u, src)) continue;               // a route may END at a building, not pass through
        for (int v = 0; v < n; v++) {
            int c = getCost(u, v);
            if (done[v] || c >= INF) continue;          // finished already, or no usable road
            if (dist[u] + c < dist[v]) {                // found a shorter way to v through u
                dist[v] = dist[u] + c;
                parent[v] = u;
            }
        }
    }
    delete[] done;
}

// Follow parent[] back from dest to src, pushing each node on a stack, then pop them so the
// route comes out in the right order (src first).
// Example: parent says S <- J2 <- J1 <- H9. Push S, J2, J1, H9; pop gives H9, J1, J2, S.
// Returns how many places are in path[], or 0 if dest cannot be reached.
int Graph::buildPath(int src, int dest, const int parent[], int path[]) const {
    if (src < 0 || src >= n || dest < 0 || dest >= n) return 0;
    if (src == dest) {                                  // route of one place
        path[0] = src;
        return 1;
    }
    if (parent[dest] == -1) return 0;                   // dest was not reached
    Stack<int, MAX_LOCATIONS> st;
    int v = dest;
    while (v != -1 && v != src) {                       // walk backwards: dest -> ... -> src
        st.push(v);
        v = parent[v];
    }
    if (v != src) return 0;                             // safety check
    st.push(src);
    int len = 0, x;
    while (st.pop(x)) path[len++] = x;                  // the stack reverses the order for us
    return len;
}
