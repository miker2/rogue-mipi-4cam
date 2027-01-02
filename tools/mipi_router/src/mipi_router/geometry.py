"""Pure 2D geometry for coupled pairs. No KiCad dependency. Units are mm, +y is down."""

from __future__ import annotations

import math
from dataclasses import dataclass, field

Point = tuple[float, float]


def sub(a: Point, b: Point) -> Point:
    return a[0] - b[0], a[1] - b[1]


def unit(a: Point, b: Point) -> Point:
    dx, dy = sub(b, a)
    n = math.hypot(dx, dy)
    return dx / n, dy / n


def right_of(d: Point) -> Point:
    """Unit normal to the right of travel direction d, in y-down coordinates."""
    return -d[1], d[0]


def along(p: Point, d: Point, u: float, v: float) -> Point:
    """Point u ahead of p along d, and v to its right."""
    r = right_of(d)
    return p[0] + d[0] * u + r[0] * v, p[1] + d[1] * u + r[1] * v


def polyline_length(pts: list[Point]) -> float:
    return sum(math.dist(a, b) for a, b in zip(pts, pts[1:]))


def dedupe(pts: list[Point], eps: float = 1e-6) -> list[Point]:
    out = [pts[0]]
    for p in pts[1:]:
        if math.dist(p, out[-1]) > eps:
            out.append(p)
    return out


def offset_polyline(pts: list[Point], v: float) -> list[Point]:
    """Offset a polyline by v to the right of travel, with mitred corners."""
    dirs = [unit(a, b) for a, b in zip(pts, pts[1:])]
    out = [along(pts[0], dirs[0], 0, v)]
    for p, d0, d1 in zip(pts[1:-1], dirs, dirs[1:]):
        turn = math.atan2(d0[0] * d1[1] - d0[1] * d1[0], d0[0] * d1[0] + d0[1] * d1[1])
        out.append(along(p, d0, -v * math.tan(turn / 2), v))
    out.append(along(pts[-1], dirs[-1], 0, v))
    return out


@dataclass
class Trace:
    """One net's copper: polylines tagged with a layer, plus vias."""

    runs: list[tuple[str, list[Point]]] = field(default_factory=list)
    vias: list[Point] = field(default_factory=list)

    def add(self, layer: str, pts: list[Point]) -> None:
        if self.runs and self.runs[-1][0] == layer and math.dist(self.runs[-1][1][-1], pts[0]) < 1e-6:
            self.runs[-1] = (layer, dedupe(self.runs[-1][1] + pts[1:]))
        else:
            self.runs.append((layer, dedupe(pts)))

    def length(self, via_mm: float = 0.0) -> float:
        return sum(polyline_length(p) for _, p in self.runs) + via_mm * len(self.vias)


def bump(a: Point, b: Point, centre: float, flat: float, height: float) -> list[Point]:
    """Replace segment a-b by one with a 45-degree trapezoid, height to the right (signed)."""
    d = unit(a, b)
    h = abs(height)
    s = centre - flat / 2 - h
    e = centre + flat / 2 + h
    return [a, along(a, d, s, 0), along(a, d, s + h, height), along(a, d, e - h, height), along(a, d, e, 0), b]


BUMP_GAIN = 2 * (math.sqrt(2) - 1)  # extra length per unit bump height


def jog(a: Point, b: Point, at: float, width: float, height: float, chamfer: float = 0.25) -> list[Point]:
    """Interior points of a square detour off a-b, starting `at` from a. height > 0 goes right.

    Adds 2*|height| minus the chamfer savings. Used on centrelines, so it is skew neutral.
    """
    d = unit(a, b)
    h, k, c = height, math.copysign(chamfer, height), chamfer
    e = at + width
    uv = [(at - c, 0), (at, k), (at, h - k), (at + c, h), (e - c, h), (e, h - k), (e, k), (e + c, 0)]
    return [along(a, d, u, v) for u, v in uv]
