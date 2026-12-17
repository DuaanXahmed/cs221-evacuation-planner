// planner.h - shelter allocation + team assignment (Sadaan)
//
// WHAT THIS PART DOES:
//   Decides WHO GOES WHERE:
//   - evacuees: people in each building are sent to the nearest safe shelter that has space
//     (nearest = shortest walking time from Dijkstra);
//   - rescue teams: the nearest free team of the right type is sent to an incident.
//   When a road or shelter changes, it moves the affected people to new routes or shelters.
//
// Functions that change who goes where also update the people counted on each road (Graph loads),
// so they take a non-const Graph&.
#ifndef PLANNER_H
#define PLANNER_H

#include <string>
#include "models.h"
#include "graph.h"
#include "heap.h"

// People from building `loc` that already have a shelter (sum of active allocations).
int  allocatedFrom(const CampusData& d, int loc);

// Allocate everyone still waiting at building `fromLoc` (nearest safe shelter with space first).
// Skips full/unsafe shelters and prints the reason. Returns people NOT served.
int  allocateEvacuees(CampusData& d, Graph& g, int fromLoc);

// Allocate all buildings that still have people waiting. Returns total unserved.
int  allocateAll(CampusData& d, Graph& g);

// Shelter capacity changed: if it now holds too many, the newest allocations move elsewhere.
bool changeShelterCapacity(CampusData& d, Graph& g, int shelterIndex, int newCapacity);

// Shelter marked unsafe (or safe again): if unsafe, everyone in it is moved to other safe shelters.
bool setShelterSafe(CampusData& d, Graph& g, int shelterIndex, bool safe);

// Recompute routes for existing allocations after a road change and print what changed.
// Allocations whose shelter can no longer be reached are moved to other shelters.
void rerouteAll(CampusData& d, Graph& g);

// Team choice: a FREE team whose type suits the incident (teamSuits); nearest by travel time.
// If no suitable team is free, the nearest free team of any type. Returns team index or -1 (none free).
bool teamSuits(TeamType t, const std::string& kind);   // FIRE/GAS_LEAK->FIRE, MEDICAL->AMBULANCE, others->any
int  assignTeam(CampusData& d, const Graph& g, int incidentIndex);

// Give a team chosen by the user to a waiting incident. Refuses a busy team (no double assignment),
// an incident that is not waiting, or a team that cannot reach it. Caller removes it from the heap.
bool assignChosenTeam(CampusData& d, const Graph& g, int incidentIndex, int teamIndex);

// Mark incident done and free its team (the team is now at the incident's location).
bool completeTask(CampusData& d, int incidentIndex);

// Cancel one allocation: its people are waiting again (run allocation again to place them).
bool cancelAllocation(CampusData& d, Graph& g, int allocIndex);

// Cancel an incident: remove it from the heap if waiting, free its team if dispatched.
bool cancelIncident(CampusData& d, IncidentHeap& h, int incidentIndex);

#endif
