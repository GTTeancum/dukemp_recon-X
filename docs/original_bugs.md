# Bugs of the original, mistakes of ours, differences of the port

Three things look alike in the source: a bug that Sunstorm or SCS shipped, a wrong guess of this reconstruction, and something only another compiler does. This page keeps them apart (audit of 2026-12-28).
Addresses are RVAs in `duke_base.dll` unless another file is named. The code at each address was compared with the source by the gate; what it *means* is our reading, STRONG unless marked.

## Bugs of the original, kept in `src/`

A bug that can crash or hang the game is mended in the port (`port/overlay.json`, `port_only`); the others stay in the port too.

| Where | What happens | Port |
|---|---|---|
| `spawner_entity_e.cpp`, 0xb60e9 | gives monsters scripts of their own with the counter of the loop around it. Where that takes the counter back, the same monsters are made without end | mended |
| `actor_game_fielder_e.cpp`, 0x8dece | looks for the ground among the collisions of a ray and reads its material even if none was found | mended |
| `particles_e.cpp`, 0xf8b0a, 0xf8b76, 0xf8bb8 | `(int)p->alpha * 255`: the cast binds to the alpha, so everything below 1 becomes 0 | kept |
| four grenades, `find_plane`, 0x4476f, 0x461bc | takes "always drawn" (bit 2) for "flat" (bit 0). 9,373 meshes that are not flat have bit 2 and a plane of zeros, and the distance comes out as 0. | kept |
| `actor_proj_bullet_e.cpp`, 0x3ac17, 0x2578c | of more than three things in the way a bullet does not always keep the nearest three; it depends on their order | kept |
| the same, 0x3ad70 | the order of the hits is decided by the difference of squared distances cut to a whole number: less than 1 apart is "equal" | kept |
| the same, 0x3acce | asks the first hit whether it takes a decal, and hands over the collision looked at last | kept |
| `seesaw_e.cpp`, 0xc2720 | assignments where comparisons are meant, so it always starts as at the beginning | kept |
| `player_state_15_t` (sliding kick), 0x833b0 | `end_time` is read before the state was ever left: seen in 3 of 20 starts, the first sliding kick of a level is refused | kept; the port has 0 there, as the original in the other 17 ([UNSET.md](../port/docs/UNSET.md)) |
| Wozma, `field_b20`, 0x17d00 | the direction in which her touch pushes is never set | kept; 0 in the port, as mostly in the original |
| `actor_player_e.cpp`, 0x7cd50 | a length above 0.0001 and below 0.0001 at once: that branch never runs | kept |
| the same, 0x79cc5 | the count of nukes left is unset if the table of episodes is missing | kept |
| plasma, 0x4e358, 0x4f0e2 | reads behind an array of one; the value is only compared | kept |
| `game_state.cpp`, 0xea4c3 | clears `kill_times` with the size of the next array; what lies behind has just been cleared | kept |
| the same, 0xea967, 0xeac38 | a save without a screenshot gets 0 bytes for it, and saving always reports success | kept |
| `gl.dll`, `gl.cpp` | without the extension for LOD bias another setting (range elements) is switched off | kept |
| `p3shared.dll`, `jpeg.cpp` | rounds up after a division of whole numbers | kept |
| `p3shared.dll`, `quat.cpp` `slerp_noinv` | for nearly equal turns the two weights are exchanged | kept |
| `p3shared.dll`, `bsphere.cpp` `resize` | the squared radius is not worked out anew | kept |
| `p3shared.dll`, `r_device.cpp` `add_mode` | the bits of alpha are not stored | kept |
| `impulse.cpp`, `imp_alias` | takes the number behind the last action, and clears or fills 84 letters where a name has 16 | mended |
| `mover_sub_e.cpp`, `pre_init` | parts that are each other's parents: the search finds the circle, sets the next one to 0 and uses it. No level of the game has this | mended |
| `mover_curve_e.cpp`, `measure_segments` | no length for the way from the last point to the first; `advance_segment` reads behind the list. The class is in no level of the game | mended |
| Granny, `ReadBones`; the special word of `boss_queenroach_e`, `boss_porkchopper_e` | one place too far for a parent equal to the number of bones, and for a word of exactly 64 letters. Not in the files of the game | mended |
| `actor_groundfire_e.cpp`, `burn` | goes through the things a flame has met but never to the next one: the first is burned as many times as there are | kept |
| the same, `add_trail` | asks for effects below 2 before below 1, so the coarsest step never comes | kept |
| `cmp_set_e.cpp` | `compare_type` can be set in a level, but the default is what is compared; the levels of the game have 28 of these | kept |
| `nand_4_e.cpp` | `input4` is wired to the third input. In no level of the game | kept |
| `actor_player_e.cpp`, `decay_excess_health` | the time left over is stored in units of `decay_time`, not in seconds | kept |
| `ui_hdl_options_controls_e.cpp` | up and down of a stick are compared with the last position of left and right | that window is the port's own |

## Mistakes of ours, corrected in `src/`

Each compiled to the right bytes, so matching alone could not find it. The correction gives the same bytes.

| Was | Is | How it was found |
|---|---|---|
| instance, running animation and pose of a model all `int` | `c_item_t *`, `skmod_control_t` (unsigned), `skmod_pose_t` | what `skmod.dll` gives out and takes; the handler of `ui_hdl_nuke_e` compares unsigned (`jbe`) |
| `WMF_PLANAR`, a second set of structures for the meshes of a level | the one `mesh_t`; the bit is `always` | the function that reads the table (`p3shared.dll` 0x109d0) sets bit 2 from the option "always" and bit 0 from "planar" |
| flags of a memory item called "ready" and "fixed" | `CI_MLRU`, `CI_NOMLRU`, `CI_HW`, `CI_MEM`, `CI_DESTROY` | the letters the memory manager itself prints for them |
| `snd_paused`, `phys_ray_visible` give an `int` | `bool` | only `al` is looked at by those who call |
| some thirty declarations of functions between the modules | as in the definition | `tools/ifcheck.py`; the CodeView data of `pmd.dll` for two |
| two structures for the hits of a bullet, copies of `pin_t` and others | one | the same members at the same places |
| two functions of `snd_device_t` declared in the wrong order in `prism3d/snd.h` | the order of the virtual table | the other headers and the table |

`tools/ifcheck.py` is part of the gate now: all declarations of functions between modules are compared with the definition as Visual C++ sees them. Known exceptions and their reasons are in `config/interfaces.json`.

What looks like a leftover but is not: 253 of the 280 casts to `float` of the time (`loc_time`, `loc_tdelta`) cannot be taken away without other code, so they stood in the original source (PROVEN),
for example in `damage_effect.cpp` (0xcc8a8) and `area_ladder_e.cpp` (0x9a46f). Visual C++ 6 does not round there all the same. `(double)0.3f` is a constant of the original in the same way.

Still open: some structures are described more than once (`snd_device_t`, `hw_context_t`, `sprite_t`, `cvar_t`, `entity_proc_t`, the fonts, three views of a skeletal instance). They agree with each other
(`port/tools/layouts.py`), but a common header can change how a unit is compiled.

## Differences of the port, corrected in `port/overlay.json`

Details and what is accepted: [port/docs/ROUNDING.md](../port/docs/ROUNDING.md).

- `sys_rand()` could give exactly 1, once in 32,768 calls; the original never does. The choice of a place to start then took one behind the last, and the port could crash.
- How long a turn takes was rounded to a float; the original goes on unrounded in 160 of 244 places.
- Whole numbers cut from a rounded product, now also in `actor_debris_e.h`, `monst_types.h`, `game_process.cpp` and `r_device.cpp`.
- A pipe bomb that hit a monster from the inside fell through it; in the original it stays there. This one came with an earlier correction of the port ([UNSET.md](../port/docs/UNSET.md)).
- Constants, waits, planes, paths, waves and matrices worked out as the original does, all with the reason in `ROUNDING.md`.
