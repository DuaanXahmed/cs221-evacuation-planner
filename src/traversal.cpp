// traversal.cpp - BFS and DFS on the campus graph (Duaan)
//
// BFS (Breadth-First Search): spreads out like a ripple in water, nearest "levels" first.
//      Uses a QUEUE. Answers: "which places can I reach from here?"
// DFS (Depth-First Search): goes as deep as possible along one road before coming back.
//      Uses RECURSION (the function calls itself). Answers: "how many separate zones does the map have?"
#include "graph.h"
#include "queue.h"

// BFS: visit places level by level from src using a queue.
// Uses the routing rule: it can reach a building or shelter but does not walk through one.
// Blocked roads are not used. Returns how many places were reached (including src).   O(V^2)
//
// Steps: mark src and put it in the queue. Then, until the queue is empty: take the front place u,
// and put every unvisited neighbour v of u into the queue (marking it so it is added only once).
int Graph::bfsReachable(int src, bool visited[]) const {
    for (int i = 0; i < n; i++) visited[i] = false;
    if (src < 0 || src >= n) return 0;
    Queue<int, MAX_LOCATIONS> q;                       // each place enters the queue at most once
    visited[src] = true;
    q.enqueue(src);
    int reached = 1;
    int u;
    while (q.dequeue(u)) {
        if (!canExpand(u, src)) continue;              // reached a building: stop here
        for (int v = 0; v < n; v++) {                  // check every possible neighbour (matrix row)
            if (!visited[v] && hasRoad(u, v) && getStatus(u, v) != BLOCKED) {
                visited[v] = true;
                q.enqueue(v);
                reached++;
            }
        }
    }
    return reached;
}

// DFS (recursive): mark every place connected to u with zone number compId.
// comp[v] == -1 means "not visited yet".
void Graph::dfsVisit(int u, int compId, int comp[]) const {
    comp[u] = compId;
    for (int v = 0; v < n; v++)
        if (comp[v] == -1 && hasRoad(u, v) && getStatus(u, v) != BLOCKED)
            dfsVisit(v, compId, comp);                 // go deeper first, come back later
}

// Splits the map into zones: places in the same zone are joined by roads that are not blocked.
// (Physical connection only; the routing rule is not used here.)  Returns number of zones.  O(V^2)
// Example: if all roads are open, everything is one zone (1). Blocking the only road to a hostel
// makes that hostel its own zone (2).
int Graph::dfsComponents(int comp[]) const {
    for (int i = 0; i < n; i++) comp[i] = -1;
    int zones = 0;
    for (int i = 0; i < n; i++) {
        if (comp[i] == -1) {                           // not in any zone yet: it starts a new zone
            dfsVisit(i, zones, comp);
            zones++;
        }
    }
    return zones;
}
