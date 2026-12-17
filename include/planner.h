// planner.h - shelter allocation + team assignment (Sadaan)
#ifndef PLANNER_H
#define PLANNER_H

#include "models.h"
#include "graph.h"
#include "heap.h"

// Allocate everyone at building `fromLoc` to shelters (nearest safe shelter with space first).
// Skips full/unsafe shelters and prints the reason. Returns people NOT served.
int  allocateEvacuees(CampusData& d, const Graph& g, int fromLoc);

// Allocate all buildings that have people. Returns total unserved.
int  allocateAll(CampusData& d, const Graph& g);

// Shelter capacity changed: move extra people to the next safe shelter.
bool changeShelterCapacity(CampusData& d, const Graph& g, int shelterIndex, int newCapacity);

// Shelter marked unsafe (or safe again): if unsafe, move everyone in it to other safe shelters.
bool setShelterSafe(CampusData& d, const Graph& g, int shelterIndex, bool safe);

// Recompute routes for existing allocations after a road change.
void rerouteAll(CampusData& d, Graph& g);

// Team choice: a FREE team whose type suits the incident (teamSuits); nearest by travel time.
// If no suitable team is free, the nearest free team of any type. Returns team index or -1 (none free).
bool teamSuits(TeamType t, const std::string& kind);   // FIRE/GAS_LEAK->FIRE, MEDICAL->AMBULANCE, others->any
int  assignTeam(CampusData& d, const Graph& g, int incidentIndex);

// Mark incident done and free its team. Returns false if invalid.
bool completeTask(CampusData& d, int incidentIndex);

// Cancel one allocation: free its shelter places. Returns false if invalid or already cancelled.
bool cancelAllocation(CampusData& d, int allocIndex);

// Cancel an incident: remove it from the heap and free its team if it had one.
bool cancelIncident(CampusData& d, IncidentHeap& h, int incidentIndex);

#endif