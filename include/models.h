// models.h - shared data types (agreed by all three, change only together)
// Matches data/campus_small.txt: numeric IDs 0..n-1, costs in walking seconds.
#ifndef MODELS_H
#define MODELS_H

#include <string>

// ---------- Limits ----------
const int MAX_LOCATIONS = 500;   // campus has 122; performance test uses up to 500
const int MAX_SHELTERS  = 50;
const int MAX_TEAMS     = 50;
const int MAX_INCIDENTS = 500;
const int MAX_ALLOCATIONS = MAX_LOCATIONS * 4;
const int INF = 1000000000;      // "no route" cost

// ---------- Enums (words used in the data file) ----------
enum LocationType   { BUILDING, GATE, SHELTER, JUNCTION };
enum RoadStatus     { NO_ROAD = 0, OPEN, CONGESTED, BLOCKED, HAZARDOUS };
enum TeamType       { AMBULANCE, FIRE, SECURITY };
enum TeamStatus     { TEAM_FREE, TEAM_BUSY };
enum IncidentStatus { WAITING, DISPATCHED, COMPLETED, CANCELLED };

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
    int capacity;
    int occupancy = 0;            // not in the file, starts empty
    bool safe = true;             // not in the file, starts safe; never allocate to an unsafe shelter
};

struct Team {                     // file row: id code type locationId
    int id;
    std::string code;             // e.g. "AMB1"
    TeamType type;
    int locIndex;                 // current location
    TeamStatus status = TEAM_FREE;
    int incidentIndex = -1;       // -1 if free
};

struct Incident {                 // file row: id locationId kind severity affected timeReceived
    int id;
    int locIndex;
    std::string kind;             // FIRE, GAS_LEAK, MEDICAL, STRUCTURAL, WEATHER
    int severity;                 // 1..5
    int affected;                 // people affected
    int timeReceived;
    int priority = 0;             // computePriority(severity, affected), for display
    IncidentStatus status = WAITING;
    int teamIndex = -1;           // -1 if no team assigned
};

struct Allocation {               // one evacuation assignment
    int fromLoc;                  // building index
    int shelterIndex;             // index in shelters[]
    int people;
    int routeCost;                // seconds
    bool active = true;           // false after cancelAllocation()
};

// ---------- Undo record (Duaan's undo stack) ----------
enum UndoType { UNDO_ROAD_STATUS, UNDO_SHELTER_CAPACITY, UNDO_SHELTER_SAFE };
struct UndoAction {
    UndoType type;
    int a, b;                     // road: from, to | shelter: shelterIndex, unused
    int oldValue;                 // old RoadStatus, old capacity, or old safe (1/0)
};

// ---------- All campus data in one place ----------
// Declare ONE global object in main.cpp (too big for the stack).
struct CampusData {
    Location   locations[MAX_LOCATIONS];   int locCount = 0;
    Shelter    shelters[MAX_SHELTERS];     int shelterCount = 0;
    Team       teams[MAX_TEAMS];           int teamCount = 0;
    Incident   incidents[MAX_INCIDENTS];   int incidentCount = 0;
    Allocation allocations[MAX_ALLOCATIONS]; int allocCount = 0;
    int shelterAt[MAX_LOCATIONS];          // location index -> index in shelters[], -1 if not a shelter
    int clock = 0;                         // increases with each event

    CampusData() {
        for (int i = 0; i < MAX_LOCATIONS; i++) shelterAt[i] = -1;
    }
};

#endif
