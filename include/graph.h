// graph.h - campus network (adjacency matrix)
// graph.cpp     -> Sadaan (matrix, cost rule, Dijkstra, route rebuild)
// traversal.cpp -> Duaan  (BFS, DFS)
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
    explicit Graph(int n);
    ~Graph();
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;

    int  size() const;
    void setType(int v, LocationType t);
    LocationType getType(int v) const;

    // Routing rule: a route may start or end at a BUILDING or SHELTER but never pass through one
    // (otherwise routes cut through buildings such as GIKI Cafe or the School).
    // Dijkstra and BFS only expand node u if canExpand(u, src) is true.
    bool canExpand(int u, int src) const { return u == src || type[u] == JUNCTION || type[u] == GATE; }

    // ----- Roads (Sadaan) -----
    bool addRoad(int u, int v, int baseCost, int capacity, RoadStatus s);  // undirected, baseCost in seconds
    bool removeRoad(int u, int v);
    bool setStatus(int u, int v, RoadStatus s);
    RoadStatus getStatus(int u, int v) const;
    bool hasRoad(int u, int v) const;
    const Road& getRoad(int u, int v) const;
    void addLoad(int u, int v, int people);
    void clearLoads();

    // Cost rule (seconds): OPEN = baseCost, CONGESTED = baseCost x 1.5 rounded = (baseCost*3+1)/2,
    // HAZARDOUS = baseCost*3, BLOCKED or NO_ROAD = INF
    int  getCost(int u, int v) const;

    // ----- Shortest path (Sadaan) -----
    void dijkstra(int src, int dist[], int parent[]) const;           // O(V^2), uses canExpand
    // Rebuilds src -> dest using a Stack; returns path length, 0 if no route
    int  buildPath(int src, int dest, const int parent[], int path[]) const;

    // ----- Traversal (Duaan) -----
    // Marks visited[] reachable from src (BFS with Queue, uses canExpand); returns count
    int  bfsReachable(int src, bool visited[]) const;
    // Fills comp[i] with zone number over roads that are not BLOCKED; returns number of zones (recursive DFS)
    int  dfsComponents(int comp[]) const;
};

#endif
