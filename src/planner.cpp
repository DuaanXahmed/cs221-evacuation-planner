// planner.cpp - shelter allocation + team assignment (Sadaan)
//
// GREEDY IDEA: for each building, run Dijkstra once, then fill the NEAREST safe shelter that has
// space; if people are left, the next nearest, and so on. Each step takes the best choice right now.
//
// An Allocation = "k people walk from building B to shelter S (route takes t seconds)".
// Shelter.occupancy is always the sum of the active allocations into that shelter.
#include "planner.h"
#include "loader.h"     // displayName, teamTypeName
#include "color.h"
#include <iostream>

using std::cout;

// ---------------- small helpers ----------------

static std::string codeOf(const CampusData& d, int loc) { return d.locations[loc].code; }   // 45 -> "FCSE_FEE"

// 45 -> "FCSE_FEE (FCSE/FEE)"
static std::string labelOf(const CampusData& d, int loc) {
    return d.locations[loc].code + " (" + displayName(d.locations[loc].name) + ")";
}

int allocatedFrom(const CampusData& d, int loc) {
    int sum = 0;
    for (int i = 0; i < d.allocCount; i++)
        if (d.allocations[i].active && d.allocations[i].fromLoc == loc) sum += d.allocations[i].people;
    return sum;
}

// Add `people` to every road on the route from `from` to `to` (parent[] comes from dijkstra(from)).
// Example: route H9 > J1 > J2 > S adds people to roads H9-J1, J1-J2 and J2-S.
static void addRouteLoad(Graph& g, int from, int to, const int parent[], int people) {
    int path[MAX_LOCATIONS];
    int len = g.buildPath(from, to, parent, path);
    for (int k = 0; k + 1 < len; k++) g.addLoad(path[k], path[k + 1], people);
}

// Index of a free place in d.allocations[] for a new allocation, or -1 if there is none.
// Normally the next unused place at the end. When the array is full, a cancelled (inactive) place is reused.
static int newAllocationSlot(CampusData& d) {
    if (d.allocCount < MAX_ALLOCATIONS) return d.allocCount++;
    for (int i = 0; i < d.allocCount; i++)
        if (!d.allocations[i].active) return i;
    return -1;
}

// ---------------- allocation ----------------

// Places everyone still waiting in one building. Prints one line per shelter it looks at.
int allocateEvacuees(CampusData& d, Graph& g, int fromLoc) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    if (fromLoc < 0 || fromLoc >= d.locCount) return 0;
    int remaining = d.locations[fromLoc].people - allocatedFrom(d, fromLoc);
    if (remaining <= 0) {
        cout << "  " << paint(labelOf(d, fromLoc), C_TITLE) << ": everyone already has a shelter\n";
        return 0;
    }
    cout << "  " << paint(labelOf(d, fromLoc), C_TITLE) << ": " << remaining << " people to place\n";

    int* dist = new int[d.locCount];
    int* parent = new int[d.locCount];
    g.dijkstra(fromLoc, dist, parent);               // walking time to every place

    bool tried[MAX_SHELTERS];                        // tried[s] = shelter s was already looked at
    for (int s = 0; s < d.shelterCount; s++) tried[s] = false;

    while (remaining > 0) {
        // pick the nearest shelter we have not looked at yet
        int best = -1;
        for (int s = 0; s < d.shelterCount; s++) {
            int loc = d.shelters[s].locIndex;
            if (!tried[s] && dist[loc] < INF && (best == -1 || dist[loc] < dist[d.shelters[best].locIndex])) best = s;
        }
        if (best == -1) break;                       // no more shelters can be reached
        tried[best] = true;
        Shelter& S = d.shelters[best];
        int cost = dist[S.locIndex];
        cout << "    " << codeOf(d, S.locIndex) << "  " << cost << " s  ";
        if (!S.safe) {
            cout << paint("SKIPPED: shelter is unsafe", C_WARN) << "\n";
            continue;
        }
        int space = S.capacity - S.occupancy;
        if (space <= 0) {
            cout << paint("SKIPPED: shelter is full", C_WARN) << " (" << S.occupancy << "/" << S.capacity << ")\n";
            continue;
        }
        int slot = newAllocationSlot(d);
        if (slot == -1) {
            cout << paint("SKIPPED: allocation list is full", C_WARN) << "\n";
            break;
        }
        int take = (remaining < space) ? remaining : space;   // as many as fit (the smaller of the two)
        S.occupancy += take;
        remaining -= take;
        Allocation& A = d.allocations[slot];
        A.fromLoc = fromLoc;
        A.shelterIndex = best;
        A.people = take;
        A.routeCost = cost;
        A.active = true;
        addRouteLoad(g, fromLoc, S.locIndex, parent, take);
        cout << paint("-> " + std::to_string(take) + " assigned", C_OK) << " (" << S.occupancy << "/" << S.capacity << ")\n";
    }

    if (remaining > 0) {
        bool anyReachable = false;
        for (int s = 0; s < d.shelterCount; s++)
            if (dist[d.shelters[s].locIndex] < INF) anyReachable = true;
        cout << "    " << paint("NOT SERVED:", C_BAD) << " " << remaining << " people ("
             << (anyReachable ? "every shelter it can reach is full or unsafe" : "no route to any shelter") << ")\n";
    }
    delete[] dist;
    delete[] parent;
    return remaining;
}

// Runs allocateEvacuees for every building, in index order.
int allocateAll(CampusData& d, Graph& g) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    int unserved = 0, buildings = 0;
    for (int loc = 0; loc < d.locCount; loc++) {
        if (d.locations[loc].type != BUILDING) continue;
        if (d.locations[loc].people - allocatedFrom(d, loc) <= 0) continue;   // nothing left to place
        unserved += allocateEvacuees(d, g, loc);
        buildings++;
    }
    cout << paint("[ALLOCATE]", C_PLANNER) << " " << buildings << " buildings processed, " << unserved << " people not served\n";
    return unserved;
}

// Recompute the route of every active allocation on today's roads and rebuild the road loads.
// Allocations whose shelter can no longer be reached are cancelled and their people re-allocated.
static void refreshRoutes(CampusData& d, Graph& g, bool print) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    g.clearLoads();
    int* dist = new int[d.locCount];
    int* parent = new int[d.locCount];
    bool* moveAgain = new bool[d.locCount];          // buildings whose people lost their shelter route
    for (int i = 0; i < d.locCount; i++) moveAgain[i] = false;
    int changed = 0;                                 // how many allocations changed (for the message)

    for (int loc = 0; loc < d.locCount; loc++) {
        bool hasAllocation = false;
        for (int i = 0; i < d.allocCount; i++)
            if (d.allocations[i].active && d.allocations[i].fromLoc == loc) hasAllocation = true;
        if (!hasAllocation) continue;
        g.dijkstra(loc, dist, parent);               // one Dijkstra per building
        for (int i = 0; i < d.allocCount; i++) {
            Allocation& A = d.allocations[i];
            if (!A.active || A.fromLoc != loc) continue;
            int sLoc = d.shelters[A.shelterIndex].locIndex;
            if (dist[sLoc] >= INF) {                 // the route is cut
                if (print)
                    cout << "  " << paint("[REROUTE]", C_PLANNER) << " " << codeOf(d, loc) << " -> " << codeOf(d, sLoc) << ": no route any more, "
                         << A.people << " people must move\n";
                A.active = false;
                d.shelters[A.shelterIndex].occupancy -= A.people;
                moveAgain[loc] = true;
                changed++;
                continue;
            }
            if (dist[sLoc] != A.routeCost) {         // still reachable, but the time changed
                if (print)
                    cout << "  " << paint("[REROUTE]", C_PLANNER) << " " << codeOf(d, loc) << " -> " << codeOf(d, sLoc) << " (" << A.people
                         << " people): " << A.routeCost << " s -> " << dist[sLoc] << " s\n";
                A.routeCost = dist[sLoc];
                changed++;
            }
            addRouteLoad(g, loc, sLoc, parent, A.people);   // count these people on the (new) route
        }
    }
    delete[] dist;
    delete[] parent;
    for (int loc = 0; loc < d.locCount; loc++)       // find new shelters for people who lost theirs
        if (moveAgain[loc]) allocateEvacuees(d, g, loc);
    delete[] moveAgain;
    if (!print) return;
    if (d.allocCount == 0) {
        cout << "  " << paint("[REROUTE]", C_PLANNER) << " no evacuation plan yet (use option 4 to allocate)\n";
        return;
    }
    if (changed == 0) cout << "  " << paint("[REROUTE]", C_PLANNER) << " no evacuation route changed\n";
    int left = 0;                                    // remind the user about people still waiting
    for (int loc = 0; loc < d.locCount; loc++) {
        if (d.locations[loc].type != BUILDING) continue;
        int w = d.locations[loc].people - allocatedFrom(d, loc);
        if (w > 0) left += w;
    }
    if (left > 0) cout << "  " << paint("[INFO]", C_PLANNER) << " " << left << " people still have no shelter (use option 4 to place them)\n";
}

void rerouteAll(CampusData& d, Graph& g) { refreshRoutes(d, g, true); }   // public version that prints

// New capacity for a shelter. If more people are inside than now fit, the extra people are taken
// from the newest allocations and sent to other shelters.
bool changeShelterCapacity(CampusData& d, Graph& g, int shelterIndex, int newCapacity) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    if (shelterIndex < 0 || shelterIndex >= d.shelterCount || newCapacity < 0) return false;
    Shelter& S = d.shelters[shelterIndex];
    S.capacity = newCapacity;
    if (S.occupancy <= newCapacity) {
        cout << paint("[OK]", C_OK) << " " << codeOf(d, S.locIndex) << " now " << S.occupancy << "/" << S.capacity << "\n";
        return true;
    }
    int excess = S.occupancy - newCapacity;
    cout << paint("[WARN]", C_WARN) << " " << codeOf(d, S.locIndex) << " has " << S.occupancy << " people > new capacity " << newCapacity
         << ": moving " << excess << " people\n";
    bool* moveAgain = new bool[d.locCount];
    for (int i = 0; i < d.locCount; i++) moveAgain[i] = false;
    for (int i = d.allocCount - 1; i >= 0 && excess > 0; i--) {     // newest allocations move first
        Allocation& A = d.allocations[i];
        if (!A.active || A.shelterIndex != shelterIndex) continue;
        int move = (A.people < excess) ? A.people : excess;   // take part of it, or all of it
        A.people -= move;
        S.occupancy -= move;
        excess -= move;
        if (A.people == 0) A.active = false;         // nobody left in this allocation
        moveAgain[A.fromLoc] = true;
    }
    refreshRoutes(d, g, false);                      // road loads for the smaller allocations
    for (int loc = 0; loc < d.locCount; loc++)
        if (moveAgain[loc]) allocateEvacuees(d, g, loc);
    delete[] moveAgain;
    cout << paint("[OK]", C_OK) << " " << codeOf(d, S.locIndex) << " now " << S.occupancy << "/" << S.capacity << "\n";
    return true;
}

// Mark a shelter safe or unsafe. Unsafe: every allocation into it is cancelled and its people are
// sent to other shelters. Safe again: nobody is moved back; new allocations may use it.
bool setShelterSafe(CampusData& d, Graph& g, int shelterIndex, bool safe) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    if (shelterIndex < 0 || shelterIndex >= d.shelterCount) return false;
    Shelter& S = d.shelters[shelterIndex];
    S.safe = safe;
    if (safe) {
        cout << paint("[OK]", C_OK) << " " << codeOf(d, S.locIndex) << " is SAFE again (new allocations can use it)\n";
        return true;
    }
    cout << paint("[UNSAFE]", C_WARN) << " " << codeOf(d, S.locIndex) << " is now UNSAFE: moving " << S.occupancy << " people\n";
    bool* moveAgain = new bool[d.locCount];
    for (int i = 0; i < d.locCount; i++) moveAgain[i] = false;
    for (int i = 0; i < d.allocCount; i++) {
        Allocation& A = d.allocations[i];
        if (!A.active || A.shelterIndex != shelterIndex) continue;
        A.active = false;
        moveAgain[A.fromLoc] = true;
    }
    S.occupancy = 0;
    refreshRoutes(d, g, false);
    for (int loc = 0; loc < d.locCount; loc++)
        if (moveAgain[loc]) allocateEvacuees(d, g, loc);
    delete[] moveAgain;
    return true;
}

// Cancel one allocation (menu 14). Its people are waiting again until option 4 is used.
bool cancelAllocation(CampusData& d, Graph& g, int allocIndex) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    if (allocIndex < 0 || allocIndex >= d.allocCount || !d.allocations[allocIndex].active) return false;
    Allocation& A = d.allocations[allocIndex];
    A.active = false;
    d.shelters[A.shelterIndex].occupancy -= A.people;
    refreshRoutes(d, g, false);                      // remove its people from the road loads
    return true;
}

// ---------------- rescue teams ----------------

// Which team type fits which incident kind.
bool teamSuits(TeamType t, const std::string& kind) {
    if (kind == "FIRE" || kind == "GAS_LEAK") return t == FIRE;
    if (kind == "MEDICAL") return t == AMBULANCE;
    return true;                                     // STRUCTURAL, WEATHER, others: any team
}

// Picks and sends a team to an incident (menu 6, option 1). Prints every team and why it was or
// was not chosen. Returns the team index, or -1 if no free team can reach the incident.
int assignTeam(CampusData& d, const Graph& g, int incidentIndex) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    if (incidentIndex < 0 || incidentIndex >= d.incidentCount) return -1;
    Incident& inc = d.incidents[incidentIndex];
    if (inc.status != WAITING) return -1;
    int* dist = new int[d.locCount];
    int* parent = new int[d.locCount];
    g.dijkstra(inc.locIndex, dist, parent);          // roads work both ways, so this is each team's travel time

    int bestSuited = -1, bestAny = -1;               // nearest free team of the right type / of any type
    for (int t = 0; t < d.teamCount; t++) {
        const Team& T = d.teams[t];
        int c = dist[T.locIndex];
        if (T.status != TEAM_FREE || c >= INF) continue;
        if (teamSuits(T.type, inc.kind) && (bestSuited == -1 || c < dist[d.teams[bestSuited].locIndex])) bestSuited = t;
        if (bestAny == -1 || c < dist[d.teams[bestAny].locIndex]) bestAny = t;
    }
    int chosen = (bestSuited != -1) ? bestSuited : bestAny;   // the right type wins; otherwise any free team

    for (int t = 0; t < d.teamCount; t++) {         // show every team and why it was or was not chosen
        const Team& T = d.teams[t];
        cout << "    " << T.code << " (" << teamTypeName(T.type) << ") at " << codeOf(d, T.locIndex) << ": ";
        if (T.status == TEAM_BUSY) cout << paint("BUSY", C_WARN) << " with incident " << T.incidentIndex << "\n";
        else if (dist[T.locIndex] >= INF) cout << paint("free, but no route", C_WARN) << "\n";
        else {
            cout << "free, " << dist[T.locIndex] << " s away" << (teamSuits(T.type, inc.kind) ? "" : " (not the right type)");
            cout << (t == chosen ? paint("  <- ASSIGNED", C_OK) : std::string("")) << "\n";
        }
    }
    delete[] dist;
    delete[] parent;
    if (chosen == -1) return -1;
    d.teams[chosen].status = TEAM_BUSY;              // link team and incident both ways
    d.teams[chosen].incidentIndex = incidentIndex;
    inc.status = DISPATCHED;
    inc.teamIndex = chosen;
    return chosen;
}

bool assignChosenTeam(CampusData& d, const Graph& g, int incidentIndex, int teamIndex) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    if (incidentIndex < 0 || incidentIndex >= d.incidentCount || teamIndex < 0 || teamIndex >= d.teamCount) return false;
    Incident& inc = d.incidents[incidentIndex];
    Team& T = d.teams[teamIndex];
    if (T.status == TEAM_BUSY) {
        cout << paint("[REJECTED]", C_BAD) << " " << T.code << " is already busy with incident " << T.incidentIndex << "\n";
        return false;
    }
    if (inc.status != WAITING) {
        cout << paint("[REJECTED]", C_BAD) << " incident " << inc.id << " is not waiting for a team\n";
        return false;
    }
    int* dist = new int[d.locCount];
    int* parent = new int[d.locCount];
    g.dijkstra(inc.locIndex, dist, parent);
    int c = dist[T.locIndex];
    delete[] dist;
    delete[] parent;
    if (c >= INF) {
        cout << paint("[REJECTED]", C_BAD) << " " << T.code << " has no route to the incident\n";
        return false;
    }
    T.status = TEAM_BUSY;
    T.incidentIndex = incidentIndex;
    inc.status = DISPATCHED;
    inc.teamIndex = teamIndex;
    cout << paint("[OK]", C_OK) << " " << T.code << " -> incident " << inc.id << " (" << c << " s away)\n";
    return true;
}

// The team finished (menu 7): incident COMPLETED, team FREE again at the incident's place.
bool completeTask(CampusData& d, int incidentIndex) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    if (incidentIndex < 0 || incidentIndex >= d.incidentCount) return false;
    Incident& inc = d.incidents[incidentIndex];
    if (inc.status != DISPATCHED || inc.teamIndex < 0) return false;
    Team& T = d.teams[inc.teamIndex];
    T.status = TEAM_FREE;
    T.incidentIndex = -1;
    T.locIndex = inc.locIndex;                       // the team is now where the incident was
    inc.status = COMPLETED;
    return true;
}

// Cancel an incident (menu 14). A waiting one leaves the heap; a dispatched one frees its team.
bool cancelIncident(CampusData& d, IncidentHeap& h, int incidentIndex) {
    TextColour tc(C_PLANNER);   // output of this function is in the planner colour
    if (incidentIndex < 0 || incidentIndex >= d.incidentCount) return false;
    Incident& inc = d.incidents[incidentIndex];
    if (inc.status == WAITING) {
        h.removeById(inc.id);
    } else if (inc.status == DISPATCHED) {
        Team& T = d.teams[inc.teamIndex];           // free the team where it is
        T.status = TEAM_FREE;
        T.incidentIndex = -1;
    } else {
        return false;                                // already completed or cancelled
    }
    inc.status = CANCELLED;
    inc.teamIndex = -1;
    return true;
}
