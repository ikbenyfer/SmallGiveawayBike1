"""Maakt Game/nlbus_data.c: echte buslijnen met haltes in Heemskerk + Beverwijk (alleen haltes die in het
ingebouwde kaartpakket Resources/nl_hb.pak liggen).

Bron: OpenStreetMap (c) OpenStreetMap-bijdragers, ODbL. Overpass-query (eenmalig, bewaard in tools/cache/):
  rel["route"="bus"](52.455,4.59,52.535,4.73);  -> osm_bus_routes.json  (relaties)
  rel(...)->.r; node(r.r); out body;              -> osm_bus_nodes.json   (haltes met naam)

Gebruik: py tools/build_bus_lines.py
"""
import json
import math
import os
import struct
import unicodedata

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CACHE = os.path.join(ROOT, "tools", "cache")
PAK = os.path.join(ROOT, "Resources", "nl_hb.pak")
OUT = os.path.join(ROOT, "Game", "nlbus_data.c")


def wgs_to_rd(lat, lon):
    """Benadering WGS84 -> RD (Schreutelkamp & Strang van Hees), ~1 m nauwkeurig."""
    dp = 0.36 * (lat - 52.15517440)
    dl = 0.36 * (lon - 5.38720621)
    R = {(0, 1): 190094.945, (1, 1): -11832.228, (2, 1): -114.221, (0, 3): -32.391, (1, 0): -0.705,
         (3, 1): -2.340, (1, 3): -0.608, (0, 2): -0.008, (2, 3): 0.148}
    S = {(1, 0): 309056.544, (0, 2): 3638.893, (2, 0): 73.077, (1, 2): -157.984, (3, 0): 59.788,
         (0, 1): 0.433, (2, 2): -6.439, (1, 1): -0.032, (0, 4): 0.092, (1, 4): -0.054}
    x = 155000 + sum(v * dp ** p * dl ** q for (p, q), v in R.items())
    y = 463000 + sum(v * dp ** p * dl ** q for (p, q), v in S.items())
    return x, y


def pack_tiles():
    with open(PAK, "rb") as f:
        d = f.read()
    assert d[:4] == b"SGBP"
    ox, oy = struct.unpack_from("<dd", d, 8)
    ntx, nty, tile = struct.unpack_from("<iif", d, 24)
    have = set()
    base = 36
    tx0, ty0 = int(round(ox / tile)), int(round(oy / tile))
    for iy in range(nty):
        for ix in range(ntx):
            off = struct.unpack_from("<I", d, base + (iy * ntx + ix) * 12)[0]
            if off:
                have.add((tx0 + ix, ty0 + iy))
    return have, tile


def clean(s):
    s = unicodedata.normalize("NFKD", s)
    s = "".join(c for c in s if not unicodedata.combining(c))
    return s.replace("\\", "").replace('"', "'").encode("ascii", "replace").decode("ascii")


def main():
    have, tile = pack_tiles()
    routes = json.load(open(os.path.join(CACHE, "osm_bus_routes.json"), encoding="utf-8"))
    nodes = {e["id"]: e for e in json.load(open(os.path.join(CACHE, "osm_bus_nodes.json"), encoding="utf-8"))["elements"] if e["type"] == "node"}
    lines = []
    for e in routes["elements"]:
        if e["type"] != "relation":
            continue
        t = e.get("tags", {})
        ref = t.get("ref", "?")
        stops = [m["ref"] for m in e["members"] if m["type"] == "node" and m["role"].startswith("stop")]
        plats = [m["ref"] for m in e["members"] if m["type"] == "node" and m["role"].startswith("platform")]
        if len(plats) > len(stops):
            stops = plats
        pts = []
        for nid in stops:
            n = nodes.get(nid)
            if not n:
                continue
            x, y = wgs_to_rd(n["lat"], n["lon"])
            if (int(math.floor(x / tile)), int(math.floor(y / tile))) not in have:
                continue
            nm = n.get("tags", {}).get("name", "Halte")
            if pts and pts[-1][0] == nm:
                continue
            pts.append((nm, x, y))
        if len(pts) < 4:
            continue
        lines.append((ref, t.get("name", "Bus " + ref), t.get("operator", ""), pts))
    # per lijnnummer: de richting met de meeste haltes in de regio, en ook de andere richting als die er is
    lines.sort(key=lambda l: (int("".join(c for c in l[0] if c.isdigit()) or 0), l[0], -len(l[3])))
    out = []
    seen = {}
    for l in lines:
        k = l[0]
        if seen.get(k, 0) >= 2 or k.startswith("N"):
            continue
        seen[k] = seen.get(k, 0) + 1
        out.append(l)
    total = sum(len(l[3]) for l in out)
    with open(OUT, "w", encoding="ascii", newline="\n") as f:
        f.write("/* Gegenereerd door tools/build_bus_lines.py - niet met de hand aanpassen.\n")
        f.write(" * Buslijnen en haltes: (c) OpenStreetMap-bijdragers, ODbL (openstreetmap.org/copyright). */\n")
        f.write('#include "nlbus.h"\n\n')
        f.write("static const NLBusStop S[%d] = {\n" % total)
        for l in out:
            for nm, x, y in l[3]:
                f.write('    {"%s", %.1f, %.1f},\n' % (clean(nm)[:39], x, y))
        f.write("};\n\nconst NLBusLine NL_BUS_LINES[%d] = {\n" % len(out))
        k = 0
        for ref, name, op, pts in out:
            first, last = clean(pts[0][0]), clean(pts[-1][0])
            f.write('    {"%s", "%s", "%s", %d, S + %d},\n' % (clean(ref), (first + " - " + last)[:63], clean(op)[:23], len(pts), k))
            k += len(pts)
        f.write("};\nconst int NL_BUS_NLINES = %d;\n" % len(out))
    for ref, name, op, pts in out:
        print("lijn %-4s %2d haltes: %s -> %s" % (ref, len(pts), pts[0][0], pts[-1][0]))
    print("->", OUT)


main()
