// reports.cpp - report screens and the performance test (Ayesha)
//
// Every report only READS the data (all parameters are const). The sorted reports first copy
// the needed values into a small array of "rows", sort that array, then print it.
// (std::setw(n) = print the next value in a column n characters wide; std::left / std::right = alignment.)
#include "reports.h"
#include "sorting.h"
#include "loader.h"
#include "planner.h"
#include "avl.h"
#include "heap.h"
#include "color.h"
#include <chrono>
#include <iomanip>
#include <iostream>

using std::cout;

static std::string codeOf(const CampusData& d, int loc) { return d.locations[loc].code; }

// true if building `loc` can reach at least one SAFE shelter (BFS with the routing rule)
static bool reachesSafeShelter(const CampusData& d, const Graph& g, int loc) {
    bool visited[MAX_LOCATIONS];
    g.bfsReachable(loc, visited);
    for (int s = 0; s < d.shelterCount; s++)
        if (d.shelters[s].safe && visited[d.shelters[s].locIndex]) return true;
    return false;
}

// ---------------- assignments ----------------

void reportAssignments(const CampusData& d) {
    TextColour tc(C_REPORTS);   // output of this function is in the reports colour
    cout << paint("-- Evacuation assignments (building -> shelter) --", C_TITLE) << "\n";
    int rows = 0, people = 0;
    for (int i = 0; i < d.allocCount; i++) {
        const Allocation& A = d.allocations[i];
        if (!A.active) continue;
        cout << "  #" << std::left << std::setw(4) << i << std::setw(10) << codeOf(d, A.fromLoc) << " -> "
             << std::setw(10) << codeOf(d, d.shelters[A.shelterIndex].locIndex) << std::right << std::setw(5)
             << A.people << " people  " << std::setw(4) << A.routeCost << " s\n";
        rows++;
        people += A.people;
    }
    if (rows == 0) cout << "  (none yet - use option 4 to allocate)\n";
    else cout << "  " << rows << " assignments, " << people << " people placed\n";
}

// ---------------- unserved ----------------

void reportUnserved(const CampusData& d, const Graph& g) {
    TextColour tc(C_REPORTS);   // output of this function is in the reports colour
    cout << paint("-- People without a shelter --", C_TITLE) << "\n";
    int total = 0;
    for (int loc = 0; loc < d.locCount; loc++) {
        if (d.locations[loc].type != BUILDING) continue;
        int left = d.locations[loc].people - allocatedFrom(d, loc);
        if (left <= 0) continue;
        cout << "  " << std::left << std::setw(10) << codeOf(d, loc) << std::right << std::setw(5) << left << " people  ("
             << (reachesSafeShelter(d, g, loc) ? std::string("not allocated yet, or reachable shelters are full")
                                               : paint("CUT OFF: no route to any safe shelter", C_BAD)) << ")\n";
        total += left;
    }
    if (total == 0) cout << "  " << paint("everyone has a shelter", C_OK) << "\n";
    else cout << "  total " << total << " people\n";
}

// ---------------- shelter utilization (merge sort) ----------------

// One row of the shelter report: which shelter, and how full it is.
struct ShelterRow {
    int index;
    double used;             // occupancy / capacity, 0..1
};
static bool fullerFirst(const ShelterRow& a, const ShelterRow& b) { return a.used > b.used; }   // the "before" rule for mergeSort

void reportShelterUtilization(const CampusData& d) {
    TextColour tc(C_REPORTS);   // output of this function is in the reports colour
    cout << paint("-- Shelter utilization (merge sort, fullest first) --", C_TITLE) << "\n";
    ShelterRow rows[MAX_SHELTERS];
    for (int s = 0; s < d.shelterCount; s++) {
        rows[s].index = s;
        // (double) so that 30 / 40 gives 0.75 and not 0 (int / int drops the fraction)
        rows[s].used = d.shelters[s].capacity > 0 ? (double)d.shelters[s].occupancy / d.shelters[s].capacity : 0.0;
    }
    mergeSort(rows, d.shelterCount, fullerFirst);
    for (int k = 0; k < d.shelterCount; k++) {
        const Shelter& S = d.shelters[rows[k].index];
        cout << "  " << std::left << std::setw(10) << codeOf(d, S.locIndex) << std::setw(20)
             << displayName(d.locations[S.locIndex].name) << std::right << std::setw(5) << S.occupancy << "/"
             << std::left << std::setw(6) << S.capacity << std::right << std::setw(5) << std::fixed
             << std::setprecision(0) << rows[k].used * 100 << "%" << (S.safe ? std::string("") : paint("  UNSAFE", C_WARN)) << "\n";
    }
}

// ---------------- high-risk zones (insertion sort) ----------------

// One row of the risk report.
struct RiskRow {
    int loc;
    int score;
    bool cutOff;
};
static bool riskierFirst(const RiskRow& a, const RiskRow& b) { return a.score > b.score; }

void reportHighRiskZones(const CampusData& d, const Graph& g) {
    TextColour tc(C_REPORTS);   // output of this function is in the reports colour
    cout << paint("-- High-risk places (insertion sort, highest score first) --", C_TITLE) << "\n";
    cout << "   score = sum of (severity*1000 + people) of open incidents + people without a shelter\n";
    RiskRow* rows = new RiskRow[d.locCount];
    int n = 0;
    for (int loc = 0; loc < d.locCount; loc++) {
        int score = 0;
        for (int i = 0; i < d.incidentCount; i++) {
            const Incident& I = d.incidents[i];
            if (I.locIndex == loc && (I.status == WAITING || I.status == DISPATCHED))
                score += I.severity * 1000 + I.affected;
        }
        int left = 0;
        if (d.locations[loc].type == BUILDING) left = d.locations[loc].people - allocatedFrom(d, loc);
        if (left < 0) left = 0;
        score += left;
        if (score == 0) continue;                      // nothing risky here: leave it out
        rows[n].loc = loc;
        rows[n].score = score;
        rows[n].cutOff = (left > 0 && !reachesSafeShelter(d, g, loc));
        n++;
    }
    insertionSort(rows, n, riskierFirst);
    if (n == 0) cout << "  no open incidents and nobody waiting\n";
    for (int k = 0; k < n && k < 10; k++)              // print the top 10 only
        cout << "  " << std::setw(2) << k + 1 << ". " << std::left << std::setw(10) << codeOf(d, rows[k].loc)
             << std::right << std::setw(6) << rows[k].score << (rows[k].cutOff ? paint("  CUT OFF", C_BAD) : std::string("")) << "\n";
    delete[] rows;
}

// ---------------- teams ----------------

void reportResources(const CampusData& d) {
    TextColour tc(C_REPORTS);   // output of this function is in the reports colour
    cout << paint("-- Rescue teams --", C_TITLE) << "\n";
    for (int t = 0; t < d.teamCount; t++) {
        const Team& T = d.teams[t];
        cout << "  " << std::left << std::setw(6) << T.code << std::setw(10) << teamTypeName(T.type) << "at "
             << std::setw(10) << codeOf(d, T.locIndex) << std::right;
        if (T.status == TEAM_BUSY) cout << paint("BUSY", C_WARN) << " with incident " << T.incidentIndex << "\n";
        else cout << paint("FREE", C_OK) << "\n";
    }
    int waiting = 0;
    for (int i = 0; i < d.incidentCount; i++)
        if (d.incidents[i].status == WAITING) waiting++;
    cout << "  incidents waiting for a team: " << waiting << "\n";
}

// ---------------- bottlenecks (merge sort) ----------------

// One row of the bottleneck report.
struct RoadRow {
    int u, v;
    double minutes;          // people on the road / capacity per minute
};
static bool slowerFirst(const RoadRow& a, const RoadRow& b) { return a.minutes > b.minutes; }

void reportBottlenecks(const CampusData& d, const Graph& g) {
    TextColour tc(C_REPORTS);   // output of this function is in the reports colour
    cout << paint("-- Bottleneck roads (merge sort, longest queue first) --", C_TITLE) << "\n";
    int n = g.size(), count = 0;
    for (int u = 0; u < n; u++)                        // first pass: count the roads with people on them
        for (int v = u + 1; v < n; v++)                // v > u: each two-way road is counted once
            if (g.hasRoad(u, v) && g.getRoad(u, v).load > 0) count++;
    if (count == 0) {
        cout << "  no people routed yet (use option 4 to allocate)\n";
        return;
    }
    RoadRow* rows = new RoadRow[count];                // second pass: fill an array of exactly that size
    int k = 0;
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++)
            if (g.hasRoad(u, v) && g.getRoad(u, v).load > 0) {
                rows[k].u = u;
                rows[k].v = v;
                rows[k].minutes = (double)g.getRoad(u, v).load / g.getRoad(u, v).capacity;
                k++;
            }
    mergeSort(rows, count, slowerFirst);
    for (k = 0; k < count && k < 10; k++) {
        const Road& r = g.getRoad(rows[k].u, rows[k].v);
        cout << "  " << std::left << std::setw(9) << codeOf(d, rows[k].u) << "- " << std::setw(9) << codeOf(d, rows[k].v)
             << std::right << std::setw(5) << r.load << " people / " << r.capacity << " per min = " << std::fixed
             << std::setprecision(1) << rows[k].minutes << " min" << (r.status != OPEN ? paint("  (" + statusName(r.status) + ")", C_WARN) : std::string(""))
             << "\n";
    }
    delete[] rows;
}

void reportEventLog(const EventLog& log) {
    TextColour tc(C_REPORTS);   // output of this function is in the reports colour
    cout << paint("-- Event log (linked list, " + std::to_string(log.size()) + " events) --", C_TITLE) << "\n";
    log.print();
}

// ---------------- performance test ----------------

// HOW TIMING WORKS: read the clock, run the operation RUNS times, read the clock again,
// and divide the time by RUNS. Doing it 50 times makes the average more reliable.
typedef std::chrono::steady_clock Clock;               // "Clock" is a short name for this clock type

static double microsPerRun(Clock::time_point start, int runs) {
    return std::chrono::duration<double, std::micro>(Clock::now() - start).count() / runs;
}

static bool intBefore(const int& a, const int& b) { return a < b; }

struct Timing {
    int locations = 0, roads = 0, incidents = 0;
    double t[7] = {0, 0, 0, 0, 0, 0, 0};    // BFS, DFS, Dijkstra, heap, AVL, merge sort, insertion sort
    bool ok = false;
};

// Loads one file and times every operation on it. Uses its own data, so the real campus is not changed.
static Timing timeDataset(const std::string& file) {
    Timing r;
    CampusData* d = new CampusData();
    Graph* g = nullptr;
    AVLTree codes, incs;
    if (!loadCampus(file, *d, g, codes, incs)) {
        delete g;
        delete d;
        return r;
    }
    int n = d->locCount;
    r.locations = n;
    r.incidents = d->incidentCount;
    int* costs = new int[n * n];             // road costs, the data we sort
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++)
            if (g->hasRoad(u, v)) costs[r.roads++] = g->getRoad(u, v).baseCost;
    int* work = new int[r.roads > 0 ? r.roads : 1];
    int* dist = new int[n];
    int* parent = new int[n];
    int* comp = new int[n];
    bool visited[MAX_LOCATIONS];
    const int RUNS = 50;

    Clock::time_point t0 = Clock::now();
    for (int k = 0; k < RUNS; k++) g->bfsReachable(0, visited);
    r.t[0] = microsPerRun(t0, RUNS);

    t0 = Clock::now();
    for (int k = 0; k < RUNS; k++) g->dfsComponents(comp);
    r.t[1] = microsPerRun(t0, RUNS);

    t0 = Clock::now();
    for (int k = 0; k < RUNS; k++) g->dijkstra(0, dist, parent);
    r.t[2] = microsPerRun(t0, RUNS);

    t0 = Clock::now();                       // insert every incident, then take them all out in order
    for (int k = 0; k < RUNS; k++) {
        IncidentHeap* h = new IncidentHeap();
        for (int i = 0; i < d->incidentCount; i++) h->insert(&d->incidents[i]);
        while (h->extractMax() != nullptr) {}
        delete h;
    }
    r.t[3] = microsPerRun(t0, RUNS);

    t0 = Clock::now();                       // search every location code
    for (int k = 0; k < RUNS; k++)
        for (int i = 0; i < n; i++) codes.search(d->locations[i].code);
    r.t[4] = microsPerRun(t0, RUNS);

    t0 = Clock::now();
    for (int k = 0; k < RUNS; k++) {
        for (int i = 0; i < r.roads; i++) work[i] = costs[i];
        mergeSort(work, r.roads, intBefore);
    }
    r.t[5] = microsPerRun(t0, RUNS);

    t0 = Clock::now();
    for (int k = 0; k < RUNS; k++) {
        for (int i = 0; i < r.roads; i++) work[i] = costs[i];
        insertionSort(work, r.roads, intBefore);
    }
    r.t[6] = microsPerRun(t0, RUNS);

    delete[] costs;
    delete[] work;
    delete[] dist;
    delete[] parent;
    delete[] comp;
    delete g;
    delete d;
    r.ok = true;
    return r;
}

void runPerformanceTest(const std::string& campusFile, const std::string& largeFile) {
    TextColour tc(C_REPORTS);   // output of this function is in the reports colour
    cout << paint("-- Performance test (average of 50 runs, microseconds) --", C_TITLE) << "\n";
    Timing a = timeDataset(campusFile);
    Timing b = timeDataset(largeFile);
    if (!a.ok || !b.ok) {
        cout << paint("[ERROR]", C_BAD) << " could not load the test files\n";
        return;
    }
    const std::string names[7] = {"BFS", "DFS (zones)", "Dijkstra", "Heap insert+extract all", "AVL search all codes",
                                  "Merge sort road costs", "Insertion sort road costs"};
    // expected time complexity of each operation
    const std::string bigO[7] = {"O(V^2)", "O(V^2)", "O(V^2)", "O(k log k)", "O(V log V)", "O(E log E)", "O(E^2)"};
    cout << std::left << std::setw(28) << "operation" << std::right << std::setw(14) << "campus" << std::setw(14) << "large"
         << "   growth\n";
    cout << std::left << std::setw(28) << "  (V places, E roads, k inc.)" << std::right << std::setw(14)
         << (std::to_string(a.locations) + "," + std::to_string(a.roads) + "," + std::to_string(a.incidents)) << std::setw(14)
         << (std::to_string(b.locations) + "," + std::to_string(b.roads) + "," + std::to_string(b.incidents)) << "\n";
    for (int k = 0; k < 7; k++)
        cout << std::left << std::setw(28) << names[k] << std::right << std::fixed << std::setprecision(1) << std::setw(14)
             << a.t[k] << std::setw(14) << b.t[k] << "   " << bigO[k] << "\n";
    cout << "  (times change from run to run; compare how much each one grows from campus to large)\n";
}
