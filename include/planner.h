// planner.h - shelter allocation + team assignment (Sadaan)
#ifndef PLANNER_H
#define PLANNER_H

#include "models.h"
#include "graph.h"

// Allocate everyone at building `fromLoc` to shelters (nearest feasible first).
// Skips full/unsafe shelters and prints the reason. Returns people NOT served.
int  allocateEvacuees(CampusData& d, const Graph& g, int fromLoc);

// Allocate all buildings that have people. Returns total unserved.
int  allocateAll(CampusData& d, const Graph& g);

// Shelter capacity changed: move extra people to the next safe shelter.
bool changeShelterCapacity(CampusData& d, const Graph& g, int shelterIndex, int newCapacity);

// Recompute routes for existing allocations after a road change.
void rerouteAll(CampusData& d, Graph& g);

// Pick nearest FREE team for incident; returns team index or -1 (none free).
int  assignTeam(CampusData& d, const Graph& g, int incidentIndex);

// Mark incident done and free its team. Returns false if invalid.
bool completeTask(CampusData& d, int incidentIndex);

#endif
