"""Unit checks for the optional static menu thumbnail module bridge."""
import runpy
from pathlib import Path

bridge = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/modules.py"))["xbox_menu_thumbnail_bridge"]
sym = "_port_xbox_menu_thumbnail_eligible"
target = sym + ".duke_base"
modules = ("client", "ds8", "duke_base", "gl", "input", "loaders", "p3shared", "pmd", "prism3d", "psm", "skmod", "granny")
checks = 0
for module in modules:
    prior = {"old": "old." + module}
    actual = prior.copy()
    bridge(module, set(), set(), actual, False, False)
    assert actual == prior
    checks += 1
    if module == "duke_base":
        actual[sym] = target
        bridge(module, {sym}, set(), actual, True, True)
        assert actual == {**prior, sym: target}
    elif module == "prism3d":
        bridge(module, set(), {sym}, actual, True, True)
        assert actual == {**prior, sym: target}
    else:
        bridge(module, set(), set(), actual, True, True)
        assert actual == prior
    checks += 1

for mod, defined, undefined, mapping, nxdk in (
    ("duke_base", set(), set(), {}, True),
    ("duke_base", {sym}, {sym}, {sym: target}, True),
    ("duke_base", {sym}, set(), {sym: "wrong"}, True),
    ("prism3d", set(), set(), {}, True),
    ("prism3d", {sym}, {sym}, {}, True),
    ("prism3d", set(), {sym}, {sym: "wrong"}, True),
    ("p3shared", {sym}, set(), {}, True),
    ("prism3d", set(), {sym}, {}, False),
):
    prior = mapping.copy()
    try:
        bridge(mod, defined, undefined, mapping, True, nxdk)
    except SystemExit:
        assert mapping == prior
        checks += 1
    else:
        raise AssertionError(mod)
print(f"PASS {checks} menu thumbnail static bridge checks")
