#!/usr/bin/python3
"""Build an A/B page of the differential pairs on two revisions of a board (needs KiCad's pcbnew).

  /usr/bin/python3 build.py A.kicad_pcb A_pairs.json B.kicad_pcb B_pairs.json out.html

The JSON files come from audit_diff_pairs.py --json-out (pcb-design-audit skill).
"""
import json
import math
import sys
from pathlib import Path

import pcbnew

MM = 1e6
LAYERS = {"F.Cu": "F", "In1.Cu": "I1", "In2.Cu": "I", "B.Cu": "B"}


def r(v):
    return round(v / MM, 2)


def board_data(pcb, audit):
    board = pcbnew.LoadBoard(pcb)
    stats = {p["pair"]: p for p in json.load(open(audit))["pairs"]}
    pairs = {}
    for name, s in stats.items():
        pairs[name] = dict(stats=s, **{k: dict(d={}, vias=[], mm=0.0) for k in "PN"})
    for t in board.GetTracks():
        short = t.GetNetname().split("/")[-1]
        if short[:-2] not in pairs or short[-2:] not in ("_P", "_N"):
            continue
        line = pairs[short[:-2]][short[-1]]
        if isinstance(t, pcbnew.PCB_VIA):
            line["vias"].append([r(t.GetPosition().x), r(t.GetPosition().y)])
            continue
        a, b = t.GetStart(), t.GetEnd()
        lay = LAYERS[board.GetLayerName(t.GetLayer())]
        line["d"][lay] = line["d"].get(lay, "") + f"M{r(a.x)} {r(a.y)}L{r(b.x)} {r(b.y)}"
        line["mm"] += math.hypot(a.x - b.x, a.y - b.y) / MM
    pads, refs = dict(F="", B=""), []
    for fp in board.GetFootprints():
        for p in fp.Pads():
            box = p.GetBoundingBox()
            side = "B" if p.IsOnLayer(pcbnew.B_Cu) and not p.IsOnLayer(pcbnew.F_Cu) else "F"
            pads[side] += f"M{r(box.GetX())} {r(box.GetY())}h{r(box.GetWidth())}v{r(box.GetHeight())}h{-r(box.GetWidth())}z"
        if fp.GetReference() in ("J1", "J2", "J3", "J4", "J5"):
            c = fp.GetBoundingBox(False).GetCenter()
            refs.append([fp.GetReference(), r(c.x), r(c.y)])
    outline = pcbnew.SHAPE_POLY_SET()
    board.GetBoardPolygonOutlines(outline, False)
    o = outline.Outline(0)
    edge = "M" + "L".join(f"{r(o.CPoint(i).x)} {r(o.CPoint(i).y)}" for i in range(o.PointCount())) + "z"
    for p in pairs.values():
        for k in "PN":
            p[k]["mm"] = round(p[k]["mm"], 1)
    return dict(pairs=pairs, pads=pads, refs=refs, edge=edge)


def main():
    a, aj, b, bj, out = sys.argv[1:6]
    data = json.dumps(dict(A=board_data(a, aj), B=board_data(b, bj)), separators=(",", ":"))
    page = (Path(__file__).parent / "template.html").read_text()
    Path(out).write_text(page.replace("/*DATA*/null", data))


if __name__ == "__main__":
    main()
