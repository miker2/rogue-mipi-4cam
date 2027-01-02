from mipi_router.slow import is_power, merge_close_vias, prune, read_paths


def test_paths_merge_straight_cells_and_add_one_via(tmp_path):
    f = tmp_path / "out.txt"
    f.write_text("# contested A 3\n0 0,1,1 0,1.05,1 0,1.1,1 0,1.15,1.05 2,1.15,1.05 2,1.2,1.05\n")
    tracks, vias, notes = read_paths(f, ["SIG"])
    assert tracks == [["SIG", "F.Cu", 0.115, [(1.0, 1.0), (1.1, 1.0), (1.15, 1.05)]], ["SIG", "B.Cu", 0.115, [(1.15, 1.05), (1.2, 1.05)]]]
    assert vias == [["SIG", (1.15, 1.05)]]
    assert notes == ["# contested A 3"]


def test_power_nets():
    assert is_power("+3V3_CAM2") and is_power("GND") and is_power("3V3_CARRIER")
    assert not is_power("CAM0_SCL")


def test_merging_keeps_a_ground_via_with_one_track():
    """C15.2 lost its only way to the ground plane when such a via was dropped."""
    tracks = [["GND", "F.Cu", 0.108, [(0, 0), (1, 0)]], ["GND", "F.Cu", 0.108, [(0, 2), (1.1, 0)]]]
    assert merge_close_vias(tracks, [["GND", (1, 0)], ["GND", (1.1, 0)]]) == [["GND", (1, 0)]]


def test_merging_never_bridges_on_in2():
    tracks = [["+3V3", "F.Cu", 0.25, [(0, 0), (1, 0)]], ["+3V3", "B.Cu", 0.25, [(1, 0), (1.2, 0)]], ["+3V3", "In2.Cu", 0.25, [(1.2, 0), (3, 0)]]]
    vias = merge_close_vias(tracks, [["+3V3", (1, 0)], ["+3V3", (1.2, 0)]])
    assert vias == [["+3V3", (1.2, 0)]]
    assert [lay for _, lay, _, pts in tracks if set(pts) == {(1, 0), (1.2, 0)}] == ["F.Cu"]


def test_prune_keeps_a_link_ending_at_the_edge_of_a_planned_via():
    """Planned vias are wider than router vias; C15.2 lost its ground link when they were taken as equal."""
    pad = {"net": "GND", "layer": "F.Cu", "drill": 0, "pts": [(0.3, -0.2), (0.7, -0.2), (0.7, 0.2), (0.3, 0.2)]}
    link = ["GND", "F.Cu", 0.108, [(0.198, 0), (0.35, 0)]]
    assert prune([link], [], {"vias": [["GND", (0, 0)]], "stubs": []}, [pad]) == [link]
    assert prune([link], [], {"vias": [], "stubs": []}, [pad]) == []
