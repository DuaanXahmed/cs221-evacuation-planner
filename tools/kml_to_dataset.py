# tools/kml_to_dataset.py: Google Earth wali map (data/giki.kml) ko hamare format mein badalti hai, aur data/campus_small.txt + dono .csv files isi ne banayi thin.
# Saari values isi ke formulas se aayi hain: walking time = length ÷ 1.3 m/s, road capacity = 3 m × 40 log/min, aur shelter capacity.
# Dec mein OSM footpaths aur Faculty Club roads add karte waqt maine isi script ko change kiya tha.
# tools/draw_campus_small.py: data se report/giki_campus_map.png (campus ka map) banati hai.
"""Convert the GIKI Google Earth KML into campus_small.txt (CS221 evacuation planner format).

Usage: python3 kml_to_dataset.py giki.kml outdir

Rules (write these into the report as assumptions):
  - Markers are building entrances, junctions, shelters or gates; paths run marker to marker.
  - A path end attaches to the nearest marker within SNAP_M metres, otherwise the script stops.
  - Path length = sum of haversine distances along the drawn line (metres).
  - baseCost = walking time in seconds = length / 1.3 m/s (Helbing et al.: mean desired speed ~1.34 m/s).
  - Road capacity = width (m) x 40 people/min/m (Fruin LOS C design flow). No widths were drawn,
    so every path uses DEFAULT_WIDTH_M.
  - Shelter capacity = usable area x 0.7 / 1.5 m^2 per person. No areas were drawn yet, so the
    areas below are rough satellite estimates to be replaced with drawn polygons.
  - Shelters (safe zones) are open-air spaces only, checked on satellite imagery (Dec 2026):
    no indoor halls (earthquake/fire risk), nothing under heavy tree cover, and the helipad is
    kept clear for air ambulances. See docs/safe_zones.md.
  - Populations are estimates for a weekday-afternoon scenario; change them in POP below.
  - Dec 2026: footpaths that were missing from the traced map, and the Faculty Club with its two
    access roads, were added to giki.kml from OpenStreetMap (ODbL). They use the KML styles
    "osm_footpath" and "added_road". See docs/safe_zones.md, section "Added paths".
"""
import sys, os, math, re, csv, xml.etree.ElementTree as ET
from collections import Counter

NS = {"k": "http://www.opengis.net/kml/2.2"}
SNAP_M = 25.0
WALK = 1.3
DEFAULT_WIDTH_M = 3.0
FLOW = 40

# Places treated as shelters (open-air safe zones), with an estimated usable open area in m^2
# measured on satellite imagery (replace with drawn polygons).
SHELTER_AREA = {
    "Main Ground": 12000,        # cricket/football ground, primary assembly area
    "Tennis Courts": 1800,
    "Basketball Court": 1800,
    "Central Plaza": 2000,       # paved plaza/parking west of GIKI Cafe (academic core)
    "Library Forecourt": 1500,   # forecourt/parking south of Central Library
    "Brabers Yard": 1200,        # open yard south of Brabers Building (north-east)
    "School Ground": 1500,       # playground between GIKI Secondary School and College (east)
}
GATES = {"Campus Main Gate"}
# Duplicate marker names in the KML: the second occurrence gets a new name.
# (The KML now names them J74 and J75 itself, so this no longer triggers.)
RENAME_SECOND = {"J12": "J74", "J69": "J75"}
# Places renamed in the KML (Dec 2026). Used so renamed places keep their old IDs.
PREVIOUS_NAME = {
    "Hostel 09": "Hostel 9", "H2": "Hostel 2", "H3": "Hostel 3", "H4": "Hostel 4", "H5": "Hostel 5",
    "H6": "Hostel 6", "H8": "Hostel 8", "H11": "Hostel 11", "H12": "Hostel 12",
    "Basket Ball Court": "Basketball Court", "Sports Ground": "Main Ground", "Tennis Court": "Tennis Courts",
    "GYM": "Gym", "Mosque": "Student Mosque", "Mess Entrancel 3": "Mess Entrance 3",
    "FCSE/FEE": "FCSE / FEE", "Library": "Central Library", "HBL": "HBL Branch", "Raju": "Raju Hotel",
    "Ayan Gardens/HotnSpicy": "Ayan Gardens / Hot n Spicy", "Admin Block": "Administration Block",
    "GIKI cafe": "GIKI Cafe", "Giki Helipad": "GIKI Helipad",
}

# Population estimates (weekday afternoon). Anything not listed gets DEFAULT_POP.
DEFAULT_POP = 30
POP = {
    "hostel": 80,                   # most residents out at class; ~180 at night
    "Girls Hostel 13": 80,
    "FBS": 250, "FCSE / FEE": 300, "FME": 250, "FMCE": 250,
    "ACB Entrance 1 / Faculty Cafe": 150, "ACB Entrance 2": 150,
    "AHA Auditorium": 200, "Central Library": 120, "GIKI School / College": 300,
    "Administration Block": 80, "GIKI Medical Center": 30, "Incubation Center": 40,
    "LOGIK": 40, "Brabers Building": 60, "Gym": 40, "Student Mosque": 30, "Tuck Mosque": 30,
    "Mess Entrance 1": 50, "Mess Entrance 2": 50, "Mess Entrance 3": 50, "Mess Entrance 4": 50,
    "GIKI Cafe": 40, "HBL Branch": 15, "HVAC Plant": 5, "Parents Lodge": 20,
    "Campus General Store": 20, "Raju Hotel": 20, "Ayan Gardens / Hot n Spicy": 25,
    "Sports Complex": 40,           # indoor; evacuated like any building
    "GIKI Helipad": 0,              # kept clear for air ambulance; nobody to evacuate
    "Faculty Club": 30,             # added Dec 2026
}


def hav(a, b):
    R = 6371000.0
    la1, lo1, la2, lo2 = map(math.radians, (a[0], a[1], b[0], b[1]))
    d = math.sin((la2 - la1) / 2) ** 2 + math.cos(la1) * math.cos(la2) * math.sin((lo2 - lo1) / 2) ** 2
    return 2 * R * math.asin(math.sqrt(d))


def clean(name):
    return re.sub(r"\s+", " ", name).strip()


def kind(name):
    if name in SHELTER_AREA: return "SHELTER"
    if name in GATES: return "GATE"
    if re.fullmatch(r"J\d+", name): return "JUNCTION"
    return "BUILDING"


def is_hostel(name):
    return bool(re.fullmatch(r"H\d+", name) or name.startswith("Hostel"))


def code_for(name):
    if re.fullmatch(r"[HJ]\d+", name): return name
    m = re.fullmatch(r"Hostel 0?(\d+)", name)
    if m: return "H" + m.group(1)
    fixed = {"Girls Hostel 13": "GH13", "Campus Main Gate": "GATE1", "Main Ground": "S_GRND",
             "Sports Complex": "SPCMPLX", "Basketball Court": "S_BBALL", "Tennis Courts": "S_TENNIS",
             "Central Plaza": "S_PLAZA", "Library Forecourt": "S_LIBFC", "Brabers Yard": "S_BYARD",
             "School Ground": "S_SCHGND",
             "GIKI Helipad": "HELI", "Mess Entrance 3": "MESS3", "Mess Entrance 1": "MESS1",
             "Mess Entrance 2": "MESS2", "Mess Entrance 4": "MESS4", "ACB Entrance 1 / Faculty Cafe": "ACB1",
             "ACB Entrance 2": "ACB2", "GIKI School / College": "SCHOOL", "GIKI Medical Center": "MED",
             "AHA Auditorium": "AHA", "Ayan Gardens / Hot n Spicy": "AYAN", "Campus General Store": "STORE",
             "Incubation Center": "INCUB", "Parents Lodge": "PLODGE", "Administration Block": "ADMIN",
             "HVAC Plant": "HVAC", "Tuck Mosque": "TMOSQ", "Student Mosque": "MOSQ", "GIKI Cafe": "CAFE",
             "FCSE / FEE": "FCSE_FEE", "Central Library": "LIB", "Brabers Building": "BRABERS",
             "HBL Branch": "HBL", "Raju Hotel": "RAJU", "Gym": "GYM",
             "Faculty Club": "FCLUB"}
    return fixed.get(name, re.sub(r"[^A-Za-z0-9]", "", name).upper()[:8])


def main(kml, out):
    root = ET.parse(kml).getroot()
    pts, lines, seen = [], [], Counter()
    for pm in root.iter("{http://www.opengis.net/kml/2.2}Placemark"):
        name = clean(pm.find("k:name", NS).text or "")
        p = pm.find(".//k:Point/k:coordinates", NS)
        l = pm.find(".//k:LineString/k:coordinates", NS)
        if p is not None:
            seen[name] += 1
            if seen[name] == 2 and name in RENAME_SECOND:
                name = RENAME_SECOND[name]
            lo, la = map(float, p.text.strip().split(",")[:2])
            pts.append({"name": name, "lat": la, "lon": lo})
        elif l is not None:
            c = [(float(x.split(",")[1]), float(x.split(",")[0])) for x in l.text.split()]
            lines.append((name, c))

    def snap(c, label):
        i = min(range(len(pts)), key=lambda k: hav(c, (pts[k]["lat"], pts[k]["lon"])))
        d = hav(c, (pts[i]["lat"], pts[i]["lon"]))
        if d > SNAP_M:
            sys.exit(f"Path '{label}' ends {d:.0f} m from the nearest marker ({pts[i]['name']}). Fix it in Google Earth.")
        return i

    edges, mislabel = [], []
    for label, c in lines:
        a, b = snap(c[0], label), snap(c[-1], label)
        if a == b: sys.exit(f"Path '{label}' starts and ends at the same marker.")
        L = sum(hav(c[k], c[k + 1]) for k in range(len(c) - 1))
        ends = {pts[a]["name"], pts[b]["name"]}
        written = {clean(x) for x in label.split("|")}
        if len(written) != 2 or not all(any(w.lower().replace(" ", "") in e.lower().replace(" ", "") or
                                             e.lower().replace(" ", "") in w.lower().replace(" ", "") or
                                             (w.startswith("H") and w[1:].isdigit() and e.endswith(w[1:].zfill(2)) or e.endswith(" " + w[1:]))
                                             for e in ends) for w in written):
            mislabel.append((label, pts[a]["name"], pts[b]["name"]))
        edges.append({"a": a, "b": b, "len": L, "label": label, "pts": c})

    deg = Counter()
    for e in edges: deg[e["a"]] += 1; deg[e["b"]] += 1
    isolated = [p["name"] for i, p in enumerate(pts) if deg[i] == 0]
    keep = [i for i in range(len(pts)) if deg[i] > 0]
    # Keep IDs stable across re-runs: places already in the previous locations CSV keep their
    # old ID, new places are added after them. (Tests and notes refer to IDs.)
    prev_csv = os.path.join(out, "campus_small_locations.csv")
    if os.path.exists(prev_csv):
        with open(prev_csv, newline="") as f:
            old_id = {PREVIOUS_NAME.get(r["name"], r["name"]): int(r["id"]) for r in csv.DictReader(f)}
        known = sorted([i for i in keep if pts[i]["name"] in old_id], key=lambda i: old_id[pts[i]["name"]])
        keep = known + [i for i in keep if pts[i]["name"] not in old_id]
        gone = sorted(set(old_id) - {pts[i]["name"] for i in keep})
        if gone:
            print("WARNING: these places were in the old dataset but are gone now:", gone)
    newid = {old: k for k, old in enumerate(keep)}
    nodes = [pts[i] for i in keep]
    for k, p in enumerate(nodes):
        p["id"] = k
        p["type"] = kind(p["name"])
        p["code"] = code_for(p["name"])
        if p["type"] == "BUILDING":
            p["pop"] = POP["hostel"] if is_hostel(p["name"]) else POP.get(p["name"], DEFAULT_POP)
            if p["name"] in POP: p["pop"] = POP[p["name"]]
        else:
            p["pop"] = 0
    dupcodes = [c for c, n in Counter(p["code"] for p in nodes).items() if n > 1]
    assert not dupcodes, dupcodes
    for e in edges: e["a"], e["b"] = newid[e["a"]], newid[e["b"]]

    shelters = [p for p in nodes if p["type"] == "SHELTER"]
    for s in shelters:
        s["cap"] = int(SHELTER_AREA[s["name"]] * 0.7 / 1.5)

    # Sample teams and incidents (Member C owns these rows; adjust freely).
    by = {p["name"]: p["id"] for p in nodes}
    teams = [(0, "AMB1", "AMBULANCE", by["GIKI Medical Center"]), (1, "AMB2", "AMBULANCE", by["GIKI Medical Center"]),
             (2, "FIRE1", "FIRE", by["HVAC Plant"]), (3, "FIRE2", "FIRE", by["Administration Block"]),
             (4, "SEC1", "SECURITY", by["Campus Main Gate"]), (5, "SEC2", "SECURITY", by["Hostel 10"])]
    incidents = [
        (0, by["FCSE / FEE"], "FIRE", 5, 300, 0), (1, by["Mess Entrance 1"], "GAS_LEAK", 4, 200, 2),
        (2, by["Hostel 9"], "MEDICAL", 2, 1, 3), (3, by["FMCE"], "GAS_LEAK", 5, 250, 5),
        (4, by["Central Library"], "STRUCTURAL", 3, 120, 6), (5, by["Hostel 11"], "FIRE", 4, 80, 8),
        (6, by["AHA Auditorium"], "MEDICAL", 3, 5, 9), (7, by["Girls Hostel 13"], "WEATHER", 2, 80, 10),
        (8, by["GIKI School / College"], "STRUCTURAL", 4, 300, 11), (9, by["Hostel 4"], "MEDICAL", 3, 2, 12),
        (10, by["FBS"], "FIRE", 4, 250, 12), (11, by["Parents Lodge"], "WEATHER", 1, 20, 15)]

    os.makedirs(out, exist_ok=True)
    tot_pop = sum(p["pop"] for p in nodes)
    with open(os.path.join(out, "campus_small.txt"), "w") as f:
        f.write("# GIKI campus evacuation dataset, traced in Google Earth (Nov 2026) and converted by kml_to_dataset.py\n")
        f.write(f"# {len(nodes)} locations, {len(edges)} roads, {len(shelters)} shelters, {len(teams)} teams, {len(incidents)} incidents\n")
        f.write("# baseCost = walking seconds at 1.3 m/s; road capacity = 3 m x 40 people/min/m (assumed width)\n")
        f.write("# shelter capacity = estimated usable area x 0.7 / 1.5 m2 per person; populations = weekday-afternoon estimates\n")
        f.write("# shelters = open-air safe zones checked on satellite imagery (Dec 2026), see docs/safe_zones.md\n")
        f.write("# footpaths missing from the trace and the Faculty Club roads added from OpenStreetMap (Dec 2026)\n")
        f.write("# TEAMS and INCIDENTS rows are samples for Member C to adjust\n\n")
        f.write(f"LOCATIONS {len(nodes)}\n# id code name type population\n")
        for p in nodes:
            f.write(f"{p['id']} {p['code']} {p['name'].replace(' / ', '/').replace(' ', '_')} {p['type']} {p['pop']}\n")
        f.write(f"\nROADS {len(edges)}\n# from to baseCost(s) capacity(people/min) status  (lengths in campus_small_roads.csv)\n")
        for e in edges:
            f.write(f"{e['a']} {e['b']} {max(1, round(e['len'] / WALK))} {int(DEFAULT_WIDTH_M * FLOW)} OPEN\n")
        f.write(f"\nSHELTERS {len(shelters)}\n# locationId capacity\n")
        for s in shelters: f.write(f"{s['id']} {s['cap']}\n")
        f.write(f"\nTEAMS {len(teams)}\n# id code type locationId\n")
        for t in teams: f.write(" ".join(map(str, t)) + "\n")
        f.write(f"\nINCIDENTS {len(incidents)}\n# id locationId kind severity affected timeReceived\n")
        for i in incidents: f.write(" ".join(map(str, i)) + "\n")

    with open(os.path.join(out, "campus_small_roads.csv"), "w", newline="") as f:
        w = csv.writer(f); w.writerow(["from_id", "to_id", "from_code", "to_code", "length_m", "cost_s", "capacity", "status", "drawn_as"])
        for e in edges:
            w.writerow([e["a"], e["b"], nodes[e["a"]]["code"], nodes[e["b"]]["code"], round(e["len"], 1),
                        max(1, round(e["len"] / WALK)), int(DEFAULT_WIDTH_M * FLOW), "OPEN", e["label"]])

    with open(os.path.join(out, "campus_small_locations.csv"), "w", newline="") as f:
        w = csv.writer(f); w.writerow(["id", "code", "name", "type", "population", "lat", "lon"])
        for p in nodes: w.writerow([p["id"], p["code"], p["name"], p["type"], p["pop"], f"{p['lat']:.7f}", f"{p['lon']:.7f}"])

    return nodes, edges, shelters, isolated, mislabel, tot_pop


if __name__ == "__main__":
    nodes, edges, shelters, isolated, mislabel, tot = main(sys.argv[1], sys.argv[2])
    print(len(nodes), "locations", len(edges), "roads", len(shelters), "shelters; total pop", tot,
          "shelter cap", sum(s["cap"] for s in shelters))
    print("isolated (dropped):", isolated)
    print("labels not matching geometry:")
    for m in mislabel: print("  ", m)
