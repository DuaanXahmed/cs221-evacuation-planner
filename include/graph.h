// graph.h - campus network (adjacency matrix)
// graph.cpp     -> Sadaan (matrix, cost rule, Dijkstra, route rebuild)
// traversal.cpp -> Duaan  (BFS, DFS)
//
// WHAT A GRAPH IS:
//   Places (nodes, also called vertices V) joined by roads (edges E).
//   Node number = location index (0..n-1).
//
// ADJACENCY MATRIX:
//   An n x n table. matrix[u][v] holds the road between place u and place v.
//   If there is no road, its status is NO_ROAD. Roads work both ways, so matrix[u][v] == matrix[v][u].
//   Checking "is there a road u-v?" is O(1), but looking at all neighbours of u is O(V).
#ifndef GRAPH_H
#define GRAPH_H

#include "models.h"

class Graph {
private:
    Road** matrix;           // matrix[u][v], allocated with new (n x n)
    LocationType* type;      // type of every node, needed for the routing rule
    int n;                   // number of locations ("LOCATIONS n" in the file)

    void dfsVisit(int u, int compId, int comp[]) const;   // recursive (Duaan)

public:
    explicit Graph(int n);                       // makes an empty graph with n places and no roads
    ~Graph();                                    // frees the matrix memory
    Graph(const Graph&) = delete;                // no copies (a copy would share and double-free the memory)
    Graph& operator=(const Graph&) = delete;

    int  size() const;                           // number of places
    void setType(int v, LocationType t);
    LocationType getType(int v) const;

    // Routing rule: a route may start or end at a BUILDING or SHELTER but never pass through one
    // (otherwise routes cut through buildings such as GIKI Cafe or the School).
    // Dijkstra and BFS only expand node u if canExpand(u, src) is true.
    // "expand u" = look at u's roads and go further from u.
    bool canExpand(int u, int src) const { return u == src || type[u] == JUNCTION || type[u] == GATE; }

    // ----- Roads (Sadaan) -----
    bool addRoad(int u, int v, int baseCost, int capacity, RoadStatus s);  // undirected, baseCost in seconds
    bool removeRoad(int u, int v);
    bool setStatus(int u, int v, RoadStatus s);  // e.g. mark a road BLOCKED
    RoadStatus getStatus(int u, int v) const;    // NO_ROAD if there is no road
    bool hasRoad(int u, int v) const;
    const Road& getRoad(int u, int v) const;
    void addLoad(int u, int v, int people);      // count people routed over this road
    void clearLoads();                           // set every road's load back to 0

    // Cost rule (seconds): OPEN = baseCost, CONGESTED = baseCost x 1.5 rounded = (baseCost*3+1)/2,
    // HAZARDOUS = baseCost*3, BLOCKED or NO_ROAD = INF
    int  getCost(int u, int v) const;

    // ----- Shortest path (Sadaan) -----
    // After dijkstra(src): dist[v] = shortest time from src to v (INF if unreachable),
    // parent[v] = the place just before v on that shortest route (-1 if none).
    void dijkstra(int src, int dist[], int parent[]) const;           // O(V^2), uses canExpand
    // Rebuilds src -> dest using a Stack; returns path length, 0 if no route
    int  buildPath(int src, int dest, const int parent[], int path[]) const;

    // ----- Traversal (Duaan) -----
    // Marks visited[] reachable from src (BFS with Queue, uses canExpand); returns count
    int  bfsReachable(int src, bool visited[]) const;
    // Fills comp[i] with zone number over roads that are not BLOCKED; returns number of zones (recursive DFS)
    // (a "zone" = connected component = a group of places joined to each other by usable roads)
    int  dfsComponents(int comp[]) const;
};

#endif
