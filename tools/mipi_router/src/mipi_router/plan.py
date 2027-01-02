"""Turn routes, stitching and pours into a plain JSON plan. Needs shapely, not KiCad."""

from __future__ import annotations

import json
import math

from shapely.geometry import LineString, MultiPolygon, Point as P, Polygon
from shapely.ops import unary_union
from shapely.prepared import prep

from . import power
from .check import VIA_PAD_DAM, Checker, layer_shape
from .pair import VIA_DIAMETER, VIA_MM, WIDTH, build, match
from .routes import routes

PS_PER_MM = 5.63
CLOCKS = {"CSI0": "CSI0_CLK", "CSI1": "CSI0_CLK", "CSI2": "CSI2_CLK", "CSI3": "CSI2_CLK",
          "CSI4": "CSI4_CLK", "CSI5": "CSI4_CLK", "CSI6": "CSI6_CLK", "CSI7": "CSI6_CLK"}

RING = sorted((math.hypot(i, j) * 0.05, i * 0.05, j * 0.05) for i in range(-40, 41) for j in range(-40, 41))


class Planner:
    def __init__(self, pads, outline, no_via):
        self.pads = pads
        self.check = Checker(pads)
        self.outline = Polygon(outline).buffer(-0.35 - VIA_DIAMETER / 2)
        self.no_via = [Polygon(a).buffer(VIA_DIAMETER / 2) for a in no_via]
        self.blocked: dict[str, object] = {}
        self.stubs: list[tuple[str, str, tuple, tuple]] = []
        self.vias: list[tuple[str, tuple[float, float]]] = []
        self.specs = routes()
        for s in self.specs:
            self.check.traces[s.name + "_P"], self.check.traces[s.name + "_N"] = build(s)
        for s in self.specs:
            match(*self.pair(s.name), self._clear)
        self.copper = {lay: unary_union([layer_shape(t, lay) for t in self.check.traces.values()]) for lay in ("F.Cu", "B.Cu")}
        self.holes = [(Polygon(p["pts"]) if len(p["pts"]) > 2 else P(p["pos"]).buffer(p["drill"] / 2), p) for p in pads]

    def pair(self, name):
        return self.check.traces[name + "_P"], self.check.traces[name + "_N"]

    def _clear(self, layer, pts, trace):
        net = next(k for k, v in self.check.traces.items() if v is trace)
        return not self.check.problems(net, LineString(pts).buffer(WIDTH / 2), layer)

    def _blocked(self, net):
        """Prepared region where a via centre of this net may not go (static copper only)."""
        if net not in self.blocked:
            r = VIA_DIAMETER / 2
            parts = [s.buffer(r + 0.2) for s in self.copper.values()] + self.no_via
            parts += [g.buffer(r + (VIA_PAD_DAM + 0.01 * p["ref"].startswith("TP") if p["net"] == net else 0.17)) for g, p in self.holes]
            self.blocked[net] = prep(unary_union(parts))
        return self.blocked[net]

    def legal_via(self, net, at):
        c = P(at)
        if not self.outline.contains(c) or self._blocked(net).intersects(c):
            return False
        return not any(math.dist(at, q) < VIA_DIAMETER + (0.15 if n == net else 0.2) for n, q in self.vias)

    def near(self, net, at, reach):
        """Closest legal via position to a point, or None."""
        for d, i, j in RING:
            if d > reach:
                return None
            q = (round(at[0] + i, 3), round(at[1] + j, 3))
            if self.legal_via(net, q):
                return d, q
        return None

    def stitch(self):
        """GND vias beside every CSI transition, then beside connector and ESD ground pads."""
        report = {}
        for s in self.specs:
            vp, vn = (t.vias[0] for t in self.pair(s.name))
            worst = 0.0
            for v in (vp, vn):
                hit = self.near("GND", v, 2.0)
                if hit and hit[0] > 0.6:
                    self.vias.append(("GND", hit[1]))
                worst = max(worst, min(math.dist(v, q) for n, q in self.vias if n == "GND"))
            report[s.name] = round(worst, 2)
        first = {"J1", "J2", "J3", "J4", "J5", *(f"D{i}" for i in range(1, 13))}
        for p in sorted(self.pads, key=lambda p: p["ref"] not in first):
            if p["net"] != "GND" or p["drill"]:
                continue
            reach = 0.5 if p["ref"] not in first else 0.8
            if any(n == "GND" and Polygon(p["pts"]).distance(P(q)) < reach for n, q in self.vias):
                continue
            hit = self.near("GND", p["pos"], 1.9)
            if hit:
                self.vias.append(("GND", hit[1]))
                self._stub(p, hit[1])
        return report

    def _stub(self, pad, via):
        line = LineString([pad["pos"], via]).buffer(0.1)
        near = [g for g, p in self.check.tree[pad["layer"]] if p["net"] != "GND"]
        if self.copper[pad["layer"]].distance(line) > 0.2 and all(g.distance(line) > 0.12 for g in near):
            if all(n == "GND" or P(q).distance(line) > 0.32 for n, q in self.vias):
                self.stubs.append(("GND", pad["layer"], pad["pos"], via))

    def fields(self):
        short = []
        for net, outline, count in power.VIA_FIELDS:
            (x0, y0), _, (x1, y1), _ = outline
            got = 0
            y = y0
            while y <= y1 and got < count:
                x = x0
                while x <= x1 and got < count:
                    if self.legal_via(net, (round(x, 3), round(y, 3))):
                        if (round(x, 3), round(y, 3)) not in power.SKIP_VIAS:
                            self.vias.append((net, (round(x, 3), round(y, 3))))
                        got += 1
                        x += 0.5
                    x += 0.1
                y += 0.1
            if got < count:
                short.append((net, outline[0], got, count))
        return short

    def corridor(self, margin=0.45):
        """Area on In2 that must stay solid GND: under every B.Cu pair."""
        runs = [LineString(p) for t in self.check.traces.values() for lay, p in t.runs if lay == "B.Cu"]
        return unary_union([r.buffer(margin) for r in runs]).buffer(0.25).buffer(-0.25).simplify(0.02)

    def delays(self):
        ln = {s.name: sum(t.length(VIA_MM) for t in self.pair(s.name)) / 2 for s in self.specs}
        return {n: dict(length_mm=round(v, 2), pn_skew_ps=round(abs(self.pair(n)[0].length() - self.pair(n)[1].length()) * PS_PER_MM, 2),
                        clock_skew_ps=round((v - ln[CLOCKS[n[:4]]]) * PS_PER_MM, 1)) for n, v in ln.items()}


def rings(shape):
    """Polygons without holes: KiCad zone outlines, split where a hole would appear."""
    polys = shape.geoms if isinstance(shape, MultiPolygon) else [shape]
    return [dict(outer=list(p.exterior.coords)[:-1], holes=[list(h.coords)[:-1] for h in p.interiors]) for p in polys if p.area > 0.5]


def make(board_json: dict) -> dict:
    pl = Planner(board_json["pads"], board_json["outline"], board_json["no_via"])
    problems = pl.check.all_problems()
    short = pl.fields()
    gnd = pl.stitch()
    keep = pl.corridor()
    zones = [dict(net=n, layer=lay, outer=o, holes=[]) for n, lay, o in power.POURS]
    for net, parts in power.IN2:
        area = unary_union([Polygon(p) for p in parts]).difference(keep.buffer(0.05)).buffer(-0.3).buffer(0.3)
        zones += [dict(net=net, layer="In2.Cu", **r) for r in rings(area)
                  if any(n == net and Polygon(r["outer"], r["holes"]).contains(P(q)) for n, q in pl.vias)]
    traces = {n: dict(runs=t.runs, vias=t.vias) for n, t in pl.check.traces.items()}
    return dict(traces=traces, vias=pl.vias, stubs=pl.stubs, zones=zones, keep=rings(keep),
                report=dict(problems=problems, short_fields=short, gnd_via_mm=gnd, pairs=pl.delays()))


def main(src: str, dst: str) -> None:
    plan = make(json.load(open(src)))
    json.dump(plan, open(dst, "w"))
    print(json.dumps(plan["report"], indent=1))
