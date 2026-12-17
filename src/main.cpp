// main.cpp - menu and program state (Duaan)
// Run from the project folder:  ./planner            (reads data/campus_small.txt)
//                         or:   ./planner other.txt
#include "color.h"
#include <iomanip>
#include <iostream>
#include <string>
#include "avl.h"
#include "eventlog.h"
#include "graph.h"
#include "heap.h"
#include "loader.h"
#include "models.h"
#include "planner.h"
#include "reports.h"
#include "stack.h"

using namespace std;

// ---------------- program state ----------------
CampusData campus;                   // every record (large, so it is global, not on the stack)
Graph* graph = nullptr;              // the campus network
AVLTree codeIndex;                   // location code  -> location index
AVLTree incidentIndex;               // incident key   -> incident index
IncidentHeap waiting;                // incidents waiting for a team, most urgent on top
Stack<UndoAction, 1000> undoStack;   // last changes, newest on top
EventLog eventLog;                   // everything that happened, oldest first
bool inputEnded = false;             // true when the keyboard/input file has ended

const string CAMPUS_FILE_DEFAULT = "data/campus_small.txt";
const string SCENARIO_FILE = "data/scenario_emergency.txt";
const string LARGE_FILE = "data/large_300.txt";
string campusFile = CAMPUS_FILE_DEFAULT;

// ---------------- input helpers ----------------

// Reads one line (spaces at both ends removed). Returns false when input has ended.
bool readLine(const string& prompt, string& out) {
    cout << paint(prompt, C_PROMPT);
    if (!getline(cin, out)) {
        inputEnded = true;
        cout << "\n";
        return false;
    }
    size_t a = out.find_first_not_of(" \t\r");
    size_t b = out.find_last_not_of(" \t\r");
    out = (a == string::npos) ? "" : out.substr(a, b - a + 1);
    return true;
}

string upper(string s) {
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
    return s;
}

// Asks until the user types a whole number from lo to hi. Returns false when input has ended.
bool readInt(const string& prompt, int lo, int hi, int& out) {
    string s;
    while (readLine(prompt, s)) {
        if (toInt(s, out) && out >= lo && out <= hi) return true;
        cout << "  " << paint("[REJECTED]", C_BAD) << " enter a number from " << lo << " to " << hi << "\n";
    }
    return false;
}

// Reads a location code (or its number). Returns the location index, or -1 if unknown.
int readLocation(const string& prompt) {
    string s;
    if (!readLine(prompt, s)) return -1;
    s = upper(s);
    int id;
    if (toInt(s, id) && id >= 0 && id < campus.locCount) return id;
    int idx = codeIndex.search(s);                  // AVL lookup: code -> index
    if (idx == -1) cout << "  " << paint("[REJECTED]", C_BAD) << " unknown location code '" << s << "'\n";
    return idx;
}

// Reads an incident number. Returns the incident index, or -1 if unknown.
int readIncident(const string& prompt) {
    string s;
    if (!readLine(prompt, s)) return -1;
    s = upper(s);
    if (!s.empty() && s[0] == 'I') s = s.substr(1);  // accept "I003" or "3"
    int id;
    if (!toInt(s, id)) {
        cout << "  " << paint("[REJECTED]", C_BAD) << " not an incident number\n";
        return -1;
    }
    int idx = incidentIndex.search(incidentKey(id)); // AVL lookup: key -> index
    if (idx == -1) cout << "  " << paint("[REJECTED]", C_BAD) << " no incident " << id << "\n";
    return idx;
}

string code(int loc) { return campus.locations[loc].code; }
string name(int loc) { return displayName(campus.locations[loc].name); }

void logEvent(const string& text) { eventLog.add(campus.clock++, text); }

void showIncident(const Incident& I) {
    cout << "  incident " << I.id << " (" << incidentKey(I.id) << ") " << I.kind << " at " << code(I.locIndex)
         << ", severity " << I.severity << ", " << I.affected << " people, priority " << I.priority << ", ";
    switch (I.status) {
        case WAITING:    cout << "WAITING\n"; break;
        case DISPATCHED: cout << "team " << campus.teams[I.teamIndex].code << " on the way\n"; break;
        case COMPLETED:  cout << "COMPLETED\n"; break;
        default:         cout << "CANCELLED\n"; break;
    }
}

// ---------------- 1. map ----------------

void showMap() {
    int roads = 0;
    for (int u = 0; u < campus.locCount; u++)
        for (int v = u + 1; v < campus.locCount; v++)
            if (graph->hasRoad(u, v)) roads++;
    cout << "-- Campus: " << campus.locCount << " places, " << roads << " roads, " << campus.shelterCount << " shelters --\n";
    cout << "  ID   Code      Type       People  Name\n";
    for (int i = 0; i < campus.locCount; i++) {
        const Location& L = campus.locations[i];
        if (L.type == JUNCTION) continue;           // junctions are only road crossings
        cout << "  " << setw(3) << i << "  " << left << setw(9) << L.code << " " << setw(10) << locationTypeName(L.type)
             << right << setw(6) << L.people << "  " << name(i) << "\n";
    }
    cout << "  (junctions J.. are not listed)\n";
    cout << "  Cost rule: OPEN = cost, CONGESTED = cost x 1.5, HAZARDOUS = cost x 3, BLOCKED = unusable\n";
    string s;
    if (!readLine("Show the roads of which place? (code, or Enter to skip): ", s) || s.empty()) return;
    int loc = codeIndex.search(upper(s));
    if (loc == -1) {
        cout << "  " << paint("[REJECTED]", C_BAD) << " unknown code\n";
        return;
    }
    for (int v = 0; v < campus.locCount; v++) {
        if (!graph->hasRoad(loc, v)) continue;
        const Road& r = graph->getRoad(loc, v);
        cout << "  " << code(loc) << " - " << left << setw(9) << code(v) << right << setw(4) << r.baseCost << " s  cap "
             << r.capacity << "/min  " << statusName(r.status) << "  (cost now " << graph->getCost(loc, v) << " s)\n";
    }
}

// ---------------- 2. reachability ----------------

void reachability() {
    int loc = readLocation("Place code: ");
    if (loc == -1) return;
    bool visited[MAX_LOCATIONS];
    int reached = graph->bfsReachable(loc, visited);
    cout << paint("[BFS]", C_GRAPH) << " From " << code(loc) << " you can reach " << reached << " places (without walking through buildings)\n";
    cout << paint("[BFS]", C_GRAPH) << " Shelters reachable:";
    int count = 0;
    for (int s = 0; s < campus.shelterCount; s++) {
        int sl = campus.shelters[s].locIndex;
        if (!visited[sl]) continue;
        cout << " " << code(sl) << (campus.shelters[s].safe ? string("") : paint("(UNSAFE)", C_WARN));
        count++;
    }
    cout << (count == 0 ? paint(" NONE", C_BAD) : string("")) << " (" << count << "/" << campus.shelterCount << ")\n";

    int comp[MAX_LOCATIONS];
    int zones = graph->dfsComponents(comp);
    cout << paint("[DFS]", C_GRAPH) << " The map has " << zones << " connected zone(s) (blocked roads not counted)\n";
    for (int z = 0; z < zones && zones > 1; z++) {
        int places = 0, people = 0;
        bool hasSafeShelter = false;
        for (int i = 0; i < campus.locCount; i++) {
            if (comp[i] != z) continue;
            places++;
            people += campus.locations[i].people;
            if (campus.shelterAt[i] != -1 && campus.shelters[campus.shelterAt[i]].safe) hasSafeShelter = true;
        }
        cout << "  zone " << z << ": " << places << " places, " << people << " people";
        if (!hasSafeShelter) {
            cout << "  " << paint("-> NO safe shelter:", C_BAD);
            for (int i = 0; i < campus.locCount; i++)
                if (comp[i] == z && campus.locations[i].type != JUNCTION) cout << " " << code(i);
        }
        cout << "\n";
    }
}

// ---------------- 3. routes ----------------

void routes() {
    int loc = readLocation("From place code: ");
    if (loc == -1) return;
    int* dist = new int[campus.locCount];
    int* parent = new int[campus.locCount];
    graph->dijkstra(loc, dist, parent);
    bool shown[MAX_SHELTERS];
    for (int s = 0; s < campus.shelterCount; s++) shown[s] = false;
    bool bestMarked = false;
    int reachable = 0;
    cout << paint("[DIJKSTRA]", C_GRAPH) << " Routes from " << code(loc) << " (" << name(loc) << "), nearest first:\n";
    for (int k = 0; k < campus.shelterCount; k++) {
        int best = -1;                              // next nearest shelter not shown yet
        for (int s = 0; s < campus.shelterCount; s++) {
            int sl = campus.shelters[s].locIndex;
            if (!shown[s] && dist[sl] < INF && (best == -1 || dist[sl] < dist[campus.shelters[best].locIndex])) best = s;
        }
        if (best == -1) break;
        shown[best] = true;
        reachable++;
        const Shelter& S = campus.shelters[best];
        int path[MAX_LOCATIONS];
        int len = graph->buildPath(loc, S.locIndex, parent, path);
        cout << "  " << left << setw(9) << code(S.locIndex) << right << setw(5) << dist[S.locIndex] << " s  ";
        for (int i = 0; i < len; i++) cout << code(path[i]) << (i + 1 < len ? " > " : "");
        if (!S.safe) cout << paint("  (UNSAFE)", C_WARN);
        else if (S.occupancy >= S.capacity) cout << paint("  (FULL)", C_WARN);
        else if (!bestMarked) {
            cout << paint("  <- BEST", C_OK);
            bestMarked = true;
        }
        cout << "\n";
    }
    if (reachable == 0) cout << "  " << paint("no route to any shelter", C_BAD) << "\n";
    delete[] dist;
    delete[] parent;
}

// ---------------- 4. allocate ----------------

void allocate() {
    int choice;
    if (!readInt("1) one building  2) all buildings: ", 1, 2, choice)) return;
    if (choice == 1) {
        int loc = readLocation("Building code: ");
        if (loc == -1) return;
        if (campus.locations[loc].type != BUILDING) {
            cout << "  " << paint("[REJECTED]", C_BAD) << " " << code(loc) << " is not a building\n";
            return;
        }
        int left = allocateEvacuees(campus, *graph, loc);
        logEvent("Allocated " + code(loc) + " (" + to_string(left) + " not served)");
    } else {
        int left = allocateAll(campus, *graph);
        logEvent("Allocated all buildings (" + to_string(left) + " not served)");
    }
}

// ---------------- 5. incidents ----------------

void incidents() {
    int choice;
    if (!readInt("1) register new incident  2) change a waiting incident  3) show waiting queue: ", 1, 3, choice)) return;
    if (choice == 3) {
        waiting.print();
        return;
    }
    if (choice == 2) {
        int idx = readIncident("Incident number: ");
        if (idx == -1) return;
        if (campus.incidents[idx].status != WAITING) {
            cout << "  " << paint("[REJECTED]", C_BAD) << " only waiting incidents can change\n";
            return;
        }
        int sev, aff;
        if (!readInt("New severity (1-5): ", 1, 5, sev) || !readInt("New number of people: ", 0, 100000, aff)) return;
        waiting.updatePriority(campus.incidents[idx].id, sev, aff);   // heap moves it to its new place
        cout << paint("[OK]", C_OK) << " new priority " << campus.incidents[idx].priority << "\n";
        logEvent("Incident " + to_string(idx) + " changed to severity " + to_string(sev) + ", " + to_string(aff) + " people");
        return;
    }
    if (campus.incidentCount >= MAX_INCIDENTS) {
        cout << "  " << paint("[REJECTED]", C_BAD) << " incident list is full\n";
        return;
    }
    int loc = readLocation("Place code: ");
    if (loc == -1) return;
    string kind;
    while (true) {
        if (!readLine("Kind (FIRE, GAS_LEAK, MEDICAL, STRUCTURAL, WEATHER): ", kind)) return;
        kind = upper(kind);
        if (kind == "FIRE" || kind == "GAS_LEAK" || kind == "MEDICAL" || kind == "STRUCTURAL" || kind == "WEATHER") break;
        cout << "  " << paint("[REJECTED]", C_BAD) << " unknown kind\n";
    }
    int sev, aff;
    if (!readInt("Severity (1-5): ", 1, 5, sev) || !readInt("People affected: ", 0, 100000, aff)) return;

    int idx = campus.incidentCount;
    Incident& I = campus.incidents[idx];
    I.id = idx;
    I.locIndex = loc;
    I.kind = kind;
    I.severity = sev;
    I.affected = aff;
    I.timeReceived = campus.clock++;
    I.priority = computePriority(sev, aff);
    I.status = WAITING;
    I.teamIndex = -1;
    campus.incidentCount++;
    waiting.insert(&I);
    incidentIndex.verbose = true;                   // show AVL rotations
    incidentIndex.insert(incidentKey(idx), idx);
    incidentIndex.verbose = false;
    cout << paint("[OK]", C_OK) << " incident " << idx << " added. Priority = " << sev << "*1000 + " << aff << " = " << I.priority << "\n";
    logEvent("New incident " + to_string(idx) + ": " + kind + " at " + code(loc));
}

// ---------------- 6. dispatch ----------------

void dispatch() {
    int choice;
    if (!readInt("1) dispatch the most urgent incident  2) give a chosen team to a chosen incident: ", 1, 2, choice)) return;
    if (choice == 2) {
        int idx = readIncident("Incident number: ");
        if (idx == -1) return;
        string t;
        if (!readLine("Team code (e.g. AMB1): ", t)) return;
        t = upper(t);
        int team = -1;
        for (int i = 0; i < campus.teamCount; i++)
            if (campus.teams[i].code == t) team = i;
        if (team == -1) {
            cout << "  " << paint("[REJECTED]", C_BAD) << " unknown team\n";
            return;
        }
        if (assignChosenTeam(campus, *graph, idx, team)) {
            waiting.removeById(campus.incidents[idx].id);
            logEvent("Team " + t + " sent to incident " + to_string(idx));
        }
        return;
    }
    Incident* top = waiting.extractMax();           // most urgent incident
    if (top == nullptr) {
        cout << "  no incidents waiting\n";
        return;
    }
    cout << paint("[HEAP]", C_HEAP) << " Next:";
    showIncident(*top);
    int team = assignTeam(campus, *graph, top->id);
    if (team == -1) {
        waiting.insert(top);                        // nobody free: it goes back into the queue
        cout << paint("[WAIT]", C_WARN) << " No free team can go. Incident " << top->id << " returned to the queue (" << waiting.size()
             << " waiting)\n";
        logEvent("Incident " + to_string(top->id) + " waiting: no free team");
        return;
    }
    cout << paint("[OK]", C_OK) << " " << campus.teams[team].code << " -> incident " << top->id << "\n";
    logEvent("Team " + campus.teams[team].code + " sent to incident " + to_string(top->id));
}

// ---------------- 7. complete ----------------

void complete() {
    int idx = readIncident("Incident number: ");
    if (idx == -1) return;
    int team = campus.incidents[idx].teamIndex;
    if (!completeTask(campus, idx)) {
        cout << "  " << paint("[REJECTED]", C_BAD) << " incident " << idx << " has no team working on it\n";
        return;
    }
    cout << paint("[OK]", C_OK) << " incident " << idx << " completed. " << campus.teams[team].code << " is free at "
         << code(campus.teams[team].locIndex) << "\n";
    cout << "  " << waiting.size() << " incident(s) waiting\n";
    logEvent("Incident " + to_string(idx) + " completed by " + campus.teams[team].code);
}

// ---------------- 8. road status ----------------

bool applyRoadStatus(int a, int b, RoadStatus s) {  // shared by menu 8 and the scenario file
    RoadStatus old = graph->getStatus(a, b);
    if (old == s) {
        cout << "  road " << code(a) << "-" << code(b) << " is already " << statusName(s) << "\n";
        return false;
    }
    if (!undoStack.push(UndoAction{UNDO_ROAD_STATUS, a, b, (int)old})) cout << "  (undo history is full)\n";
    graph->setStatus(a, b, s);
    cout << paint("[UPDATE]", C_GRAPH) << " road " << code(a) << "-" << code(b) << ": " << statusName(old) << " -> " << statusName(s) << "\n";
    logEvent("Road " + code(a) + "-" + code(b) + " " + statusName(s));
    return true;
}

void roadStatus() {
    int a = readLocation("Road from (code): ");
    if (a == -1) return;
    int b = readLocation("Road to (code): ");
    if (b == -1) return;
    if (!graph->hasRoad(a, b)) {
        cout << "  " << paint("[REJECTED]", C_BAD) << " there is no road between " << code(a) << " and " << code(b) << "\n";
        return;
    }
    cout << "  now: " << statusName(graph->getStatus(a, b)) << "\n";
    int s;
    if (!readInt("New status (1 OPEN, 2 CONGESTED, 3 BLOCKED, 4 HAZARDOUS): ", 1, 4, s)) return;
    if (applyRoadStatus(a, b, (RoadStatus)s)) rerouteAll(campus, *graph);   // enum values are 1..4
}

// ---------------- 9. shelter ----------------

void applyShelterSafe(int si, bool safe) {          // shared by menu 9 and the scenario file
    if (campus.shelters[si].safe == safe) {
        cout << "  " << code(campus.shelters[si].locIndex) << " is already " << (safe ? "SAFE" : "UNSAFE") << "\n";
        return;
    }
    undoStack.push(UndoAction{UNDO_SHELTER_SAFE, si, 0, campus.shelters[si].safe ? 1 : 0});
    setShelterSafe(campus, *graph, si, safe);
    logEvent("Shelter " + code(campus.shelters[si].locIndex) + (safe ? " SAFE" : " UNSAFE"));
}

void shelter() {
    int loc = readLocation("Shelter code: ");
    if (loc == -1) return;
    int si = campus.shelterAt[loc];
    if (si == -1) {
        cout << "  " << paint("[REJECTED]", C_BAD) << " " << code(loc) << " is not a shelter\n";
        return;
    }
    Shelter& S = campus.shelters[si];
    cout << "  " << code(loc) << ": " << S.occupancy << "/" << S.capacity << ", " << (S.safe ? "SAFE" : "UNSAFE") << "\n";
    int choice;
    if (!readInt("1) change capacity  2) mark UNSAFE  3) mark SAFE: ", 1, 3, choice)) return;
    if (choice == 1) {
        int cap;
        if (!readInt("New capacity: ", 0, 1000000, cap)) return;
        undoStack.push(UndoAction{UNDO_SHELTER_CAPACITY, si, 0, S.capacity});
        changeShelterCapacity(campus, *graph, si, cap);
        logEvent("Shelter " + code(loc) + " capacity " + to_string(cap));
    } else {
        applyShelterSafe(si, choice == 3);
    }
}

// ---------------- 10. undo ----------------

void undo() {
    UndoAction u;
    if (!undoStack.pop(u)) {                        // newest change comes out first (LIFO)
        cout << "  nothing to undo\n";
        return;
    }
    if (u.type == UNDO_ROAD_STATUS) {
        RoadStatus now = graph->getStatus(u.a, u.b);
        graph->setStatus(u.a, u.b, (RoadStatus)u.oldValue);
        cout << paint("[UNDO]", C_STACK) << " road " << code(u.a) << "-" << code(u.b) << ": " << statusName(now) << " -> "
             << statusName((RoadStatus)u.oldValue) << "\n";
        logEvent("Undo: road " + code(u.a) + "-" + code(u.b) + " " + statusName((RoadStatus)u.oldValue));
        rerouteAll(campus, *graph);
    } else if (u.type == UNDO_SHELTER_CAPACITY) {
        cout << paint("[UNDO]", C_STACK) << " shelter " << code(campus.shelters[u.a].locIndex) << " capacity back to " << u.oldValue
             << " (people already moved stay where they are)\n";
        changeShelterCapacity(campus, *graph, u.a, u.oldValue);
        logEvent("Undo: shelter " + code(campus.shelters[u.a].locIndex) + " capacity " + to_string(u.oldValue));
    } else {
        cout << paint("[UNDO]", C_STACK) << " shelter " << code(campus.shelters[u.a].locIndex) << " back to " << (u.oldValue ? "SAFE" : "UNSAFE") << "\n";
        setShelterSafe(campus, *graph, u.a, u.oldValue == 1);
        logEvent("Undo: shelter " + code(campus.shelters[u.a].locIndex) + (u.oldValue ? " SAFE" : " UNSAFE"));
    }
}

// ---------------- 11. search ----------------

void search() {
    string s;
    if (!readLine("Code to search (place like FCSE_FEE, or incident like I3): ", s)) return;
    s = upper(s);
    bool isIncident = s.size() > 1 && s[0] == 'I';
    for (size_t i = 1; isIncident && i < s.size(); i++)
        if (s[i] < '0' || s[i] > '9') isIncident = false;    // "INCUB" is a place, "I3" an incident
    if (isIncident) {
        int id;
        if (!toInt(s.substr(1), id)) {
            cout << "  " << paint("[REJECTED]", C_BAD) << " incident number is too big\n";
            return;
        }
        int idx = incidentIndex.search(incidentKey(id));
        cout << paint("[AVL]", C_AVL) << " searched " << incidentKey(id) << ": " << incidentIndex.lastSearchVisits() << " nodes visited (tree has "
             << incidentIndex.size() << " keys, height " << incidentIndex.getHeight() << ")\n";
        if (idx == -1) cout << "  not found\n";
        else showIncident(campus.incidents[idx]);
        cout << "  inorder:   ";
        incidentIndex.printInorder();
        cout << "  preorder:  ";
        incidentIndex.printPreorder();
        cout << "  postorder: ";
        incidentIndex.printPostorder();
        return;
    }
    int idx = codeIndex.search(s);
    cout << paint("[AVL]", C_AVL) << " searched " << s << ": " << codeIndex.lastSearchVisits() << " nodes visited (tree has " << codeIndex.size()
         << " keys, height " << codeIndex.getHeight() << ")\n";
    if (idx == -1) {
        cout << "  not found\n";
        return;
    }
    const Location& L = campus.locations[idx];
    cout << "  " << idx << " " << L.code << " " << name(idx) << ", " << locationTypeName(L.type) << ", " << L.people
         << " people";
    if (campus.shelterAt[idx] != -1) {
        const Shelter& S = campus.shelters[campus.shelterAt[idx]];
        cout << ", shelter " << S.occupancy << "/" << S.capacity << (S.safe ? " SAFE" : " UNSAFE");
    }
    cout << "\n";
    string yes;
    if (readLine("Show all place codes in sorted (inorder) order? (y/n): ", yes) && upper(yes) == "Y") {
        cout << "  ";
        codeIndex.printInorder();
    }
}

// ---------------- 12. reports ----------------

void reports() {
    int choice;
    if (!readInt("1) all reports  2) event log  3) edit an event  4) delete an event: ", 1, 4, choice)) return;
    if (choice == 1) {
        reportAssignments(campus);
        reportUnserved(campus, *graph);
        reportShelterUtilization(campus);
        reportHighRiskZones(campus, *graph);
        reportResources(campus);
        reportBottlenecks(campus, *graph);
        reportEventLog(eventLog);
    } else if (choice == 2) {
        reportEventLog(eventLog);
    } else {
        int id;
        if (!readInt("Event number: ", 1, 1000000, id)) return;
        if (choice == 3) {
            string text;
            if (!readLine("New text: ", text)) return;
            cout << (eventLog.update(id, text) ? "[OK] event changed\n" : "  [REJECTED] no such event\n");
        } else {
            cout << (eventLog.remove(id) ? "[OK] event deleted\n" : "  [REJECTED] no such event\n");
        }
    }
}

// ---------------- 13. performance ----------------

void performance() {
    if (!generateDataset(300, LARGE_FILE)) {
        cout << paint("[ERROR]", C_BAD) << " could not write " << LARGE_FILE << "\n";
        return;
    }
    runPerformanceTest(campusFile, LARGE_FILE);
}

// ---------------- 14. cancel ----------------

void cancel() {
    int choice;
    if (!readInt("1) cancel an allocation  2) cancel an incident: ", 1, 2, choice)) return;
    if (choice == 1) {
        reportAssignments(campus);
        int i;
        if (!readInt("Assignment number (#): ", 0, MAX_ALLOCATIONS - 1, i)) return;
        const Allocation& A = campus.allocations[i];
        if (!cancelAllocation(campus, *graph, i)) {
            cout << "  " << paint("[REJECTED]", C_BAD) << " no active assignment #" << i << "\n";
            return;
        }
        cout << paint("[OK]", C_OK) << " assignment #" << i << " cancelled: " << A.people << " people from " << code(A.fromLoc)
             << " are waiting again (use option 4 to place them)\n";
        logEvent("Assignment #" + to_string(i) + " cancelled");
        return;
    }
    int idx = readIncident("Incident number: ");
    if (idx == -1) return;
    if (!cancelIncident(campus, waiting, idx)) {
        cout << "  " << paint("[REJECTED]", C_BAD) << " incident " << idx << " is already completed or cancelled\n";
        return;
    }
    incidentIndex.verbose = true;                   // show AVL rotations on delete
    incidentIndex.remove(incidentKey(idx));
    incidentIndex.verbose = false;
    cout << paint("[OK]", C_OK) << " incident " << idx << " cancelled and removed from the search index\n";
    logEvent("Incident " + to_string(idx) + " cancelled");
}

// ---------------- 15. scenario file ----------------

void scenario() {
    ScenarioChange changes[100];
    int n = loadScenario(SCENARIO_FILE, campus, *graph, codeIndex, changes, 100);
    if (n <= 0) {
        cout << "  no changes applied\n";
        return;
    }
    cout << paint("[SCENARIO]", C_LOADER) << " " << n << " changes from " << SCENARIO_FILE << "\n";
    bool roadChanged = false;
    for (int i = 0; i < n; i++)                     // roads first ...
        if (changes[i].isRoad && applyRoadStatus(changes[i].a, changes[i].b, changes[i].status)) roadChanged = true;
    if (roadChanged) rerouteAll(campus, *graph);
    for (int i = 0; i < n; i++)                     // ... then shelters
        if (!changes[i].isRoad) applyShelterSafe(changes[i].shelterIndex, changes[i].safe);
}

// ---------------- main ----------------

void printLegend() {                                // which colour means what
    if (!useColor) return;
    cout << "Colours by file: " << paint("loader", C_LOADER) << "  " << paint("graph/BFS/DFS", C_GRAPH) << "  "
         << paint("AVL", C_AVL) << "  " << paint("heap", C_HEAP) << "  " << paint("planner", C_PLANNER) << "  "
         << paint("reports", C_REPORTS) << "  " << paint("undo", C_STACK) << "  " << paint("event log", C_LOG) << "\n";
    cout << "Results:         " << paint("green = OK", C_OK) << "  " << paint("yellow = warning", C_WARN) << "  "
         << paint("red = rejected / error", C_BAD) << "\n";
}

void printMenu() {
    cout << "\n" << paint("================ MENU ================", C_MENU) << "\n"
         << " 1 Campus map             9 Shelter capacity / safety\n"
         << " 2 Reachability (BFS/DFS) 10 Undo last change\n"
         << " 3 Routes (Dijkstra)      11 Search by code (AVL)\n"
         << " 4 Allocate evacuees      12 Reports\n"
         << " 5 Incidents              13 Performance test\n"
         << " 6 Dispatch a team        14 Cancel allocation / incident\n"
         << " 7 Complete a task        15 Apply emergency scenario file\n"
         << " 8 Road status             0 Exit\n";
}

int main(int argc, char* argv[]) {
    for (int i = 1; i < argc; i++) {                 // ./planner [--no-color] [campus file]
        string arg = argv[i];
        if (arg == "--no-color") useColor = false;
        else campusFile = arg;
    }
    cout << paint("====== CAMPUS EMERGENCY EVACUATION PLANNER ======", C_MENU) << "\n";
    if (!loadCampus(campusFile, campus, graph, codeIndex, incidentIndex)) {
        cout << "Could not load the campus. Run the program from the project folder.\n";
        delete graph;
        return 1;
    }
    for (int i = 0; i < campus.incidentCount; i++)
        if (campus.incidents[i].status == WAITING) waiting.insert(&campus.incidents[i]);
    cout << paint("[AVL]", C_AVL) << " " << codeIndex.size() << " place codes indexed (tree height " << codeIndex.getHeight() << "), "
         << incidentIndex.size() << " incidents indexed\n";
    cout << paint("[HEAP]", C_HEAP) << " " << waiting.size() << " incidents waiting for a team\n";
    printLegend();
    logEvent("Loaded " + campusFile);

    while (!inputEnded) {
        printMenu();
        int choice;
        if (!readInt("Enter choice: ", 0, 15, choice)) break;
        switch (choice) {
            case 0: inputEnded = true; break;
            case 1: showMap(); break;
            case 2: reachability(); break;
            case 3: routes(); break;
            case 4: allocate(); break;
            case 5: incidents(); break;
            case 6: dispatch(); break;
            case 7: complete(); break;
            case 8: roadStatus(); break;
            case 9: shelter(); break;
            case 10: undo(); break;
            case 11: search(); break;
            case 12: reports(); break;
            case 13: performance(); break;
            case 14: cancel(); break;
            case 15: scenario(); break;
        }
    }
    cout << "Goodbye.\n";
    delete graph;
    return 0;
}
