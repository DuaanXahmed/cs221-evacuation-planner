# this file is doing : data se report/giki_campus_map.png (campus ka map) banati hai.
"""Draw the campus_small network (same look as giki_campus_map.png).

Usage: python3 draw_campus_small.py <folder with campus_small_*.csv and giki.kml> [output.png]
Paths added in Dec 2026 are read from the KML styles: "osm_footpath" is drawn green dotted,
"added_road" grey like the other walking paths.
"""
import csv, math, os, re, sys
import xml.etree.ElementTree as ET
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.lines import Line2D

D = sys.argv[1] if len(sys.argv) > 1 else "."
OUT = sys.argv[2] if len(sys.argv) > 2 else os.path.join(D, "giki_campus_map.png")
NS = "{http://www.opengis.net/kml/2.2}"

locs = list(csv.DictReader(open(os.path.join(D, "campus_small_locations.csv"), encoding="utf-8")))
roads = list(csv.DictReader(open(os.path.join(D, "campus_small_roads.csv"), encoding="utf-8")))
shel = {}
sec = None
for line in open(os.path.join(D, "campus_small.txt"), encoding="utf-8"):
    t = line.split()
    if not t or t[0].startswith("#"):
        continue
    if t[0] in ("LOCATIONS", "ROADS", "SHELTERS", "TEAMS", "INCIDENTS"):
        sec = t[0]
        continue
    if sec == "SHELTERS":
        shel[int(t[0])] = int(t[1])

# which path labels are footpaths added from OpenStreetMap
foot = set()
for pm in ET.parse(os.path.join(D, "giki.kml")).getroot().iter(NS + "Placemark"):
    st = pm.find(NS + "styleUrl")
    if st is not None and st.text == "#osm_footpath":
        foot.add(re.sub(r"\s+", " ", pm.find(NS + "name").text).strip())

lat0 = min(float(r["lat"]) for r in locs)
lon0 = min(float(r["lon"]) for r in locs)
KX = 111320 * math.cos(math.radians(34.07))
KY = 110950
P = {int(r["id"]): ((float(r["lon"]) - lon0) * KX, (float(r["lat"]) - lat0) * KY) for r in locs}
T = {int(r["id"]): r["type"] for r in locs}
C = {int(r["id"]): r["code"] for r in locs}
N = {int(r["id"]): r["name"] for r in locs}

LEFT_LABELS = {"S_PLAZA"}   # safe-zone labels drawn on the left so they do not cover nearby buildings

fig, ax = plt.subplots(figsize=(16, 11), dpi=150)
ax.grid(True, color="#e6e6e6", lw=0.8, zorder=0)
for r in roads:
    a, b = int(r["from_id"]), int(r["to_id"])
    (x1, y1), (x2, y2) = P[a], P[b]
    if r["drawn_as"] in foot:
        ax.plot([x1, x2], [y1, y2], color="#2e7d32", lw=2.2, ls=(0, (1.2, 1.6)), zorder=2,
                solid_capstyle="round", dash_capstyle="round")
    else:
        ax.plot([x1, x2], [y1, y2], color="#b0b0b0", lw=1.8, zorder=1)

for i, (x, y) in P.items():
    t = T[i]
    if t == "JUNCTION":
        ax.plot(x, y, "o", ms=4.5, mfc="white", mec="#8a8a8a", mew=0.9, zorder=3)
        ax.text(x + 3, y - 7, C[i], fontsize=6, color="#666", zorder=4)
    elif t == "SHELTER":
        ax.plot(x, y, "s", ms=17, color="#00b894", mec="#1b1b1b", mew=1.0, zorder=5)
        left = C[i] in LEFT_LABELS
        ax.text(x - 9 if left else x + 9, y + 4, f"{i} {N[i]}\ncap {shel[i]}", fontsize=9.5, fontweight="bold",
                zorder=6, ha="right" if left else "left", bbox=dict(fc="white", ec="none", alpha=0.75, pad=0.5))
    elif t == "GATE":
        ax.plot(x, y, "D", ms=15, color="#f26b21", mec="#1b1b1b", mew=1.0, zorder=5)
        ax.text(x + 8, y + 2, f"{i} {N[i]}", fontsize=9.5, fontweight="bold", zorder=6)
    else:
        ax.plot(x, y, "o", ms=7.5, color="#1f77e4", zorder=5)
        ax.text(x + 4, y + 4, f"{i} {C[i]}", fontsize=8.5, zorder=6)

xs = [p[0] for p in P.values()]
ys = [p[1] for p in P.values()]
ax.set_xlim(min(xs) - 25, max(xs) + 30)
ax.set_ylim(min(ys) - 45, max(ys) + 30)
ax.plot([0, 100], [min(ys) - 30, min(ys) - 30], color="black", lw=3, zorder=7)
ax.text(50, min(ys) - 40, "100 m", ha="center", fontsize=9)
ax.set_aspect("equal")
ax.set_xlabel("metres east", fontsize=11, color="#555")
ax.set_ylabel("metres north", fontsize=11, color="#555")
for s in ax.spines.values():
    s.set_color("#dddddd")
ax.tick_params(colors="#555")

n_loc, n_road = len(locs), len(roads)
ax.set_title(f"GIKI campus evacuation network: {n_loc} locations, {n_road} roads, {len(shel)} safe zones",
             loc="left", fontsize=15)
legend = [
    Line2D([], [], marker="o", ls="", mfc="white", mec="#8a8a8a", ms=7, label="Junction"),
    Line2D([], [], marker="o", ls="", color="#1f77e4", ms=8, label="Building (evacuated)"),
    Line2D([], [], marker="s", ls="", color="#00b894", mec="#1b1b1b", ms=11, label="Safe zone (open-air assembly point)"),
    Line2D([], [], marker="D", ls="", color="#f26b21", mec="#1b1b1b", ms=10, label="Gate"),
    Line2D([], [], color="#b0b0b0", lw=2, label="Walking path"),
    Line2D([], [], color="#2e7d32", lw=2.2, ls=(0, (1.2, 1.6)), label="Footpath added from OpenStreetMap (Dec 2026)"),
]
ax.legend(handles=legend, loc="upper left", fontsize=11, framealpha=0.95)
fig.text(0.01, 0.01, "Safe-zone capacity = estimated usable open area x 0.7 / 1.5 m2 per person (areas measured on "
         "satellite imagery, Dec 2026). Added footpaths and Faculty Club roads: OpenStreetMap contributors (ODbL).",
         fontsize=8.5, color="#555")
plt.tight_layout(rect=(0, 0.02, 1, 1))
plt.savefig(OUT)
print("saved", OUT)
