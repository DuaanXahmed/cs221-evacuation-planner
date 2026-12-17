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
// Fields are separated by spaces. Lines starting with '#' and empty lines are skipped.
// Names contain no spaces: show '_' as a space.
//
// Bad rows print "[REJECTED] line N: reason" and are skipped. Checks: section count matches rows,
// id equals its row number, road ends exist, no self-loop or duplicate road, cost and capacity > 0,
// status/type words valid, shelter location has type SHELTER, team/incident location exists,
// severity 1..5, affected >= 0.
//
// Deletes any old graph in g and creates the new one (g = new Graph(n)) after the LOCATIONS section,
// fills d.shelterAt[], puts every location code into codeIndex and every incident key (incidentKey)
// into incIndex (both trees should start empty).
// Returns false if the file cannot be opened, the sections are out of order, or a section is missing.
bool loadCampus(const std::string& file, CampusData& d, Graph*& g,
                AVLTree& codeIndex, AVLTree& incIndex);

// One line of data/scenario_emergency.txt:
//   ROAD codeA codeB STATUS     e.g. ROAD J4 J8 BLOCKED
//   SHELTER code UNSAFE|SAFE    e.g. SHELTER S_PLAZA UNSAFE
struct ScenarioChange {
    bool isRoad;             // true = road status change, false = shelter safety change
    int a, b;                // road ends (location indexes)
    RoadStatus status;       // new road status
    int shelterIndex;        // index in d.shelters
    bool safe;               // new shelter safety
};
// Reads and checks the scenario file; does NOT apply it (main.cpp applies each change, so it gets
// the same undo + event log as the menu). Returns number of valid changes, -1 if the file cannot open.
int loadScenario(const std::string& file, const CampusData& d, const Graph& g, const AVLTree& codeIndex,
                 ScenarioChange out[], int maxOut);

// Helpers
bool toInt(const std::string& s, int& out);                        // whole string must be a number
bool parseStatus(const std::string& s, RoadStatus& out);
bool parseLocationType(const std::string& s, LocationType& out);   // BUILDING GATE SHELTER JUNCTION
bool parseTeamType(const std::string& s, TeamType& out);           // AMBULANCE FIRE SECURITY
std::string statusName(RoadStatus s);
std::string locationTypeName(LocationType t);
std::string teamTypeName(TeamType t);
std::string displayName(const std::string& fileName);              // "Hostel_10" -> "Hostel 10"
std::string incidentKey(int id);                                   // 7 -> "I007" (sorts correctly in the AVL)

// Writes a random campus of n locations (10..MAX_LOCATIONS) in the SAME five-section format,
// for the performance test. Always the same file for the same n (fixed random seed).
bool generateDataset(int n, const std::string& file);

#endif
