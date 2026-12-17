# CS221 Campus Evacuation Planner

C++ console program that plans campus evacuation routes, fills shelters within capacity, ranks emergencies and dispatches rescue teams.

## Build and run
```
g++ -std=c++17 -Iinclude src/*.cpp -o planner
./planner
```
C++17 is needed (structs use default member values).

## Data
- Input: `data/campus_small.txt` (122 locations, 146 roads, 7 shelters, 6 teams, 12 incidents).
- Format: five sections, `LOCATIONS n`, `ROADS n`, `SHELTERS n`, `TEAMS n` and `INCIDENTS n`. Rows are space-separated and `#` starts a comment. Full field list in `include/loader.h`.
- IDs are numbers 0..n-1 and equal the graph index. Users type location **codes** (for example `FCSE_FEE`); the AVL tree turns a code into an index.
- Units: road cost = walking **seconds** (length / 1.3 m/s); road capacity = **people per minute**; shelter capacity = people.
- `data/scenario_emergency.txt`: changes to apply while the program runs (test: change while running).
- Map of the network: `report/giki_campus_map.png`. How the data was made: `docs/safe_zones.md`.
- Rebuild the data after editing `data/giki.kml`:
  ```
  python3 tools/kml_to_dataset.py data/giki.kml data
  python3 tools/draw_campus_small.py data report/giki_campus_map.png
  ```
- Credit: base dataset traced by our classmate (name him in the report); added footpaths from OpenStreetMap contributors (ODbL).

## Rules (agreed, do not change alone)
- Cost rule: OPEN = cost, CONGESTED = cost x 1.5, HAZARDOUS = cost x 3, BLOCKED = unusable.
- Routing rule: a route may start or end at a building or shelter but never pass through one (`Graph::canExpand`).
- Incident order: higher severity, then more people affected, then earlier time. Shown priority = severity x 1000 + affected.
- Never allocate more people than a shelter's capacity, and never to an unsafe shelter.
- Own data structures only: no STL `priority_queue`, `map`, `set` or `sort`.

## Team
| Member | Files |
|---|---|
| Sadaan | `graph.h`, `graph.cpp`, `planner.h`, `planner.cpp` |
| Duaan | `stack.h`, `queue.h`, `avl.h`, `avl.cpp`, `heap.h`, `heap.cpp`, `traversal.cpp`, `main.cpp` |
| Ayesha | `loader.h`, `loader.cpp`, `eventlog.h`, `eventlog.cpp`, `sorting.h`, `reports.h`, `reports.cpp` |

Work on your own branch (`sadaan-graph`, `duaan-avl-heap`, `ayesha-sort-reports`) and merge into `main` through a Pull Request.