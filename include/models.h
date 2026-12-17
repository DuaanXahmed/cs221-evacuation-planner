// models.h - shared data types (agreed by all three, change only together)
//
// WHAT THIS FILE IS:
//   The "records" of the program. Every other file uses these structs, so they are kept in one place.
//   It matches data/campus_small.txt: numeric IDs 0..n-1, costs in walking seconds.
//
// HOW THE DATA IS KEPT:
//   Everything lives in ONE big object of type CampusData (made in main.cpp).
//   Records are stored in plain arrays and found by their index (position in the array).
//   Example: campus.locations[45] is FCSE_FEE, and 45 is also its node number in the graph.
#ifndef MODELS_H
#define MODELS_H

#include <string>

// ---------- Limits (size of the arrays) ----------
const int MAX_LOCATIONS = 500;   // campus has 122; performance test uses up to 500
const int MAX_SHELTERS  = 50;
const int MAX_TEAMS     = 50;
const int MAX_INCIDENTS = 500;
const int MAX_ALLOCATIONS = MAX_LOCATIONS * 4;   // room for many "building -> shelter" assignments
const int INF = 1000000000;      // "no route" cost (infinity): bigger than any real route

// ---------- Enums (words used in the data file) ----------
// An enum gives names to numbers. BUILDING is 0, GATE is 1, and so on.
enum LocationType   { BUILDING, GATE, SHELTER, JUNCTION };            // JUNCTION = a point where paths meet
enum RoadStatus     { NO_ROAD = 0, OPEN, CONGESTED, BLOCKED, HAZARDOUS };   // NO_ROAD = no road here (0)
enum TeamType       { AMBULANCE, FIRE, SECURITY };
enum TeamStatus     { TEAM_FREE, TEAM_BUSY };
enum IncidentStatus { WAITING, DISPATCHED, COMPLETED, CANCELLED };    // DISPATCHED = a team was sent

// ---------- Records ----------
struct Location {                 // file row: id code name type population
    int id;                       // 0..n-1, same as its index in the graph
    std::string code;             // e.g. "FCSE_FEE", "S_GRND" (what the user types)
    std::string name;             // e.g. "FCSE/FEE" ('_' in the file shown as a space)
    LocationType type;
    int people;                   // people here who need evacuating
};

struct Road {                     // one cell of the adjacency matrix; file row: from to baseCost capacity status
    RoadStatus status;
    int baseCost;                 // walking time in seconds (length / 1.3 m/s)
    int capacity;                 // people per minute the path can carry
    int load;                     // people currently routed on it (for bottlenecks)
};

struct Shelter {                  // file row: locationId capacity
    int locIndex;                 // its Location / graph index
    int capacity;                 // most people it can hold
    int occupancy = 0;            // people placed in it now; not in the file, starts empty
    bool safe = true;             // not in the file, starts safe; never allocate to an unsafe shelter
};

struct Team {                     // file row: id code type locationId
    int id;
    std::string code;             // e.g. "AMB1"
    TeamType type;
    int locIndex;                 // where the team is now (a location index)
    TeamStatus status = TEAM_FREE;
    int incidentIndex = -1;       // the incident it is working on; -1 if free
};

struct Incident {                 // file row: id locationId kind severity affected timeReceived
    int id;                       // same as its index in incidents[]
    int locIndex;                 // where it happened
    std::string kind;             // FIRE, GAS_LEAK, MEDICAL, STRUCTURAL, WEATHER
    int severity;                 // 1..5 (5 = worst)
    int affected;                 // people affected
    int timeReceived;             // when it was reported (smaller = earlier)
    int priority = 0;             // computePriority(severity, affected), for display
    IncidentStatus status = WAITING;
    int teamIndex = -1;           // team sent to it; -1 if no team assigned
};

struct Allocation {               // one evacuation assignment: "these people go from this building to this shelter"
    int fromLoc;                  // building index
    int shelterIndex;             // index in shelters[]
    int people;                   // how many people
    int routeCost;                // walking time of the route, in seconds
    bool active = true;           // false after it is cancelled (the slot can be reused later)
};

// ---------- Undo record (Duaan's undo stack) ----------
// Before a change is made, the OLD value is saved here and pushed on the undo stack.
// Undo pops the newest record and puts the old value back.
enum UndoType { UNDO_ROAD_STATUS, UNDO_SHELTER_CAPACITY, UNDO_SHELTER_SAFE };
struct UndoAction {
    UndoType type;                // what kind of change it was
    int a, b;                     // road: from, to | shelter: shelterIndex, unused
    int oldValue;                 // old RoadStatus, old capacity, or old safe (1/0)
};

// ---------- All campus data in one place ----------
// Declare ONE global object in main.cpp (too big for the stack).
// Each array has a count next to it: only the first `count` items are in use.
struct CampusData {
    Location   locations[MAX_LOCATIONS];   int locCount = 0;
    Shelter    shelters[MAX_SHELTERS];     int shelterCount = 0;
    Team       teams[MAX_TEAMS];           int teamCount = 0;
    Incident   incidents[MAX_INCIDENTS];   int incidentCount = 0;
    Allocation allocations[MAX_ALLOCATIONS]; int allocCount = 0;
    int shelterAt[MAX_LOCATIONS];          // location index -> index in shelters[], -1 if not a shelter
    int clock = 0;                         // a simple time counter: goes up by 1 with each event

    CampusData() {                         // constructor: runs when the object is made
        for (int i = 0; i < MAX_LOCATIONS; i++) shelterAt[i] = -1;   // no shelters yet
    }
};

#endif
