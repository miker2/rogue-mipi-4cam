"""The CSI pairs against NVIDIA DG-10653-001 v1.7, Table 10-6 (1.5 Gbps column)."""

import json
import math
from pathlib import Path

import pytest

from mipi_router.pair import VIA_MM
from mipi_router.plan import PS_PER_MM, Planner

BOARD = json.loads((Path(__file__).parent / "data" / "board.json").read_text())


@pytest.fixture(scope="module")
def planner():
    return Planner(BOARD["pads"], BOARD["outline"], BOARD["no_via"])


def test_twenty_pairs(planner):
    assert len(planner.specs) == 20


def test_no_clearance_problems(planner):
    assert planner.check.all_problems() == []


def test_every_pair_changes_layer_once_and_never_uses_in2(planner):
    for s in planner.specs:
        for t in planner.pair(s.name):
            assert len(t.vias) == 1, s.name
            assert {lay for lay, _ in t.runs} <= {"F.Cu", "B.Cu"}, s.name


def test_pn_skew_within_1_ps(planner):
    for s in planner.specs:
        p, n = planner.pair(s.name)
        assert abs(p.length(VIA_MM) - n.length(VIA_MM)) * PS_PER_MM <= 1.0, s.name


def test_data_to_clock_within_16_ps(planner):
    """16 ps is the 2.5 Gbps limit; the 1.5 Gbps limit is 26.7 ps."""
    for name, d in planner.delays().items():
        assert abs(d["clock_skew_ps"]) <= 16, name


def test_traces_end_on_their_own_pads(planner):
    """A mirrored via cell once swapped P and N: both ends must land on pads of the trace's net."""
    for net, t in planner.check.traces.items():
        pads = [p["pos"] for p in BOARD["pads"] if p["net"].endswith(net)]
        for end in (t.runs[0][1][0], t.runs[-1][1][-1]):
            assert min(math.dist(end, q) for q in pads) < 0.8, (net, end)


def test_gnd_via_beside_every_transition(planner):
    planner.fields()
    assert max(planner.stitch().values()) < 3.8
