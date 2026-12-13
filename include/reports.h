// reports.h - all report screens (Ayesha). Uses sorting.h for at least two reports.
#ifndef REPORTS_H
#define REPORTS_H

#include "models.h"
#include "graph.h"
#include "eventlog.h"

void reportAssignments(const CampusData& d);
void reportUnserved(const CampusData& d, const Graph& g);
void reportShelterUtilization(const CampusData& d);   // mergeSort, highest % first
void reportHighRiskZones(const CampusData& d, const Graph& g);   // insertionSort
void reportResources(const CampusData& d);
void reportBottlenecks(const CampusData& d, const Graph& g);     // load > capacity
void reportEventLog(const EventLog& log);

// Runs BFS, DFS, Dijkstra, heap, AVL, both sorts on two dataset sizes and prints times
void runPerformanceTest();

#endif
