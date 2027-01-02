"""KiCad I/O. Runs under the system Python that ships pcbnew."""

from __future__ import annotations

import pcbnew

from .geometry import Trace
from .pair import VIA_DIAMETER, VIA_DRILL, WIDTH

MM = 1_000_000


def to_iu(p):
    return pcbnew.VECTOR2I(round(p[0] * MM), round(p[1] * MM))


def place(board, moves) -> None:
    for ref, (x, y, rot) in moves.items():
        fp = board.FindFootprintByReference(ref)
        if rot is not None:
            fp.SetOrientationDegrees(rot)
        fp.SetPosition(to_iu((x, y)))


def pads(board) -> list[dict]:
    """Every pad as a dict with net, layers, outline points and drill, in mm."""
    out = []
    for fp in board.GetFootprints():
        for pad in fp.Pads():
            for layer in ("F.Cu", "B.Cu"):
                lid = board.GetLayerID(layer)
                if not pad.IsOnLayer(lid):
                    continue
                poly = pad.GetEffectivePolygon(lid).Outline(0)
                pts = [(poly.CPoint(i).x / MM, poly.CPoint(i).y / MM) for i in range(poly.PointCount())]
                pos = pad.GetPosition()
                out.append(dict(ref=fp.GetReference(), num=pad.GetNumber(), net=pad.GetNetname(), layer=layer,
                                pos=(pos.x / MM, pos.y / MM), pts=pts, drill=pad.GetDrillSizeX() / MM))
    return out


def tidy_silk(board) -> list[str]:
    """Move top-side labels that touch pads or other silkscreen to the nearest clear spot."""
    from .placement import LABELS

    silk = pcbnew.F_SilkS
    texts = [d for d in board.GetDrawings() if d.GetClass() == "PCB_TEXT" and d.GetLayer() == silk]
    texts += [f.Reference() for f in board.GetFootprints() if f.Reference().IsVisible() and f.Reference().GetLayer() == silk]
    fixed = [p.GetBoundingBox() for f in board.GetFootprints() for p in f.Pads() if p.IsOnLayer(pcbnew.F_Cu)]
    fixed += [g.GetBoundingBox() for f in board.GetFootprints() for g in f.GraphicalItems()
              if g.GetLayer() == silk and g.GetClass() == "PCB_SHAPE" and g.GetShape() != pcbnew.SHAPE_T_CIRCLE]
    edge = board.GetBoardEdgesBoundingBox()
    gap = round(0.16 * MM)

    def free(box, me):
        b = pcbnew.BOX2I(box.GetPosition(), box.GetSize())
        b.Inflate(gap)
        return edge.Contains(b) and not any(b.Intersects(o) for o in fixed) and not any(
            b.Intersects(t.GetBoundingBox()) for t in texts if t is not me)

    moved = []
    steps = sorted(((i * i + j * j), i, j) for i in range(-50, 51) for j in range(-50, 51))
    for t in texts:
        if t.GetText() in LABELS:
            at, angle, size = LABELS[t.GetText()]
            t.SetPosition(to_iu(at))
            t.SetTextAngleDegrees(angle)
            t.SetTextSize(to_iu((size, size)))
    for t in texts:
        if t.GetText() in LABELS:
            continue
        home = t.GetPosition()
        for _, i, j in steps:
            t.SetPosition(pcbnew.VECTOR2I(home.x + i * 100000, home.y + j * 100000))
            if free(t.GetBoundingBox(), t):
                if i or j:
                    moved.append(f"{t.GetShownText(True)} {i / 10:+.1f},{j / 10:+.1f}")
                break
        else:
            t.SetPosition(home)
            moved.append(f"{t.GetShownText(True)} has no clear spot")
    return moved


def clear_copper(board) -> None:
    """Remove all tracks, vias and filled zones, keeping rule areas."""
    for t in list(board.GetTracks()):
        board.Delete(t)
    for z in list(board.Zones()):
        if not z.GetIsRuleArea():
            board.Delete(z)


def add_trace(board, net: str, trace: Trace, width: float = WIDTH, locked: bool = True) -> None:
    code = board.FindNet(net).GetNetCode()
    for layer, pts in trace.runs:
        for a, b in zip(pts, pts[1:]):
            t = pcbnew.PCB_TRACK(board)
            t.SetStart(to_iu(a)); t.SetEnd(to_iu(b)); t.SetWidth(round(width * MM))
            t.SetLayer(board.GetLayerID(layer)); t.SetNetCode(code); t.SetLocked(locked)
            board.Add(t)
    for v in trace.vias:
        add_via(board, net, v, VIA_DIAMETER, VIA_DRILL, locked)


def add_via(board, net: str, at, diameter: float, drill: float, locked: bool = True) -> None:
    v = pcbnew.PCB_VIA(board)
    v.SetPosition(to_iu(at)); v.SetWidth(round(diameter * MM)); v.SetDrill(round(drill * MM))
    v.SetNetCode(board.FindNet(net).GetNetCode()); v.SetLocked(locked)
    board.Add(v)


def area_shift(zone):
    from .placement import NO_VIA_CENTRE

    if zone.GetZoneName() not in NO_VIA_CENTRE:
        return pcbnew.VECTOR2I(0, 0)
    return to_iu(NO_VIA_CENTRE[zone.GetZoneName()]) - zone.GetBoundingBox().GetCenter()


def extract(pcb: str, out: str) -> None:
    """Place components in memory and write pads, outline and no-via areas for the planner."""
    import json

    from .placement import MOVES

    board = pcbnew.LoadBoard(pcb)
    place(board, MOVES)
    poly = pcbnew.SHAPE_POLY_SET()
    board.GetBoardPolygonOutlines(poly, True)
    ring = poly.Outline(0)
    outline = [(ring.CPoint(i).x / MM, ring.CPoint(i).y / MM) for i in range(ring.PointCount())]
    areas = []
    for z in board.Zones():
        if z.GetIsRuleArea() and z.GetDoNotAllowVias():
            d = area_shift(z)
            dx, dy = d.x / MM, d.y / MM
            o = z.Outline().Outline(0)
            areas.append([(o.CPoint(i).x / MM + dx, o.CPoint(i).y / MM + dy) for i in range(o.PointCount())])
    json.dump(dict(pads=pads(board), outline=outline, no_via=areas), open(out, "w"))


def add_zone(board, net, layer, outer, holes, priority, clearance=0.2, solid=False, keepout=None):
    z = pcbnew.ZONE(board)
    z.SetLayer(board.GetLayerID(layer))
    o = z.Outline()
    o.NewOutline()
    for x, y in outer:
        o.Append(round(x * MM), round(y * MM))
    for h in holes:
        i = o.NewHole()
        for x, y in h:
            o.Append(round(x * MM), round(y * MM), -1, i)
    if keepout:
        z.SetIsRuleArea(True)
        z.SetZoneName(keepout)
        z.SetDoNotAllowTracks(True)
        z.SetDoNotAllowVias(False); z.SetDoNotAllowPads(False)
        z.SetDoNotAllowFootprints(False); z.SetDoNotAllowZoneFills(False)
    else:
        z.SetNetCode(board.FindNet(net).GetNetCode())
        z.SetAssignedPriority(priority)
        z.SetLocalClearance(round(clearance * MM))
        z.SetMinThickness(round(0.15 * MM))
        z.SetThermalReliefGap(round(0.15 * MM)); z.SetThermalReliefSpokeWidth(round(0.2 * MM))
        z.SetPadConnection(pcbnew.ZONE_CONNECTION_FULL if solid else pcbnew.ZONE_CONNECTION_THERMAL)
        z.SetIslandRemovalMode(pcbnew.ISLAND_REMOVAL_MODE_ALWAYS)
    board.Add(z)
    return z


def apply(pcb: str, plan_path: str) -> None:
    """Rip up, place, and lay down the planned copper. Overwrites the board file."""
    import json

    from .placement import FIELDS, MOVES, NO_VIA_CENTRE
    from .power import BUCK_GND_VIAS, SOLID_GND

    plan = json.load(open(plan_path))
    board = pcbnew.LoadBoard(pcb)
    clear_copper(board)
    place(board, MOVES)
    for z in list(board.Zones()):
        if z.GetZoneName() == "CSI_REF_IN2":
            board.Delete(z)
        elif z.GetZoneName() in NO_VIA_CENTRE:
            z.Move(area_shift(z))
    for net, t in plan["traces"].items():
        add_trace(board, net, Trace([(lay, pts) for lay, pts in t["runs"]], t["vias"]))
    for net, at in plan["vias"]:
        add_via(board, net, at, VIA_DIAMETER, VIA_DRILL)
    for net, layer, a, b in plan["stubs"]:
        add_trace(board, net, Trace([(layer, [a, b])]), width=0.2)
    slow = plan.get("slow", dict(tracks=[], vias=[]))
    for net, layer, width, pts in slow["tracks"]:
        add_trace(board, net, Trace([(layer, pts)]), width=width, locked=False)
    for net, at in slow["vias"]:
        add_via(board, net, at, 0.38, 0.20, locked=False)
    for at in BUCK_GND_VIAS:
        add_via(board, "GND", at, 0.38, 0.20, locked=False)
    for ref in ("J1", "J2", "J3", "J4", "J5", *SOLID_GND):  # fine-pitch joints and the buck: solid ground, no spokes
        for pad in board.FindFootprintByReference(ref).Pads():
            if pad.GetNetname() == "GND" and pad.GetNumber() != "MP":
                pad.SetLocalZoneConnection(pcbnew.ZONE_CONNECTION_FULL)
    edge = [(-2.7, -1.7), (60.9, -1.7), (60.9, 24.0), (67.2, 30.3), (74.7, 30.3), (74.7, 39.9), (-2.7, 39.9)]
    for layer in ("F.Cu", "In1.Cu", "In2.Cu", "B.Cu"):
        add_zone(board, "GND", layer, edge, [], 0)
    for i, z in enumerate(plan["zones"]):
        add_zone(board, z["net"], z["layer"], z["outer"], z["holes"], 10 + i, solid=True)
    for k in plan["keep"]:
        add_zone(board, None, "In2.Cu", k["outer"], k["holes"], 0, keepout="CSI_REF_IN2")
    for ref, fields in FIELDS.items():
        for name, value in fields.items():
            board.FindFootprintByReference(ref).SetField(name, value)
    for d in board.GetDrawings():
        if d.GetClass() == "PCB_TEXT" and d.GetText().endswith("Rev B"):
            d.SetText(d.GetText() + ".1")
    print("silk moved:", "; ".join(tidy_silk(board)))
    board.BuildConnectivity()
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    pcbnew.SaveBoard(pcb, board)


def export_dsn(pcb: str, dsn: str) -> None:
    """Write a Specctra design with In1 as an unrouted plane and the CSI copper fixed."""
    board = pcbnew.LoadBoard(pcb)
    board.SetLayerType(pcbnew.In1_Cu, pcbnew.LT_POWER)
    board.SetLayerType(pcbnew.In2_Cu, pcbnew.LT_SIGNAL)
    if not pcbnew.ExportSpecctraDSN(board, dsn):
        raise RuntimeError("DSN export failed")
    import re

    text = open(dsn).read()  # keep slow nets two dielectric heights away from the CSI pairs
    text, n = re.subn(r'(\(class "?100Ohm-DIFF-MIPI"?.*?\(clearance )110', r"\g<1>200", text, count=1, flags=re.S)
    if n != 1:
        raise RuntimeError("CSI net class not found in DSN")
    open(dsn, "w").write(text)


def import_ses(pcb: str, ses: str) -> None:
    board = pcbnew.LoadBoard(pcb)
    if not pcbnew.ImportSpecctraSES(board, ses):
        raise RuntimeError("SES import failed")
    board.BuildConnectivity()
    pcbnew.ZONE_FILLER(board).Fill(board.Zones())
    pcbnew.SaveBoard(pcb, board)
