"""Clearance checks between traces and pads, independent of KiCad's DRC."""

from __future__ import annotations

from shapely.geometry import LineString, Point as P, Polygon
from shapely.ops import unary_union
from shapely.strtree import STRtree

from .pair import VIA_DIAMETER, VIA_DRILL, WIDTH

PAD_CLEAR = 0.11
PAIR_CLEAR = 0.198  # two dielectric heights, DG-10653 Table 10-6
VIA_PAD_DAM = 0.12


def layer_shape(trace, layer, width=WIDTH):
    parts = [LineString(p).buffer(width / 2) for lay, p in trace.runs if lay == layer and len(p) > 1]
    parts += [P(v).buffer(VIA_DIAMETER / 2) for v in trace.vias]
    return unary_union(parts)


class Checker:
    def __init__(self, pads):
        self.pads = [(Polygon(p["pts"]), p) for p in pads if len(p["pts"]) > 2]
        self.tree = {lay: [(g, p) for g, p in self.pads if p["layer"] == lay] for lay in ("F.Cu", "B.Cu")}
        self.index = {lay: STRtree([g for g, _ in v]) for lay, v in self.tree.items()}
        self.traces: dict[str, object] = {}

    def problems(self, net, shape, layer, skip_pairs=False):
        out = []
        for i in self.index[layer].query(shape.buffer(0.3)):
            g, p = self.tree[layer][i]
            if p["net"] != net and (d := g.distance(shape)) < PAD_CLEAR - 1e-4:
                out.append((round(d, 3), f"{p['ref']}.{p['num']} {p['net']}"))
        mate = net[:-1] + ("N" if net.endswith("P") else "P")
        for other, tr in self.traces.items():
            if other == net:
                continue
            need = PAD_CLEAR if other == mate else PAIR_CLEAR
            s = layer_shape(tr, layer)
            if not s.is_empty and (d := s.distance(shape)) < need - 1e-4:
                out.append((round(d, 3), other))
        return out

    def all_problems(self):
        out = []
        for net, tr in self.traces.items():
            for layer in ("F.Cu", "B.Cu"):
                s = layer_shape(tr, layer)
                if not s.is_empty:
                    out += [(net, layer, *q) for q in self.problems(net, s, layer)]
            for v in tr.vias:
                c = P(v).buffer(VIA_DIAMETER / 2)
                for g, p in self.pads:
                    if (d := g.distance(c)) < VIA_PAD_DAM - 1e-4:
                        out.append((net, "via", round(d, 3), f"{p['ref']}.{p['num']}"))
        return out
