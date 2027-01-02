"""Bridge between the plan and the native slow-net router: writes its input, reads its paths back."""

from __future__ import annotations

import json
import math
import subprocess

from shapely.geometry import LineString, Point as P, Polygon, box

from .pair import VIA_DIAMETER

LAYERS = {"F.Cu": 0, "In2.Cu": 1, "B.Cu": 2}
NAMES = ["F.Cu", "In2.Cu", "B.Cu"]
GRID, X0, Y0, W, H = 0.05, -3.0, -2.0, 78.0, 42.2
CLEAR, VIA, DRILL = 0.108, 0.38, 0.20
POWER_CLEAR = 0.1105  # the Power class (GND included) asks for 0.11
SIGNAL, POWER = 0.115, 0.25
CSI_CLEAR = 0.20
HOLE_CLEAR = 0.17  # unplated holes: 0.16 to copper, 0.25 to other holes
CSI, OTHER = -3, -5  # owners the slow nets must avoid
POUR_COST = {"SW": 40, "BUCK": 30, "F.Cu": 14, "In2.Cu": 10, "B.Cu": 10}  # a track through a pour cuts it
IN2_COST = 1.15  # slow nets on In2 cut the ground plane, so they pay for it


def is_power(net: str) -> bool:
    """Nets in KiCad's Power class, which has the larger clearance."""
    return net in ("GND", "AVDD_2V8") or net.startswith(("+", "3V3")) or net.endswith("3V3_BUCK")


def is_wide(net: str) -> bool:
    """GND links are short hops to a via and AVDD_2V8 only feeds the optional J9: both stay narrow."""
    return is_power(net) and net not in ("GND", "AVDD_2V8")


def width_of(net: str) -> float:
    return POWER if is_wide(net) else 0.108 if is_power(net) else SIGNAL  # 0.108 leaves room for the Power clearance


def merge_close_vias(tracks: list, vias: list) -> list:
    """Same-net vias whose drills would sit too close become one via plus a short bridge.

    The bridge never goes on In2, where it could cut the ground under a CSI pair: the via that has the In2 track stays.
    """
    kept: list = []
    merged = []

    def layers(net, at):
        return {lay for n, lay, _, pts in tracks if n == net and at in (pts[0], pts[-1])}

    for net, at in vias:
        near = next((v for v in kept if v[0] == net and math.dist(v[1], at) < DRILL + 0.25), None)
        if near is None:
            kept.append([net, at])
            continue
        if near[1] == at:
            continue
        gone = at
        if "In2.Cu" in layers(net, at):
            gone, near[1] = near[1], at
        for lay in sorted(layers(net, gone)):
            direct = [t for t in tracks if t[0] == net and t[1] == lay and {t[3][0], t[3][-1]} == {gone, near[1]}]
            if direct:
                tracks.remove(direct[0])  # it only joined the two vias
            else:
                tracks.append([net, lay, width_of(net), [gone, near[1]]])
        merged.append(near)
    # a merged signal via may have lost its second layer; a GND via always reaches the In1 plane
    return [v for v in kept if v[0] == "GND" or not any(v is m for m in merged) or len(layers(*v)) > 1]


def split_tees(tracks: list) -> list:
    """Give a track a vertex wherever another one of its net ends on it, so KiCad sees the joint."""
    for net, lay, _, pts in tracks:
        ends = [e for n, la, _, q in tracks if n == net and la == lay and q is not pts for e in (q[0], q[-1])]
        for e in ends:
            for k in range(len(pts) - 1):
                if e not in (pts[k], pts[k + 1]) and LineString(pts[k:k + 2]).distance(P(e)) < 1e-6:
                    pts.insert(k + 1, e)
                    break
    return tracks


def prune(tracks: list, vias: list, plan: dict, pads: list[dict]) -> list:
    """Drop stubs under 0.5 mm whose end touches nothing of their own net."""
    while True:
        drop = None
        for i, (net, lay, _, pts) in enumerate(tracks):
            if LineString(pts).length > 0.5:
                continue
            solid = [Polygon(p["pts"]) for p in pads if p["net"] == net and len(p["pts"]) > 2 and (p["layer"] == lay or p["drill"])]
            solid += [P(v).buffer(VIA / 2) for n, v in vias if n == net]
            solid += [P(v).buffer(VIA_DIAMETER / 2) for n, v in plan["vias"] if n == net]
            solid += [LineString(q) for j, (n, la, _, q) in enumerate(tracks) if j != i and n == net and la == lay]
            solid += [LineString([a, b]) for n, la, a, b in plan["stubs"] if n == net and la == lay]
            if any(all(g.distance(P(e)) > 0.005 for g in solid) for e in (pts[0], pts[-1])):
                drop = i
                break
        if drop is None:
            return split_tees(tracks)
        tracks.pop(drop)


def write_input(src: dict, plan: dict, path: str) -> list[str]:
    nets: dict[str, int] = {}
    for p in src["pads"]:
        nets[p["net"]] = nets.get(p["net"], 0) + 1
    names = sorted(n for n, k in nets.items() if k > 1 and n and not n.startswith(("CSI", "unconnected")))
    idx = {n: i for i, n in enumerate(names)}

    def owner(net):
        return CSI if net.startswith("CSI") else idx.get(net, OTHER)

    def clear(net):
        return CSI_CLEAR if net.startswith("CSI") else POWER_CLEAR if is_power(net) else CLEAR

    rows = []

    def add(kind, layer, net, c1, c2, pts):
        pts = list(pts)
        rows.append(f"{kind} {layer} {net} {c1} {c2} {len(pts)} " + " ".join(f"{x:.4f} {y:.4f}" for x, y in pts))

    def ring(shape):
        return list(shape.exterior.coords)[:-1]

    for p in src["pads"]:
        layers = [-1] if p["drill"] else [LAYERS[p["layer"]]]
        if p["drill"] and p["layer"] == "B.Cu":
            continue
        pts = p["pts"] if len(p["pts"]) > 2 else ring(P(p["pos"]).buffer(p["drill"] / 2 + 0.06))
        for lay in layers:
            o = owner(p["net"])
            c = max(clear(p["net"]), HOLE_CLEAR) if p["drill"] and not p["net"] else clear(p["net"]) + (0.014 if p["drill"] or max(x for x, _ in pts) - min(x for x, _ in pts) > 3 else 0)
            add("C", lay, o, c, c if p["drill"] else min(c, POWER_CLEAR), pts)
        add("D", -1, 0, 0.125, 0, pts)
    for t in plan["traces"].values():
        for lay, pts in t["runs"]:
            add("C", LAYERS[lay], CSI, CSI_CLEAR, CSI_CLEAR, ring(LineString(pts).buffer(0.065)))
        for v in t["vias"]:
            add("C", -1, CSI, CSI_CLEAR, CSI_CLEAR, ring(P(v).buffer(0.2)))
    for net, at in plan["vias"]:
        add("C", -1, owner(net), clear(net), 0.13, ring(P(at).buffer(0.2)))
    for net, lay, a, b in plan["stubs"]:
        add("C", LAYERS[lay], owner(net), clear(net), clear(net), ring(LineString([a, b]).buffer(0.1)))
    add("P", 1, -1, IN2_COST, -1, ring(box(X0, Y0, X0 + W, Y0 + H)))
    for z in plan["zones"]:
        cost = POUR_COST["SW" if z["net"].endswith("-SW)") else "BUCK" if z["net"].endswith("BUCK") else z["layer"]]
        add("P", LAYERS[z["layer"]], owner(z["net"]), cost, -1, z["outer"])
    for k in plan["keep"]:
        body = Polygon(k["outer"], k["holes"])
        cut = body if not k["holes"] else None
        if cut is None:  # the native router takes simple rings: slice holed areas into columns
            x0, y0, x1, y1 = body.bounds
            n = int((x1 - x0) / 1.0) + 1
            for i in range(n):
                part = body.intersection(box(x0 + i, y0, x0 + i + 1, y1))
                for g in getattr(part, "geoms", [part]):
                    if g.geom_type == "Polygon" and g.area > 0:
                        assert not g.interiors, "corridor slice still has a hole"
                        add("K", 1, 0, 0.03, 0, ring(g))
        else:
            add("K", 1, 0, 0.03, 0, ring(cut))
    for a in src["no_via"]:
        add("V", -1, 0, 0, 0, a)
    outside = box(X0 - 1, Y0 - 1, X0 + W + 1, Y0 + H + 1).difference(Polygon(src["outline"]))
    x = X0 - 1
    while x < X0 + W + 1:
        part = outside.intersection(box(x, Y0 - 1, x + 2, Y0 + H + 1))
        for g in getattr(part, "geoms", [part]):
            if g.geom_type == "Polygon" and g.area > 0:
                add("K", -1, 0, 0.27, 0, ring(g))
                add("V", -1, 0, 0, 0, ring(g.buffer(0.27, join_style=2)))
        x += 2
    with open(path, "w") as f:
        f.write(f"{GRID} {X0} {Y0} {W} {H} {CLEAR} {VIA / 2} {len(names)}\n")
        for n in names:
            f.write(f"{n.replace(' ', '~')} {int(is_wide(n))} {(POWER + 0.008 if is_wide(n) else SIGNAL) / 2}\n")
        f.write(f"{len(rows)}\n" + "\n".join(rows) + "\n")
    return names


def read_paths(path: str, names: list[str]) -> tuple[list, list, list[str]]:
    tracks, vias, notes = [], [], []
    for line in open(path):
        if line.startswith("#"):
            notes.append(line.strip())
            continue
        head, *cells = line.split()
        net = names[int(head)] if int(head) < len(names) else "GND"  # extra jobs are single ground links
        pts = [(int(a), round(float(b), 3), round(float(c), 3)) for a, b, c in (q.split(",") for q in cells)]
        width = width_of(net)
        run = [pts[0]]
        for prev, cur in zip(pts, pts[1:] + [None]):
            if cur and cur[0] == prev[0]:
                if len(run) > 1 and _straight(run[-2], run[-1], cur):
                    run[-1] = cur
                else:
                    run.append(cur)
                continue
            if len(run) > 1:
                tracks.append([net, NAMES[run[0][0]], width, [q[1:] for q in run]])
            if cur:
                vias.append([net, cur[1:]])
                run = [cur]
    vias = merge_close_vias(tracks, vias)
    return tracks, vias, notes


def _straight(a, b, c):
    return abs((b[1] - a[1]) * (c[2] - b[2]) - (b[2] - a[2]) * (c[1] - b[1])) < 1e-9


def main(src: str, plan_path: str, binary: str, rounds: int = 200, seconds: int = 300, greed: float = 1.3, threads: int = 5, previous: str | None = None) -> None:
    source, plan = json.load(open(src)), json.load(open(plan_path))
    names = write_input(source, plan, plan_path + ".slow.in")
    subprocess.run([binary, plan_path + ".slow.in", plan_path + ".slow.out", str(rounds), str(seconds), str(greed), str(int(threads)), *([previous] if previous else [])], check=True)
    tracks, vias, notes = read_paths(plan_path + ".slow.out", names)
    tracks = prune(tracks, vias, plan, source["pads"])
    plan["slow"] = dict(tracks=tracks, vias=vias, notes=notes)
    json.dump(plan, open(plan_path, "w"))
    print(f"{len(names)} nets, {len(tracks)} runs, {len(vias)} vias", *notes, sep="\n")
