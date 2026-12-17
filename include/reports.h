// reports.h - all report screens (Ayesha). Uses sorting.h for at least two reports.
// Units: walking times in seconds, road capacity in people per minute.
//
// WHAT THIS PART DOES:
//   Only READS the data (const) and prints summaries. A report never changes anything.
#ifndef REPORTS_H
#define REPORTS_H

#include <string>
#include "models.h"
#include "graph.h"
#include "eventlog.h"

void reportAssignments(const CampusData& d);                     // every active "building -> shelter" assignment
void reportUnserved(const CampusData& d, const Graph& g);        // people who still have no shelter, and why
void reportShelterUtilization(const CampusData& d);              // mergeSort, fullest first
// Risk score of a place = sum of (severity*1000 + affected) of its open incidents + its unserved people.
// Places cut off from every safe shelter are marked. Sorted with insertionSort, highest first.
void reportHighRiskZones(const CampusData& d, const Graph& g);
void reportResources(const CampusData& d);                       // every rescue team: free or busy
// Bottleneck = people routed on a road / its capacity per minute = minutes needed to clear it.
// Sorted with mergeSort, largest first.
void reportBottlenecks(const CampusData& d, const Graph& g);
void reportEventLog(const EventLog& log);

// Runs BFS, DFS, Dijkstra, heap, AVL and both sorts on the campus file and on a generated
// large file (generateDataset), and prints the average time of each
void runPerformanceTest(const std::string& campusFile, const std::string& largeFile);

#endif
