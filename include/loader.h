// loader.h - read + validate the campus file (Ayesha)
#ifndef LOADER_H
#define LOADER_H

#include <string>
#include "models.h"
#include "graph.h"
#include "avl.h"

// data/campus_small.txt has five sections, in this order:
//   LOCATIONS n   then n rows: id code name type population      e.g. 45 FCSE_FEE FCSE/FEE BUILDING 300
//   ROADS n       then n rows: from to baseCost capacity status   e.g. 45 44 16 120 OPEN
//   SHELTERS n    then n rows: locationId capacity                e.g. 12 5600
//   TEAMS n       then n rows: id code type locationId            e.g. 0 AMB1 AMBULANCE 73
//   INCIDENTS n   then n rows: id locationId kind severity affected timeReceived   e.g. 0 45 FIRE 5 300 0
// Fields are separated by spaces (read them with >>). Lines starting with '#' and empty lines are skipped.
// Names contain no spaces: show '_' as a space.
//
// Bad rows print "[REJECTED] line N: reason" and are skipped. Checks: section count matches rows,
// id equals its row number, road ends exist, no self-loop or duplicate road, cost and capacity > 0,
// status/type words valid, shelter location has type SHELTER, team/incident location exists,
// severity 1..5, affected >= 0.
//
// Creates the graph (g = new Graph(n)) after reading "LOCATIONS n", fills d.shelterAt[],
// puts every location code into codeIndex and every incident key (incidentKey) into incIndex.
// Returns false if the file cannot be opened or a section is missing.
bool loadCampus(const std::string& file, CampusData& d, Graph*& g,
                AVLTree& codeIndex, AVLTree& incIndex);

// Optional: apply data/scenario_emergency.txt while the program runs. Lines:
//   ROAD codeA codeB STATUS     e.g. ROAD J4 J8 BLOCKED
//   SHELTER code UNSAFE         e.g. SHELTER S_PLAZA UNSAFE
// Returns number of lines applied.
int applyScenario(const std::string& file, CampusData& d, Graph& g, const AVLTree& codeIndex);

// Helpers
bool parseStatus(const std::string& s, RoadStatus& out);
bool parseLocationType(const std::string& s, LocationType& out);   // BUILDING GATE SHELTER JUNCTION
bool parseTeamType(const std::string& s, TeamType& out);           // AMBULANCE FIRE SECURITY
std::string statusName(RoadStatus s);
std::string displayName(const std::string& fileName);              // "Hostel_10" -> "Hostel 10"
std::string incidentKey(int id);                                   // 7 -> "I007" (sorts correctly in the AVL)

// Writes a random campus of n locations in the SAME five-section format (performance test)
bool generateDataset(int n, const std::string& file);

#endif