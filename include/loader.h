// loader.h - read + validate data files (Ayesha)
#ifndef LOADER_H
#define LOADER_H

#include <string>
#include "models.h"
#include "graph.h"
#include "avl.h"

// Load order matters: locations -> shelters -> teams -> roads -> incidents.
// Each returns number of accepted lines; bad lines print "[REJECTED] ..." and are skipped.
// File format (comma separated, one record per line):
//   locations.txt : id,name,type,people            e.g. L05,CS Block,BUILDING,200
//   shelters.txt  : id,locationId,capacity,safe    e.g. S1,L10,150,1
//   teams.txt     : id,name,locationId             e.g. R4,Medical Unit,L08
//   roads.txt     : from,to,distance,capacity,status   e.g. L05,L09,200,80,OPEN
//   incidents.txt : id,locationId,type,severity,people,time  e.g. I01,L05,Fire,5,200,1
int loadLocations(const std::string& file, CampusData& d, AVLTree& locIndex);
int loadShelters (const std::string& file, CampusData& d, const AVLTree& locIndex, AVLTree& shelterIndex);
int loadTeams    (const std::string& file, CampusData& d, const AVLTree& locIndex);
int loadRoads    (const std::string& file, Graph& g, const AVLTree& locIndex);
int loadIncidents(const std::string& file, CampusData& d, const AVLTree& locIndex, AVLTree& incIndex);

// Validation helpers
bool parseStatus(const std::string& s, RoadStatus& out);
bool parseLocationType(const std::string& s, LocationType& out);
bool isPositiveInt(const std::string& s);

// Writes a random campus of n locations into folder (for performance test)
bool generateDataset(int n, const std::string& folder);

#endif
