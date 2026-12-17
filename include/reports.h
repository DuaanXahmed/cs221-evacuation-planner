// reports.h - all report screens (Ayesha). Uses sorting.h for at least two reports.
// Units: walking times in seconds, road capacity in people per minute.
#ifndef REPORTS_H
#define REPORTS_H

#include <string>
#include "models.h"
#include "graph.h"
#include "eventlog.h"

void reportAssignments(const CampusData& d);
void reportUnserved(const CampusData& d, const Graph& g);
void reportShelterUtilization(const CampusData& d);              // mergeSort, highest % first
void reportHighRiskZones(const CampusData& d, const Graph& g);   // insertionSort
void reportResources(const CampusData& d);
// Bottleneck = road load / capacity = minutes needed to clear it; largest first
void reportBottlenecks(const CampusData& d, const Graph& g);
void reportEventLog(const EventLog& log);

// Runs BFS, DFS, Dijkstra, heap, AVL and both sorts on the campus file and on a generated
// large file (generateDataset), and prints the times
void runPerformanceTest(const std::string& campusFile, const std::string& largeFile);

#endif