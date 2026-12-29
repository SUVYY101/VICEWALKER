"""Experimental ViceWalker interior excerpt -> vi-interiors JSON. No game access."""
import argparse
import json
import math
from pathlib import Path

EPS = 1e-5
IDENTITY = [1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0]


def translation_only(m):
    if len(m) != 12 or not all(isinstance(x, (int, float)) and math.isfinite(x) for x in m):
        raise ValueError("invalid matrix")
    if any(abs(m[i] - IDENTITY[i]) > EPS for i in range(12) if i not in (3, 7, 11)):
        raise ValueError("rotated/scaled interior or room requires a separate conversion")
    return [m[i] for i in (3, 7, 11)]


def bounds(center, half):
    if len(half) != 3 or any(not math.isfinite(h) or h <= 0 for h in half):
        raise ValueError("invalid room half extents")
    return {"low": [a-b for a,b in zip(center, half)],
            "high": [a+b for a,b in zip(center, half)]}


def convert(project, interior_id, placement):
    matches = [i for i in project["interiors"] if i["id"] == interior_id]
    if len(matches) != 1:
        raise ValueError("interior ID must be unique")
    interior = matches[0]
    origin = translation_only(interior["world"])
    # Coordinates in the reference are written around origin with heading zero.
    if placement["heading"] != 0:
        raise ValueError("nonzero heading is not supported by this experiment")
    rooms, ids, centers = [], {}, []
    warnings = []
    for r in interior["rooms"]:
        if r["id"] in ids:
            raise ValueError("duplicate room ID")
        ids[r["id"]] = len(rooms)
        local = translation_only(r["local"])
        center = [a+b for a,b in zip(origin, local)]
        centers.append(center)
        rooms.append(bounds(center, r["half"]))
        if r.get("lightIntensity", 0):
            warnings.append("room lighting has no direct mapping: " + r["id"])
    openings = list(placement["openings"])
    for p in interior["portals"]:
        if p["front"] not in ids or p["back"] not in ids or p["front"] == p["back"]:
            raise ValueError("invalid portal room links")
        points = p["vertices"]
        if len(points) != 4 or any(len(q) != 3 or not all(map(math.isfinite, q)) for q in points):
            raise ValueError("invalid portal vertices")
        v = [[a+b for a,b in zip(origin, point)] for point in points]
        lo = [min(q[k] for q in v) for k in range(3)]
        hi = [max(q[k] for q in v) for k in range(3)]
        flat = [k for k in range(2) if hi[k]-lo[k] < EPS]
        if len(flat) != 1:
            raise ValueError("portal must be vertical and axis aligned")
        axis = flat[0]
        tangent = 1-axis
        if hi[tangent]-lo[tangent] < EPS or hi[2]-lo[2] < EPS:
            raise ValueError("degenerate portal")
        corners = {(round(q[tangent], 5), round(q[2], 5)) for q in v}
        expected = {(round(t, 5), round(z, 5)) for t in (lo[tangent], hi[tangent]) for z in (lo[2], hi[2])}
        if corners != expected:
            raise ValueError("portal must be rectangular")
        front, back = ids[p["front"]], ids[p["back"]]
        c = centers[front][axis]
        if (centers[front][axis] - lo[axis]) * (centers[back][axis] - lo[axis]) >= 0:
            raise ValueError("linked rooms must be on opposite sides of the portal")
        side = (("east" if lo[axis] > c else "west") if axis == 0 else
                ("north" if lo[axis] > c else "south"))
        for room in (rooms[front], rooms[back]):
            boundary = min(abs(lo[axis]-room[k][axis]) for k in ("low", "high"))
            if boundary > EPS or any(lo[k] < room["low"][k]-EPS or hi[k] > room["high"][k]+EPS
                                     for k in (tangent, 2)):
                raise ValueError("portal does not lie on both room boundaries")
        openings.append({"room": front, "to": back, "side": side, "low": lo, "high": hi})
    items = []
    archetypes = {a["id"]: a for a in project.get("archetypes", [])}
    for item in project.get("items", []):
        if item.get("interior") != interior_id or item.get("removed") or item.get("hidden"):
            continue
        if item.get("entitySet"):
            raise ValueError("entity sets cannot be represented; refusing to flatten")
        if item.get("parent", -1) != -1:
            raise ValueError("entity hierarchy cannot be represented")
        if item.get("collision"):
            warnings.append("entity collision association not exported: " + item["collision"])
        a = archetypes.get(item.get("archetype"))
        if not a or not a.get("model"):
            raise ValueError("missing explicit archetype model")
        # Restrict experiment to translation-only items; no scale loss.
        pos = translation_only(item["matrix"])
        items.append({"model": a["model"], "position": pos, "rotation": [0,0,0,1]})
    items.extend(placement["doorItems"])
    if interior.get("sets"):
        warnings.append("entity set definitions have no direct mapping")
    if any(c.get("interior") == interior_id for c in project.get("collisions", [])):
        warnings.append("collision geometry and associations have no direct mapping")
    result = {"name": interior["name"], "author": placement["author"],
              "description": placement["description"], "outside": placement["outside"],
              "origin": origin, "heading": 0, "rooms": rooms, "openings": openings, "items": items}
    return result, warnings


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("project", type=Path)
    parser.add_argument("placement", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    result, warnings = convert(json.loads(args.project.read_text(encoding="utf-8")),
                               "two_rooms", json.loads(args.placement.read_text(encoding="utf-8")))
    # Exclusive creation prevents accidental overwrite of an existing file.
    with args.output.open("x", encoding="utf-8") as f:
        json.dump(result, f, indent=2, allow_nan=False)
        f.write("\n")
    for warning in warnings:
        print("WARNING:", warning)
