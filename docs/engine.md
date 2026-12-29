# The engine: one picture from start to end

A map for whoever wants to change how the game draws: what happens in one picture, in which order, and who owns the data. Read from `src/`, whose functions named here equal the original byte for byte (`config/accepted.json`), so
the order and the accesses are PROVEN unless something else is said. Names of exported functions and of the types in the debug information are original; other names are ours (`config/renames.json`, comments in the files).
Figures are from the port on a Raspberry Pi 5 (`port/docs/ARCHITECTURE.md`): a million instructions of the engine's thread for a picture, in `demo003` (a large level) and `demo002` (a fight).

## One turn of the loop

`process_frame` (`src/prism3d/process.cpp`) runs one list of processes in the order of their priority: `update`, `handler`, `system` of each. There is one thread and no fixed tick; everything uses the length of the last picture.

| Priority | Process | What it does in a picture |
|---|---|---|
| 0 | `subsys`, first | input, `rend_begin_frame` |
| 1 | `spawn_mgr` | requests to load and to make things |
| 10 | `server_t`, one for each loaded map | **the game moves**: `handler`, `s_handler`, `c_handler` of every entity, then physics (`run_physics`) |
| 98 | `game_base_proc_t` | the rules of the game, demos, saves, and `skmod_update_time`: **Granny moves all models** |
| 99 | `client_proc_t` | **the world is drawn**: `cview_t::draw` → `server_t::draw` |
| -3 | `ui_mgr_t` | menus, displays, text; they queue 2D geometry |
| -2 | `subsys`, second | draws what is still queued, screenshot, `rend_swapbuffers` |
| -1 | one for each module | nothing in a normal picture |

Priorities are unsigned, so -1 is the last. After the list: `hw_frame` (sound, input devices) and the messages of the window.

So a picture has three parts that never mix: things move (10, 98), the world is drawn (99), the 2D layer is drawn (-3, -2). **Between the start of 99 and the end of the list nothing in the world moves.**

## Drawing the world

`server_t::draw` (`src/prism3d/server.cpp`):

1. `rend_set_time`: the time that all shaders use.
2. `draw_portals` of links to other maps. A visible one draws that map completely, including its own step 6, and then clears the depth.
3. `pre_draw` of the entities that want it. Lamps in view register themselves here (`rend_register_light`).
4. `draw` of the entities that are always looked at; the level itself is one (`map_e::draw`).
5. `vis_draw` of the world: `draw` of the entities in the sectors that can be seen from here.
6. `rend_cache_flush` → `rend_flush_pools`: **only now is anything drawn**. Then `rend_props_flush` forgets lamps and fog.

Steps 1 to 5 only *choose*. What they choose becomes an `r_proto_t` in a list:

    map_e::draw_geometry ─ draw_sector ─ draw_mesh ┐
    skmod_draw (animated models, Granny)           │                      ┌ solid ─────────── by shader
    psm, pmd (models without bones)                ├─ rend_queue_proto ─► ├ decal ─────────── by shader
    rend_cache_* (effects, sprites, text, 2D)      ┘                      ├ semitranslucent ─ by shader
                                                                          ├ translucent ───── by priority, then far to near
                                                                          └ ortho ─────────── by priority, then shader (the 2D layer)

A list (`r_pool_t`) has buckets (`r_bucket_t`: a shader, a matrix), a bucket has protos (`r_proto_t`: one draw), a proto has one or two packets (`rpacket_t`: vertices and indices).
A packet has no data, only a table of functions (`r_packet_driver_t`) that give its points, normals, colors and coordinates when asked. There are five such tables, the whole border between content and renderer:

| Table | File | Where the vertices are |
|---|---|---|
| `map_packet_driver` | `duke_base/map_resources.cpp` | in the level; the colors of a mesh without a light map are **written again in `draw_mesh`** when a lamp of it changes |
| `skmod_driver` | `skmod/skmod.cpp` | nowhere yet: `skmod_fetch` skins the part at this moment |
| `psm_pd` | `psm/psm_loader.cpp` | in the file |
| `pmd_pd` | `pmd/pmd_loader.cpp` | in a cache item that `fetch` holds and `flush` lets go |
| `cache_driver` | `prism3d/rend_cache.cpp` | in one buffer for all effects, empty again after each `rend_cache_flush` |

## Drawing a bucket

`r_device_t::render_bucket` (`src/p3shared/r_device.cpp`) is an interpreter. A shader is compiled into short programs (`cshader_t`, `sinst_t`): one for the state of each pass and one for each stream of vertices.

| Step | Function | |
|---|---|---|
| state of each pass | `decode_state` | textures, blending, depth; may load a texture |
| get the geometry | `fetch` of the packet | Granny skins here |
| moving light maps | `update` | mixes the lamps into the picture of the light map |
| streams of vertices | `recache_v` → `gprocess` → `src/p3shared/r_ops.cpp` | most only pass a pointer on; `color_vertex` asks for the nearest lamps (`rend_get_light_set`) and calls `light_e::luminate` for each vertex |
| draw | `update_state`, `hw_flush` | the device: `src/gl`, `src/dx8`, `port/platform/render.cpp` |

All of it works in one structure, `ireg_t reg` of the device: the current proto, packets, streams and state. The port draws most meshes of a level without the interpreter (`draw_level` in `port/platform/render.cpp`, [measurements](../port/docs/ARCHITECTURE.md)).

## Where the work is

| Million instructions | `demo003` | `demo002` |
|---|---|---|
| things move: entities, physics, animation, sound | 1.1 | 1.8 |
| choosing and sorting | 0.9 | 1.0 |
| drawing the lists | 2.2 | 1.4 |
| of it: skinning | 0.5 | 0.3 |
| of it: lamps on vertices | 0.6 | 0.5 |

Figures of 2026-12-27, after the savings of that day; the parts are measured with marks in the program and are good to about a tenth.

## Who owns what the drawing reads

The question behind any second thread for drawing: what does `rend_flush_pools` read that the next turn of the loop writes?

| Data | Written | Read while drawing | To hand it over |
|---|---|---|---|
| protos, buckets | while choosing; from lists that both parts use | everywhere | free them in one place, after the drawing |
| vertices of the level | never, but the colors: `draw_mesh` | `map_d_stream` | copy the colors that change |
| effects and text | while choosing | `cache_driver` | two buffers in turn |
| poses of the models | `skmod_update_time` (98), and entities that turn a bone | `skmod_fetch` | copy the matrices of the bones. Granny allows **one** model at a time to be open for drawing (`session::Rendering`), so not through its own functions |
| lamps (`light_e`: place, color, strength, `change`) | their entity, any time in 10 | `rend_get_light_set`, `luminate` (virtual, five kinds), `update` | copy the numbers of each lamp; the objects themselves may be gone |
| light maps (`hbmp_t`), their `stamp` and `change` | `update`, `draw_mesh` | `update`, loading of textures | leave them on the side that chooses |
| cache items: count of users, order of the last use, memory | every `ci_get_mem*`, `ci_fix`, `ci_inc_refs`, on all sides | every packet function, several times for each draw | hold all items before, and ask for none while drawing |
| textures | first use, in the middle of drawing | `ci_get_hw` | load them while choosing |
| camera, projection, viewport, fog, time | the stack of `rend_push`, each view | `verify_transform`, `decode_state`, `light_points` | copy them for each pass |
| `reg`, list of streams, chosen lamps | the interpreter; single, static | the interpreter | one for each thread |

**What follows from it**

- The place to cut is `rend_flush_pools`. On its left side are 2.0 (`demo003`) and 2.8 (`demo002`) million instructions, on its right 2.2 and 1.4.
- Nothing on the right side can simply go on while the game moves. Ten kinds of data would have to be copied or held first, and the cache of items, which every module calls, is not made for two threads.
- Most of them need no copy after all, if everything is drawn before the next picture is *chosen*: between the two runs only the game, and it writes to few things that are drawn (water, a platform that fades, poses). The port does it like this since 2026-12-29: it goes through the buckets, does all that needs a cache, and notes the rest for another thread (`port/platform/render_batch.h`).
- Work can be handed out *inside* the drawing without any copy, because nothing moves there. What is pure calculation is skinning and lamps: 0.8 to 1.1 of 4.2 million.
- Between `GrannyAdvanceTime` and the next call of Granny nobody touches the models either. The port moves and skins them there on another core (`port/docs/ARCHITECTURE.md`, "Threads").
- With a renderer of our own that takes finished draws (pointers that are held, a matrix, numbers of the lamps, bones) instead of asking packets back, the cut is clean, and it does not matter which thread draws. That would replace `render_bucket`, `r_ops.cpp` and the five tables in the port, not in `src/`.
