// traversal.cpp - BFS and DFS on the campus graph (Duaan)
#include "graph.h"
#include "queue.h"

// BFS: visit places level by level from src using a queue.
// Uses the routing rule: it can reach a building or shelter but does not walk through one.
// Blocked roads are not used. Returns how many places were reached (including src).   O(V^2)
int Graph::bfsReachable(int src, bool visited[]) const {
    for (int i = 0; i < n; i++) visited[i] = false;
    if (src < 0 || src >= n) return 0;
    Queue<int, MAX_LOCATIONS> q;
    visited[src] = true;
    q.enqueue(src);
    int reached = 1;
    int u;
    while (q.dequeue(u)) {
        if (!canExpand(u, src)) continue;              // reached a building: stop here
        for (int v = 0; v < n; v++) {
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
void Graph::dfsVisit(int u, int compId, int comp[]) const {
    comp[u] = compId;
    for (int v = 0; v < n; v++)
        if (comp[v] == -1 && hasRoad(u, v) && getStatus(u, v) != BLOCKED)
            dfsVisit(v, compId, comp);
}

// Splits the map into zones: places in the same zone are joined by roads that are not blocked.
// (Physical connection only; the routing rule is not used here.)  Returns number of zones.  O(V^2)
int Graph::dfsComponents(int comp[]) const {
    for (int i = 0; i < n; i++) comp[i] = -1;
    int zones = 0;
    for (int i = 0; i < n; i++) {
        if (comp[i] == -1) {
            dfsVisit(i, zones, comp);
            zones++;
        }
    }
    return zones;
}
