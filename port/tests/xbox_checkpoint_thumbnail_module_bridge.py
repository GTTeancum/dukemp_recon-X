"""Unit checks for the optional checkpoint thumbnail module bridge."""
import runpy
from pathlib import Path

bridge = runpy.run_path(str(Path(__file__).resolve().parents[1] / "tools/modules.py"))["xbox_menu_thumbnail_bridge"]
sym = "_port_xbox_checkpoint_thumbnail_eligible"
target = sym + ".duke_base"
modules = ("client", "ds8", "duke_base", "gl", "input", "loaders", "p3shared", "pmd", "prism3d", "psm", "skmod", "granny")
checks = 0
for module in modules:
    prior = {"old": "old." + module}
    actual = prior.copy()
    bridge(module, set(), set(), actual, False, False,sym)
    assert actual == prior
    checks += 1
    if module == "duke_base":
        actual[sym] = target
        bridge(module, {sym}, set(), actual, True, True,sym)
        assert actual == {**prior, sym: target}
    elif module == "prism3d":
        bridge(module, set(), {sym}, actual, True, True,sym)
        assert actual == {**prior, sym: target}
    else:
        bridge(module, set(), set(), actual, True, True,sym)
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
        bridge(mod, defined, undefined, mapping, True, nxdk,sym)
    except SystemExit:
        assert mapping == prior
        checks += 1
    else:
        raise AssertionError(mod)
menu='_port_xbox_menu_thumbnail_eligible'
for module in modules:
    ss={menu,sym}
    if module=='duke_base':
        actual={k:k+'.duke_base' for k in ss};defined=ss;undefined=set()
    elif module=='prism3d':
        actual={};defined=set();undefined=ss
    else:
        actual={};defined=undefined=set()
    bridge(module,defined,undefined,actual,True,True)
    bridge(module,defined,undefined,actual,True,True,sym)
    assert actual==({k:k+'.duke_base' for k in ss} if module in ('duke_base','prism3d') else {})
    checks+=1
print(f"PASS {checks} checkpoint thumbnail static bridge checks")
