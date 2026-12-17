// loader.cpp - read + validate the campus file, scenario file, test-data generator (Ayesha)
#include "loader.h"
#include "color.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

// ---------------- small helpers ----------------

bool toInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    char* end = nullptr;
    long v = std::strtol(s.c_str(), &end, 10);
    if (*end != '\0' || v < -1000000000L || v > 1000000000L) return false;   // junk or too big
    out = (int)v;
    return true;
}

bool parseStatus(const std::string& s, RoadStatus& out) {
    if (s == "OPEN")      { out = OPEN;      return true; }
    if (s == "CONGESTED") { out = CONGESTED; return true; }
    if (s == "BLOCKED")   { out = BLOCKED;   return true; }
    if (s == "HAZARDOUS") { out = HAZARDOUS; return true; }
    return false;
}

bool parseLocationType(const std::string& s, LocationType& out) {
    if (s == "BUILDING") { out = BUILDING; return true; }
    if (s == "GATE")     { out = GATE;     return true; }
    if (s == "SHELTER")  { out = SHELTER;  return true; }
    if (s == "JUNCTION") { out = JUNCTION; return true; }
    return false;
}

bool parseTeamType(const std::string& s, TeamType& out) {
    if (s == "AMBULANCE") { out = AMBULANCE; return true; }
    if (s == "FIRE")      { out = FIRE;      return true; }
    if (s == "SECURITY")  { out = SECURITY;  return true; }
    return false;
}

std::string statusName(RoadStatus s) {
    switch (s) {
        case OPEN:      return "OPEN";
        case CONGESTED: return "CONGESTED";
        case BLOCKED:   return "BLOCKED";
        case HAZARDOUS: return "HAZARDOUS";
        default:        return "NO_ROAD";
    }
}

std::string locationTypeName(LocationType t) {
    switch (t) {
        case BUILDING: return "BUILDING";
        case GATE:     return "GATE";
        case SHELTER:  return "SHELTER";
        default:       return "JUNCTION";
    }
}

std::string teamTypeName(TeamType t) {
    switch (t) {
        case AMBULANCE: return "AMBULANCE";
        case FIRE:      return "FIRE";
        default:        return "SECURITY";
    }
}

std::string displayName(const std::string& fileName) {
    std::string s = fileName;
    for (char& c : s)
        if (c == '_') c = ' ';
    return s;
}

std::string incidentKey(int id) {
    std::string s = std::to_string(id);
    while (s.size() < 3) s = "0" + s;            // 7 -> "007" so keys sort in number order
    return "I" + s;
}

static void reject(int lineNo, const std::string& why) {
    std::cout << paint("[REJECTED]", C_BAD) << " line " << lineNo << ": " << why << "\n";
}

static Graph* makeGraph(const CampusData& d) {    // build the graph once all locations are known
    Graph* g = new Graph(d.locCount);
    for (int i = 0; i < d.locCount; i++) g->setType(i, d.locations[i].type);
    return g;
}

// ---------------- campus file ----------------

bool loadCampus(const std::string& file, CampusData& d, Graph*& g, AVLTree& codeIndex, AVLTree& incIndex) {
    std::ifstream in(file);
    if (!in) {
        std::cout << paint("[ERROR]", C_BAD) << " cannot open " << file << "\n";
        return false;
    }
    // start from empty data
    d.locCount = d.shelterCount = d.teamCount = d.incidentCount = d.allocCount = 0;
    for (int i = 0; i < MAX_LOCATIONS; i++) d.shelterAt[i] = -1;
    delete g;
    g = nullptr;

    const std::string names[5] = {"LOCATIONS", "ROADS", "SHELTERS", "TEAMS", "INCIDENTS"};
    bool seen[5] = {false, false, false, false, false};
    int section = -1;                    // which section we are in (index into names), -1 = none yet
    int expected = 0, got = 0;           // rows promised by the section line / rows found
    int roads = 0, rejected = 0, maxTime = -1;
    std::string line;
    int lineNo = 0;

    while (std::getline(in, line)) {
        lineNo++;
        std::istringstream ss(line);
        std::string tok[8];
        int nt = 0;
        std::string t;
        while (ss >> t) {                // split the line into words (at most 8 kept)
            if (nt < 8) tok[nt] = t;
            nt++;
        }
        if (nt == 0 || tok[0][0] == '#') continue;                    // empty line or comment

        // ----- section line, e.g. "ROADS 146" -----
        int sec = -1;
        for (int k = 0; k < 5; k++)
            if (tok[0] == names[k]) sec = k;
        if (sec != -1) {
            int n;
            if (nt != 2 || !toInt(tok[1], n) || n < 0) {
                std::cout << paint("[ERROR]", C_BAD) << " line " << lineNo << ": expected \"" << names[sec] << " <count>\"\n";
                return false;
            }
            if (sec <= section) {
                std::cout << paint("[ERROR]", C_BAD) << " line " << lineNo << ": section " << names[sec] << " is out of order\n";
                return false;
            }
            if (section != -1 && got != expected)
                std::cout << paint("[WARNING]", C_WARN) << " " << names[section] << " said " << expected << " rows but has " << got << "\n";
            if (sec > 0 && g == nullptr) g = makeGraph(d);            // locations are complete now
            section = sec;
            expected = n;
            got = 0;
            seen[sec] = true;
            continue;
        }
        if (section == -1) {
            reject(lineNo, "row before any section");
            rejected++;
            continue;
        }
        got++;
        std::string why = "";            // reason to reject this row; stays empty if the row is fine

        if (section == 0) {                                           // LOCATIONS: id code name type population
            int id = 0, pop = 0;
            LocationType lt = JUNCTION;
            if (nt != 5) why = "expected 5 fields: id code name type population";
            else if (d.locCount >= MAX_LOCATIONS) why = "too many locations";
            else if (!toInt(tok[0], id) || id != d.locCount)
                why = "id must be " + std::to_string(d.locCount) + " (ids go 0, 1, 2 ... in order)";
            else if (codeIndex.contains(tok[1])) why = "code " + tok[1] + " used twice";
            else if (!parseLocationType(tok[3], lt)) why = "unknown type " + tok[3];
            else if (!toInt(tok[4], pop) || pop < 0) why = "population must be a number >= 0";
            if (why == "") {
                Location& L = d.locations[d.locCount];
                L.id = id;
                L.code = tok[1];
                L.name = tok[2];
                L.type = lt;
                L.people = pop;
                codeIndex.insert(L.code, d.locCount);
                d.locCount++;
            }
        } else if (section == 1) {                                    // ROADS: from to baseCost capacity status
            int a = 0, b = 0, cost = 0, cap = 0;
            RoadStatus st = OPEN;
            if (nt != 5) why = "expected 5 fields: from to baseCost capacity status";
            else if (!toInt(tok[0], a) || !toInt(tok[1], b) || a < 0 || b < 0 || a >= d.locCount || b >= d.locCount)
                why = "road end is not a known location id";
            else if (a == b) why = "road from a place to itself";
            else if (g->hasRoad(a, b)) why = "duplicate road " + tok[0] + "-" + tok[1];
            else if (!toInt(tok[2], cost) || cost <= 0) why = "cost must be a number > 0";
            else if (!toInt(tok[3], cap) || cap <= 0) why = "capacity must be a number > 0";
            else if (!parseStatus(tok[4], st)) why = "unknown status " + tok[4];
            if (why == "") {
                g->addRoad(a, b, cost, cap, st);
                roads++;
            }
        } else if (section == 2) {                                    // SHELTERS: locationId capacity
            int loc = 0, cap = 0;
            if (nt != 2) why = "expected 2 fields: locationId capacity";
            else if (d.shelterCount >= MAX_SHELTERS) why = "too many shelters";
            else if (!toInt(tok[0], loc) || loc < 0 || loc >= d.locCount) why = "unknown location id";
            else if (d.locations[loc].type != SHELTER) why = "location " + tok[0] + " is not of type SHELTER";
            else if (d.shelterAt[loc] != -1) why = "shelter listed twice";
            else if (!toInt(tok[1], cap) || cap <= 0) why = "capacity must be a number > 0";
            if (why == "") {
                Shelter& S = d.shelters[d.shelterCount];
                S.locIndex = loc;
                S.capacity = cap;
                S.occupancy = 0;
                S.safe = true;
                d.shelterAt[loc] = d.shelterCount;
                d.shelterCount++;
            }
        } else if (section == 3) {                                    // TEAMS: id code type locationId
            int id = 0, loc = 0;
            TeamType tt = SECURITY;
            if (nt != 4) why = "expected 4 fields: id code type locationId";
            else if (d.teamCount >= MAX_TEAMS) why = "too many teams";
            else if (!toInt(tok[0], id) || id != d.teamCount) why = "team id must be " + std::to_string(d.teamCount);
            else if (!parseTeamType(tok[2], tt)) why = "unknown team type " + tok[2];
            else if (!toInt(tok[3], loc) || loc < 0 || loc >= d.locCount) why = "unknown location id";
            if (why == "") {
                Team& T = d.teams[d.teamCount];
                T.id = id;
                T.code = tok[1];
                T.type = tt;
                T.locIndex = loc;
                T.status = TEAM_FREE;
                T.incidentIndex = -1;
                d.teamCount++;
            }
        } else {                                                      // INCIDENTS: id loc kind severity affected time
            int id = 0, loc = 0, sev = 0, aff = 0, tm = 0;
            if (nt != 6) why = "expected 6 fields: id locationId kind severity affected timeReceived";
            else if (d.incidentCount >= MAX_INCIDENTS) why = "too many incidents";
            else if (!toInt(tok[0], id) || id != d.incidentCount) why = "incident id must be " + std::to_string(d.incidentCount);
            else if (!toInt(tok[1], loc) || loc < 0 || loc >= d.locCount) why = "unknown location id";
            else if (!toInt(tok[3], sev) || sev < 1 || sev > 5) why = "severity must be 1-5";
            else if (!toInt(tok[4], aff) || aff < 0) why = "affected must be a number >= 0";
            else if (!toInt(tok[5], tm) || tm < 0) why = "timeReceived must be a number >= 0";
            if (why == "") {
                Incident& I = d.incidents[d.incidentCount];
                I.id = id;
                I.locIndex = loc;
                I.kind = tok[2];
                I.severity = sev;
                I.affected = aff;
                I.timeReceived = tm;
                I.priority = sev * 1000 + aff;
                I.status = WAITING;
                I.teamIndex = -1;
                incIndex.insert(incidentKey(id), d.incidentCount);
                d.incidentCount++;
                if (tm > maxTime) maxTime = tm;
            }
        }
        if (why != "") {
            reject(lineNo, why);
            rejected++;
        }
    }
    if (section != -1 && got != expected)
        std::cout << paint("[WARNING]", C_WARN) << " " << names[section] << " said " << expected << " rows but has " << got << "\n";
    if (g == nullptr) g = makeGraph(d);                               // file had only LOCATIONS
    bool ok = true;
    for (int k = 0; k < 5; k++) {
        if (!seen[k]) {
            std::cout << paint("[ERROR]", C_BAD) << " section " << names[k] << " is missing\n";
            ok = false;
        }
    }
    d.clock = maxTime + 1;                                            // new events come after the file's
    std::cout << paint("[LOAD]", C_LOADER) << " " << file << ": " << d.locCount << " locations, " << roads << " roads, "
              << d.shelterCount << " shelters, " << d.teamCount << " teams, " << d.incidentCount
              << " incidents (" << rejected << " rows rejected)\n";
    return ok && d.locCount > 0;
}

// ---------------- scenario file ----------------

int loadScenario(const std::string& file, const CampusData& d, const Graph& g, const AVLTree& codeIndex,
                 ScenarioChange out[], int maxOut) {
    std::ifstream in(file);
    if (!in) {
        std::cout << paint("[ERROR]", C_BAD) << " cannot open " << file << "\n";
        return -1;
    }
    int n = 0, lineNo = 0;
    std::string line;
    while (std::getline(in, line)) {
        lineNo++;
        std::istringstream ss(line);
        std::string w[5];
        int nw = 0;
        std::string t;
        while (ss >> t) {
            if (nw < 5) w[nw] = t;
            nw++;
        }
        if (nw == 0 || w[0][0] == '#') continue;
        if (n >= maxOut) {
            reject(lineNo, "too many changes");
            continue;
        }
        ScenarioChange c;
        c.isRoad = false;
        c.a = c.b = -1;
        c.status = OPEN;
        c.shelterIndex = -1;
        c.safe = true;
        if (w[0] == "ROAD" && nw == 4) {
            c.isRoad = true;
            c.a = codeIndex.search(w[1]);
            c.b = codeIndex.search(w[2]);
            if (c.a == -1 || c.b == -1) { reject(lineNo, "unknown location code"); continue; }
            if (!g.hasRoad(c.a, c.b)) { reject(lineNo, "no road between " + w[1] + " and " + w[2]); continue; }
            if (!parseStatus(w[3], c.status)) { reject(lineNo, "unknown status " + w[3]); continue; }
        } else if (w[0] == "SHELTER" && nw == 3) {
            int loc = codeIndex.search(w[1]);
            if (loc == -1 || d.shelterAt[loc] == -1) { reject(lineNo, w[1] + " is not a shelter"); continue; }
            if (w[2] != "SAFE" && w[2] != "UNSAFE") { reject(lineNo, "use SAFE or UNSAFE"); continue; }
            c.shelterIndex = d.shelterAt[loc];
            c.safe = (w[2] == "SAFE");
        } else {
            reject(lineNo, "use: ROAD codeA codeB STATUS  or  SHELTER code UNSAFE");
            continue;
        }
        out[n++] = c;
    }
    return n;
}

// ---------------- test-data generator ----------------

bool generateDataset(int n, const std::string& file) {
    if (n < 10 || n > MAX_LOCATIONS) return false;
    std::ofstream out(file);
    if (!out) return false;
    std::srand(12345);                                  // fixed seed: same file every time
    LocationType* type = new LocationType[n];
    for (int i = 0; i < n; i++) {
        if (i == 0) type[i] = GATE;
        else if (i % 10 == 5) type[i] = SHELTER;        // every 10th place is a shelter
        else if (i % 3 == 0) type[i] = BUILDING;
        else type[i] = JUNCTION;
    }
    out << "# generated test campus with " << n << " locations (performance test only)\n";
    out << "LOCATIONS " << n << "\n";
    for (int i = 0; i < n; i++) {
        int pop = (type[i] == BUILDING) ? 20 + std::rand() % 180 : 0;
        out << i << " N" << i << " Node_" << i << " " << locationTypeName(type[i]) << " " << pop << "\n";
    }
    // roads: a random tree (keeps everything connected) plus n/2 extra random roads
    bool* used = new bool[n * n];
    for (int i = 0; i < n * n; i++) used[i] = false;
    std::ostringstream roadText;
    int roads = 0;
    for (int i = 1; i < n; i++) {
        int j = std::rand() % i;
        used[i * n + j] = used[j * n + i] = true;
        roadText << i << " " << j << " " << 5 + std::rand() % 90 << " 120 OPEN\n";
        roads++;
    }
    int extra = 0, tries = 0;
    while (extra < n / 2 && tries < n * 20) {
        tries++;
        int a = std::rand() % n, b = std::rand() % n;
        if (a == b || used[a * n + b]) continue;
        used[a * n + b] = used[b * n + a] = true;
        roadText << a << " " << b << " " << 5 + std::rand() % 90 << " 120 OPEN\n";
        roads++;
        extra++;
    }
    out << "\nROADS " << roads << "\n" << roadText.str();
    int shelters = 0;
    for (int i = 0; i < n; i++)
        if (type[i] == SHELTER) shelters++;
    out << "\nSHELTERS " << shelters << "\n";
    for (int i = 0; i < n; i++)
        if (type[i] == SHELTER) out << i << " " << 300 + std::rand() % 700 << "\n";
    const int teams = 10;
    const std::string teamTypes[3] = {"AMBULANCE", "FIRE", "SECURITY"};
    out << "\nTEAMS " << teams << "\n";
    for (int i = 0; i < teams; i++) out << i << " T" << i << " " << teamTypes[i % 3] << " " << std::rand() % n << "\n";
    const std::string kinds[5] = {"FIRE", "GAS_LEAK", "MEDICAL", "STRUCTURAL", "WEATHER"};
    int incidents = n < MAX_INCIDENTS ? n : MAX_INCIDENTS;
    out << "\nINCIDENTS " << incidents << "\n";
    for (int i = 0; i < incidents; i++)
        out << i << " " << std::rand() % n << " " << kinds[std::rand() % 5] << " " << 1 + std::rand() % 5 << " "
            << std::rand() % 300 << " " << i << "\n";
    delete[] used;
    delete[] type;
    return true;
}
