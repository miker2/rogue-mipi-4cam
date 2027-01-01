"""Build P and N copper for a pair from a centreline with layer transitions."""

from __future__ import annotations

import math
from dataclasses import dataclass, field

from .geometry import BUMP_GAIN, Point, Trace, along, bump, offset_polyline, unit

WIDTH = 0.13
GAP = 0.15  # 0.13/0.15 over GND on JLC04161H-3313 outer layers is about 95 ohm differential
HALF = (WIDTH + GAP) / 2
VIA_DIAMETER = 0.40
VIA_DRILL = 0.20
VIA_MM = 1.4  # F.Cu to B.Cu barrel, counted in length matching
SIDE = 0.30  # lateral offset of side-by-side vias
INLINE = 0.30  # half spacing of in-line vias in a flip cell
BYPASS = 0.42  # lateral offset when one line passes the other's via
TAPER = 0.40


@dataclass
class Leg:
    """Centreline on one layer, ending at a via cell unless it is the last leg."""

    layer: str
    points: list[Point]
    flip: bool = False  # the via cell at the end swaps the P and N sides


@dataclass
class PairSpec:
    name: str
    p_head: list[Point]  # pad, then any escape points before the pair couples
    n_head: list[Point]
    legs: list[Leg]
    p_tail: list[Point]  # ESD far pad, ESD near pad, connector pad
    n_tail: list[Point]
    p_head_layer: str = "B.Cu"
    head_vias: tuple[Point, Point] | None = None  # P, N vias when the heads change layer


def flip_in(c: Point, d: Point, left: bool) -> list[Point]:
    """Approach into a flip cell centred at c travelling d. The left line takes the first via."""
    if left:
        return [along(c, d, -INLINE - HALF, -HALF), along(c, d, -INLINE, 0)]
    k = BYPASS - HALF
    return [
        along(c, d, -INLINE - 0.25 - k, HALF),
        along(c, d, -INLINE - 0.25, BYPASS),
        along(c, d, INLINE - BYPASS, BYPASS),
        along(c, d, INLINE, 0),
    ]


def flip_out(c: Point, d: Point, left: bool) -> list[Point]:
    """Exit from a flip cell: flip_in mirrored about the cell centre, `left` being the exit side.

    The line that had the short way in gets the long way out, so both are equally long.
    """
    r = flip_in((0.0, 0.0), (0.0, -1.0), left)  # heading up: v is +x, u is -y
    return [along(c, d, y, x) for x, y in r][::-1]


def build(spec: PairSpec) -> tuple[Trace, Trace]:
    first = spec.legs[0]
    d0 = unit(first.points[0], first.points[1])
    rel = (spec.p_head[-1][0] - spec.n_head[-1][0], spec.p_head[-1][1] - spec.n_head[-1][1])
    p_left = rel[0] * -d0[1] + rel[1] * d0[0] < 0
    traces = {True: Trace(), False: Trace()}
    carry: dict[bool, list[Point]] = {}
    for is_p, head in ((True, spec.p_head), (False, spec.n_head)):
        if spec.head_vias:
            via = spec.head_vias[0 if is_p else 1]
            i = head.index(via)
            traces[is_p].add(spec.p_head_layer, head[: i + 1])
            traces[is_p].vias.append(via)
            carry[is_p] = head[i:]
        else:
            carry[is_p] = list(head)

    for i, leg in enumerate(spec.legs):
        last = i == len(spec.legs) - 1
        c, d = leg.points[-1], unit(leg.points[-2], leg.points[-1])
        for is_p in (True, False):
            left = is_p == p_left
            line = offset_polyline(leg.points, -HALF if left else HALF)
            body = line[1:] if i else line  # later legs start inside the previous cell
            if last:
                pts = carry[is_p] + body + (spec.p_tail if is_p else spec.n_tail)
                traces[is_p].add(leg.layer, pts)
                continue
            if leg.flip:
                pts = carry[is_p] + body[:-1] + flip_in(c, d, left)
                carry[is_p] = flip_out(c, d, not left)
            else:
                side = -SIDE if left else SIDE
                pts = carry[is_p] + body[:-1]
                pts += [along(c, d, -TAPER, -HALF if left else HALF), along(c, d, 0, side)]
                carry[is_p] = [pts[-1], along(c, d, TAPER, -HALF if left else HALF)]
            traces[is_p].add(leg.layer, pts)
            traces[is_p].vias.append(pts[-1])
        if leg.flip:
            p_left = not p_left
    return traces[True], traces[False]


def match(p: Trace, n: Trace, clear, max_height: float = 0.30, tol: float = 0.05) -> int:
    """Equalise P and N by adding small outward bumps to the shorter line.

    `clear(layer, points, trace)` says whether a candidate polyline is legal.
    Returns the number of bumps added.
    """
    added = 0
    while abs(diff := p.length() - n.length()) > tol:
        short, other = (n, p) if diff > 0 else (p, n)
        height = min(max_height, abs(diff) / BUMP_GAIN)
        if not _add_bump(short, other, height, clear):
            raise ValueError(f"no room to absorb {diff:.2f} mm")
        added += 1
    return added


def _side_away(a: Point, b: Point, other: Trace, layer: str) -> int | None:
    """+1/-1 for the side of a-b facing away from the partner line, None when uncoupled."""
    mid = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2)
    d = unit(a, b)
    for lay, pts in other.runs:
        if lay != layer:
            continue
        for q0, q1 in zip(pts, pts[1:]):
            if math.dist(q0, q1) < 1e-6:
                continue
            e = unit(q0, q1)
            if abs(d[0] * e[1] - d[1] * e[0]) > 1e-3:
                continue
            t = (mid[0] - q0[0]) * e[0] + (mid[1] - q0[1]) * e[1]
            v = (q0[0] - mid[0]) * -d[1] + (q0[1] - mid[1]) * d[0]
            if 0 <= t <= math.dist(q0, q1) and abs(v) < 0.6:
                return -1 if v > 0 else 1
    return None


def _add_bump(short: Trace, other: Trace, height: float, clear) -> bool:
    flat = 0.3
    need = flat + 2 * height + 0.3
    for ri, (layer, pts) in enumerate(short.runs):
        for i, (a, b) in enumerate(zip(pts, pts[1:])):
            length = math.dist(a, b)
            if length < need:
                continue
            side = _side_away(a, b, other, layer)
            if side is None:
                continue
            centre = need / 2 + 0.02
            while centre <= length - need / 2:
                new = bump(a, b, centre, flat, side * height)
                if clear(layer, new[1:-1], short):
                    short.runs[ri] = (layer, pts[:i] + new + pts[i + 2 :])
                    return True
                centre += 0.2
    return False
