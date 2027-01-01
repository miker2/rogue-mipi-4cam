from mipi_router.slow import is_power, read_paths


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
