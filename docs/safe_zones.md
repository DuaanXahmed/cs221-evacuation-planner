# Safe zones and map clean-up (Dec 2026)

## How the safe zones were chosen

Each candidate was checked on Google satellite imagery. A safe zone had to be:

- **open-air**, with no roof overhead, so nothing can fall on people in an earthquake (Topi is in an active seismic area) and smoke cannot trap them in a fire;
- **away from building walls and not under heavy tree cover**, so falling debris and branches are less of a risk;
- **not needed by emergency services**: the helipad and the main gate stay clear;
- **spread across campus**, so every building has one within a short walk on the traced paths.

Capacity = estimated usable open area × 0.7 / 1.5 m² per person (same rule as before). The areas are measured from imagery; replace them with drawn polygons when you can.

| ID | Safe zone | Where | Usable area (m²) | Capacity | Mainly serves |
|---:|---|---|---:|---:|---|
| 12 | Main Ground | Cricket/football ground (was "Sports Ground") | 12,000 | 5,600 | Reserve: takes the overflow when the nearer zones are full |
| 13 | Tennis Courts | Open hard courts east of the Main Ground | 1,800 | 840 | Administration Block; overflow from the academic core |
| 6 | Basketball Court | Open courts beside the Sports Complex | 1,800 | 840 | Hostels 1, 2, 9, 10, Gym, Sports Complex, Student Mosque |
| 110 | Central Plaza | Paved plaza and parking west of GIKI Cafe | 2,000 | 933 | FBS, FCSE / FEE, FME, AHA Auditorium, ACB Entrance 1, GIKI Cafe; also the Central Mess and Hostels 3–6, 8, 11, 12 |
| 111 | Library Forecourt | Forecourt and parking south of the Central Library | 1,500 | 700 | Central Library, ACB Entrance 2, FMCE; overflow from Central Plaza |
| 112 | Brabers Yard | Open yard south of Brabers Building | 1,200 | 560 | Brabers, Incubation Center, Girls Hostel 13, Medical Center, Raju Hotel, Ayan Gardens |
| 113 | School Ground | Playground between GIKI Secondary School and the College | 1,500 | 700 | GIKI School / College, Tuck Mosque, HBL Branch, Parents Lodge |

**No longer safe zones:**

- **Sports Complex (5):** an indoor building (sports halls and squash courts), so it is now a building to evacuate, with 40 people.
- **GIKI Helipad (108):** it should stay clear for an air ambulance, and it is uphill and about 4 minutes past the last junction. It is kept as a location with 0 people.

### Effect on walking times (1.3 m/s on the traced paths)

| | Old (5 zones) | New (7 zones) |
|---|---:|---:|
| Average walk to the nearest zone (population-weighted) | 293 s | 126 s |
| Buildings more than 5 min from a zone | 19 | 1 |
| With capacity limits: average / worst walk | 360 s / 709 s | 142 s / 360 s |
| Total capacity / population | 8,025 / 3,625 | 10,173 / 3,665 |

Central Plaza is the nearest zone for about 1,950 people (the academic core, the Central Mess and Hostels 3–6, 8, 11 and 12), against a capacity of 933. The overflow goes to the Library Forecourt, Tennis Courts and Main Ground. The western hostels (3–6) are about 5 minutes from any zone because there is no open ground inside the hostel cluster.

## New paths (check on the ground)

- **Main Ground: J8 → Main Ground (67 m).** The ground's north edge is open to Hostel Rd at J8. Check that there is a gap in the boundary there.
- **School Ground: GIKI School / College → School Ground (88 m).** Runs along the south side of the school building.
- **Brabers Yard: Brabers Yard → J56 (16 m).**
- **Split paths:** Library → J23 now passes through the Library Forecourt, and J20 → GIKI Cafe passes through Central Plaza.

## Renamed places

Location IDs are unchanged. `tools/kml_to_dataset.py` maps the old names (`PREVIOUS_NAME`), so renamed places keep their IDs.

Hostel 09 → Hostel 9; H2–H12 → Hostel 2 … Hostel 12; Basket Ball Court → Basketball Court; Sports Ground → Main Ground; Tennis Court → Tennis Courts; GYM → Gym; Mosque → Student Mosque; Mess Entrancel 3 → Mess Entrance 3; FCSE/FEE → FCSE / FEE; Library → Central Library; HBL → HBL Branch; Raju → Raju Hotel; Ayan Gardens/HotnSpicy → Ayan Gardens / Hot n Spicy; Admin Block → Administration Block; GIKI cafe → GIKI Cafe; Giki Helipad → GIKI Helipad. The duplicate markers are now J74 (second J12) and J75 (second J69). Stray spaces were also removed (for example "Campus Main  Gate").

New codes: Sports Complex `S_CMPLX` → `SPCMPLX`; GIKI Helipad `S_HELI` → `HELI`; the new zones are `S_PLAZA`, `S_LIBFC`, `S_BYARD` and `S_SCHGND`.

## Path labels fixed

Every path is now named "A | B" after the two markers it actually connects. These were wrong before:

| Old label | Correct label |
|---|---|
| J4 \| J23 | J8 \| J24 |
| J26 \| J27 | J26 \| J64 |
| J27 \| Campus Main Gate | J26 \| Campus Main Gate |
| J28 | J26 \| J27 |
| J28 \| J29 | J27 \| J29 |
| J58 | J59 \| J60 |
| Mess Entrance 2 \| J2 | Mess Entrance 2 \| J10 |

The roads CSV typo "Brabers Building | J35" is gone; the path is "Brabers Building | J55".

## Added paths (Dec 2026)

Footpaths that were missing from the Google Earth trace, and the Faculty Club with its two access roads, were added to `giki.kml` from OpenStreetMap (OSM, © OpenStreetMap contributors, ODbL). They came from the team's OSM-based dataset (`roads_measured.csv`, `roads_geometry.csv`). `kml_to_dataset.py` was then run again, so every output file is built the same way as before. In the KML the added footpaths use the style `osm_footpath` (green), the Faculty Club roads `added_road`; on the map the footpaths are green dotted.

**IDs:** locations 0–113 keep their IDs, names, codes and coordinates. The new places are 114–121. No other road changed.

### New places

| ID | Code | Name | Type | People | What it is |
|---:|---|---|---|---:|---|
| 114 | FCLUB | Faculty Club | BUILDING | 30 (assumed) | OSM building centre, where both its roads start |
| 115 | J76 | J76 | JUNCTION | 0 | Footpaths meet south-west of FBS |
| 116 | J77 | J77 | JUNCTION | 0 | On `J8 \| J24`, 34.7 m from J8 |
| 117 | J78 | J78 | JUNCTION | 0 | On `J36 \| J37`, 17.8 m from J36 |
| 118 | J79 | J79 | JUNCTION | 0 | On `J73 \| J55`, 36.1 m from J73 |
| 119 | J80 | J80 | JUNCTION | 0 | On the helipad path, 108.3 m from J38 |
| 120 | J81 | J81 | JUNCTION | 0 | On the helipad path, 126.6 m from J38 |
| 121 | J82 | J82 | JUNCTION | 0 | On the helipad path, 35.4 m before the helipad |

### Paths split by a new junction

The pieces have the same total length as the original path, so no distance changed.

| Original path | Length | New pieces |
|---|---:|---|
| J8 \| J24 | 151.8 m | J8 \| J77, J77 \| J24 |
| J36 \| J37 | 102.1 m | J37 \| J78, J78 \| J36 |
| J73 \| J55 | 112.2 m | J55 \| J79, J79 \| J73 |
| GIKI Helipad \| J38 | 289.7 m | J38 \| J80, J80 \| J81, J81 \| J82, J82 \| GIKI Helipad |

### New paths

| Path | Length | Source | Note |
|---|---:|---|---|
| FCSE / FEE \| J76 | 155.0 m | OSM footway, way 352112708 | West exit of FCSE. The first 65 m, from the FCSE marker to where the footway starts, is a straight-line estimate of the walk through the building |
| Mess Entrance 1 \| J76 | 90.2 m | OSM footways, way 352112708 | Mess Entrance 1 sits on the same footpath, 16 m north of where OSM's footpaths meet |
| J76 \| J77 | 20.0 m | OSM footway, way 995900279 | Down to Hostel Road |
| J78 \| J40 | 68.3 m | OSM path, way 1513248465 | Towards the Medical Centre |
| J79 \| J80 | 103.6 m | OSM path, way 1378844656 | East of the Library up to Faculty Club Road |
| Faculty Club \| J81 | 182.9 m | OSM way 1378844657 + Google Maps | Faculty Club driveway; it has steps |
| Faculty Club \| J82 | 240.3 m | OSM way 235168208 | GIK Institute Faculty Club Road. Its south end is joined to the helipad path, 17 m away, where the two maps trace the same road |

Costs and capacities follow the same rules as every other path: walking seconds at 1.3 m/s, and 120 people/min (3 m wide). The driveway's steps would really carry fewer people.

### OSM footpaths not added

- **Already traced:** 13 OSM footpaths were already in the KML, within about 12 m of a traced path, so adding them would only duplicate those paths. These include Mess Entrance 1 → J18 → FBS, J60 → J61, J60 → J54 → J56, and the paths around the Library, Brabers, J61–J70 and FMCE.
- **Dead end:** the 24 m footway from the footpaths south-west of FBS towards the Student Mosque was left out. Its other end joins a pedestrian street that is not in this map.

### Effect (same method as the table above: nearest safe zone, walking time)

| | Before | After |
|---|---:|---:|
| Average walk to the nearest zone (population-weighted) | 126 s | 127 s |
| Same, if routes may not pass through a building or safe zone | 158 s | 154 s |
| Buildings more than 5 min from a zone | 1 (Hostel 4) | 2 (Hostel 4, Faculty Club) |
| Total capacity / population | 10,173 / 3,665 | 10,173 / 3,695 |

- **Faster walks:**
  - Medical Center: 273 s → 194 s
  - Ayan Gardens / Hot n Spicy: 257 s → 205 s
  - FCSE / FEE: 263 s → 213 s, when routes may not pass through buildings. Its new west exit reaches the Main Ground without going through GIKI Cafe.
- **Faculty Club:** this is a new building far from every zone, just over 5 minutes away (307 s to the Library Forecourt). That is why the plain average rises by 1 s.
- **Capacity-limited walks:** the "with capacity limits" figures in the table above were not recomputed.
