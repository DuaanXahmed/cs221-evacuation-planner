// models.h - shared data types (agreed by all three, change only together)
#ifndef MODELS_H
#define MODELS_H

#include <string>

// ---------- Limits ----------
const int MAX_LOCATIONS = 500;   // large dataset test uses up to 300-500
const int MAX_SHELTERS  = 50;
const int MAX_TEAMS     = 50;
const int MAX_INCIDENTS = 500;
const int INF = 1000000000;      // "no route" cost

// ---------- Enums ----------
enum LocationType   { BUILDING, GATE, SHELTER_POINT, JUNCTION };
enum RoadStatus     { NO_ROAD = 0, OPEN, CONGESTED, BLOCKED, HAZARDOUS };
enum TeamStatus     { TEAM_FREE, TEAM_BUSY };
enum IncidentStatus { WAITING, DISPATCHED, COMPLETED, CANCELLED };

// ---------- Records ----------
struct Location {
    std::string id;          // e.g. "L05"
    std::string name;        // e.g. "CS Block"
    LocationType type;
    int people;              // people currently here (need evacuation)
};

struct Road {                // one cell of the adjacency matrix
    RoadStatus status;
    int distance;            // metres
    int capacity;            // max people the road can carry
    int load;                // people currently routed on it (for bottlenecks)
};

struct Shelter {
    std::string id;          // e.g. "S1"
    int locIndex;            // index of its Location in the graph
    int capacity;
    int occupancy;
    bool safe;               // false = unsafe, never allocate here
};

struct Incident {
    std::string id;          // e.g. "I01"
    int locIndex;
    std::string type;        // "Fire", "Gas leak", ...
    int severity;            // 1..5
    int people;              // affected population
    int timeReceived;        // simple counter / minutes
    int priority;            // computePriority(severity, people)
    IncidentStatus status;
    int teamIndex;           // -1 if none assigned
};

struct Team {
    std::string id;          // e.g. "R4"
    std::string name;        // e.g. "Medical Unit"
    int locIndex;            // current location
    TeamStatus status;
    int incidentIndex;       // -1 if free
};

struct Allocation {          // one evacuation assignment
    int fromLoc;             // building index
    int shelterIndex;        // index in shelters[]
    int people;
    int routeCost;
};

// ---------- Undo record (Duaan's undo stack) ----------
enum UndoType { UNDO_ROAD_STATUS, UNDO_SHELTER_CAPACITY };
struct UndoAction {
    UndoType type;
    int a, b;                // road: from, to | shelter: shelterIndex, unused
    int oldValue;            // old RoadStatus or old capacity
};

// ---------- All campus data in one place ----------
// Declare ONE global object in main.cpp (too big for the stack).
struct CampusData {
    Location   locations[MAX_LOCATIONS];   int locCount = 0;
    Shelter    shelters[MAX_SHELTERS];     int shelterCount = 0;
    Team       teams[MAX_TEAMS];           int teamCount = 0;
    Incident   incidents[MAX_INCIDENTS];   int incidentCount = 0;
    Allocation allocations[MAX_LOCATIONS * 4]; int allocCount = 0;
    int clock = 0;                         // increases with each event
};

#endif
