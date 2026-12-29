# The port: design

`src/` is the reconstruction and stays strict: the port compiles it as it is and never writes to it. Everything the port needs is in `port/`.
Only what talks to the system is new, written directly on SDL3 as devices of the engine's own interfaces. Windows, DirectSound, DirectInput and Direct3D
are not imitated.

    src/, near/ ──(tools/overlay.py: changed copies in the build folder)──► 9 modules ─┐
    port/platform/render.cpp, sound.cpp, input.cpp ───────────────────────► 3 devices ─┼─► one program (dukemp.exe, libmain.so)
    port/platform/sdl_*.cpp (the only files that see SDL) ─────────────────────────────┘

`tools/modules.py` makes the names of each module and device private (objcopy).

| Folder | Contents |
|---|---|
| `platform/` | `port.h`: the border between engine and system. `sdl_*.cpp`: files, clock, window, events, sound, gamepads. `render.cpp`, `sound.cpp`, `input.cpp`: the devices |
| `engine/` | replacements of whole units: modules, window and events, CPUID; `check.cpp`: hooks for the tests |
| `functions/` | single functions put in the place of one in `src/` (assembler, calls of Windows) |
| `include/` | the tiny `windows.h`, names of Microsoft's C library, `prelude.h` (in front of every unit) |
| `granny/` | what `src/granny` still lacks, see "Granny" |
| `tools/`, `tests/`, `docs/` | see BUILD.md |

## One program out of modules that load each other

The original has 11 DLLs beside the program. They define the same names (each has `DLL_register`, `error`, its own tables of `vexgen/`), so they cannot simply be linked together.
`tools/modules.py` links each module on its own into one object, adds `.MODULE` to its names with `objcopy`, and writes the table of the exported names.
`sys_library("sys/gl")` then finds the module in that table, runs its static constructors once, and `GetProcAddress` looks up names in it. The engine sees what it always saw.
Exports, imports and the order of the units come from `config/link.json`.

## How a part of src/ is replaced

1. **A whole unit**: a line in `port/replaced.txt`.
2. **One function**: a file in `port/functions/` with the unit and the first line of the function. The rest of the unit stays in use.
3. **A line that 64 bits read differently**: an entry in `port/overlay.json` with its reason. `port/offsets.json` (made by `tools/offsets.py`: offsets as numbers in the
   tables of values → `offsetof`) is empty while `src/` has no such numbers. See the last section.

The copies exist only in the build folder; the compiler sees them at the path of the original (`-ivfsoverlay`). Never an `#ifdef` in `src/`.

| Not compiled | In its place |
|---|---|
| `src/gl/*` | `platform/render.cpp` |
| `src/dx8/*` | nothing; one renderer is enough |
| `src/ds8/*` | `platform/sound.cpp` + `sdl_sound.cpp` |
| `src/input/*` | `platform/input.cpp` + `sdl_gamepad.cpp` |
| `src/prism3d/wndproc.cpp` | `engine/window.cpp` + `sdl_window.cpp` |
| `src/prism3d/msjexhnd.cpp`, `net_udp.cpp` | nothing (crash log of Windows; sockets nothing registers) |
| `src/p3shared/cpuid.cpp` | `engine/cpuid.cpp` |
| `src/p3shared/simd/*.asm` (7) | nothing; the C++ versions of the engine itself, which its option `-nocpu` selects |

| Function replaced (`port/functions/`) | Reason |
|---|---|
| `rgb.cpp`: `rgb_add`, `rgb_sub`, `rgb_scale`; `vmath.cpp`: `sincos`; `vstring.cpp`: `v_mepcpy4_1` | inline assembler |
| `cpu_init.cpp`: `p3d_init_cpu_trampoline` | would choose the assembler files |
| `sys.cpp`: `sys_init`, `sys_library`, `tmr_*` | modules, clock (also inline assembler) |
| `sys.cpp`: `sys_frame` | even frame times, see "Screen and time" |
| `input.cpp`: `inp_cursor_set` | the 2D layer on screens that are not 4:3 |
| `ui_hdl_options_graphics.cpp`: `update_mode`, `update_device`, `update_renderer`, `update_tex_quality`, `update_tex_filter` | the port's own entries of the graphics menu |
| `mem_sys.cpp`: `mem_info`, `mem_sys_size`; `vfs_os.cpp`: `os_scan`; `rend_if.cpp`: `rend_update_window`; `winmain.cpp`: `WinMain` | Windows |
| `map_resources.cpp`: `texture_table_load` | reads a file straight into a structure with 4-byte pointers |
| `accel.cpp`: `flush` | exported `inline` function that other units call |
| `granny.cpp`: lock counters, `multiply_divide`, `TextToInteger`, `choose_lead`, `measure_lead`, `fill_words` | inline assembler |
| `granny.cpp`: `session::AdvanceTime`; `map_e.cpp`: `draw_geometry`; `cpu.cpp`: products of matrices and points | speed, see "Memory, SIMD and compilers" |

## The tiny windows.h

`port/include/windows.h` has only the types and functions that units use beside their own logic. Do not add to it to make a device driver compile.

| Units | What they use |
|---|---|
| all `vexgen/*.cpp`, `*_dll.cpp`, `client.cpp`, `p3shared.cpp`, `game_dll.cpp` | `HINSTANCE`, `GetProcAddress` |
| `prism3d/core.cpp`, `mem_sys.cpp` | `VirtualAlloc`, `VirtualFree` |
| `prism3d/vfs_zip.cpp` | `CRITICAL_SECTION`: one lock per archive |
| `prism3d/input.cpp` | pointer: `GetCursorPos`, `ShowCursor`, `SetCapture` ... |
| `prism3d/process.cpp`, `rend_if.cpp`, `winmain.cpp` | `PeekMessage` (hands over the events of SDL), size of the screen |
| `prism3d/sys.cpp`, `hw.cpp` | types of structures only; `hw.cpp` includes `winsock.h`, which is empty |
| `duke_base/game_module.cpp` | drives, for the CD; there are none |
| `duke_base/bitmap_file.cpp`, `p3shared/jpeg.cpp` | head of a .bmp file; one type |
| `actor_model_e`, `ego_e`, `mover_adv_e`, `mover_sub_e` in `duke_base/classes`; `prism3d/vfs.cpp`, `vfs_os.cpp`, `p3shared/file.cpp` | `min`/`max`, names of the C library |

## Renderer: new module on the same interface

`src/gl` was not kept. It is fixed function throughout (`glMatrixMode`, `glTexEnv`, `glTexGen`, `glAlphaFunc`, `glFog`, client arrays, `glLockArraysEXT`), and none of that exists in OpenGL ES 3;
it would need a translation layer such as gl4es. The state the engine asks for is small: texture environments replace, modulate and add, alpha test, fog, sphere map, texture matrix.
`render.cpp` makes one short shader per combination and is the same for GL 3.3, ES 3.0 and ES 2.0; which one the driver has is found out at the start, on every system (`PLATFORMS.md`, with what ES 2.0 lacks). `src/gl` stays the description of what each state means.
With OpenGL ES the engine draws into the window itself. With OpenGL 3.3, where a hidden or covered window need not hold a picture, and wherever `r_gamma` is not 1, it draws into a buffer of that size, which is brought to the window at the end.

**What it costs.** Measured on a small tablet of 2016 (Galaxy Tab A, Mali-T830 with one core, 1920x1200) in `e01p01_a02`: 41 ms for a frame before, 14 ms now, 13 of them the processor. All of the difference had been added by the port:

| | ms for a frame |
|---|---|
| Controls for fingers, worked out for each pixel in every frame. Now each has a small texture, made again only when it looks different (`make_control`) | 9 |
| The last copy raised every pixel to the power 1.0. Now a plain copy without gamma | 8 |
| `highp` for colors in the fragment shaders; now only for places in a texture and distances (`FINE`) | 2 to 5 |
| The buffer of the size of the window and its copy | about 5 |
| The program is a library on Android: its own calls and variables went through the table for other libraries (`CMAKE_CXX_VISIBILITY_PRESET hidden`) | 1 |
| State that OpenGL already had was sent for each draw (`apply_state`) | the driver's part of the processor time fell from 83% to 66% of the game's own |

With `r_scale` 50 a frame had taken 38 ms, so the scale seemed to do nothing: these costs did not depend on it. What is left is the game's own work, spread over many functions.
**One queue for all calls of OpenGL** (`platform/gl_queue.cpp`), on every system. The calls are written down with the vertices they need. It does two things that have nothing to do with each other, each with a switch of its own:

- *Joining* (`DUKEMP_JOIN=0` turns it off): draws that follow each other with no other call between them have the same state and are made as one.
- *A second thread* (`DUKEMP_THREAD`): it plays the queue, at most one picture later. On by itself on Android and Linux on ARM with two cores or more and on the Vita, whatever OpenGL there is; if it cannot be started, or without it, the same queue is played by the engine.

`render.cpp` knows of it in few places; calls that answer something wait. SDL takes the context of the thread that asks for events when an app goes to the background, so it is given back before (`port_gl_release`).

Million instructions for a frame on the Raspberry Pi 5, engine + thread of OpenGL:

| | `demo003` | `demo002` |
|---|---|---|
| neither | 7.8 | 6.6 |
| joined | 6.0 | 5.6 |
| joined, second thread | 3.75 + 2.2 | 4.1 + 1.6 |

Joining removes work, a quarter and a seventh of all. The thread removes none and adds none; it only takes the driver's part off the engine.

**The meshes of a level have a way of their own** (`draw_level` in `render.cpp`). The interpreter of the original (`r_device_t::render_bucket`, see [`docs/engine.md`](../../docs/engine.md)) runs several small programs for each mesh, and a mesh of a level has 9 vertices.
Counted over the whole game (all levels up to the credits):

| | draws in a frame | vertices | |
|---|---|---|---|
| level | 131 | 1,150 | 48 kinds of shaders, 24 programs for vertices; four of these make 96% of the draws |
| models | 50 | 8,190 | 30 programs; seven make 87% |
| effects and text | 74 | 1,170 | 18 programs; one makes 68% |

The four are: places with one or two textures, with the colors of the vertices or without, and these with the light of lamps. They differ in so little that one function does them all (`level_pass`, `draw_mesh`): the state is made once for a shader, a new light map only changes the texture, and the vertices go from the mesh to the queue without a copy between.
Everything else is given to the interpreter: moving textures, water, flames, models, effects. Which meshes are drawn, and their order, is decided before and is as it was.
It takes 10% off the engine's thread in `demo003` and 5% in `demo002` (4.18 to 3.75, 4.28 to 4.06). On the tablet that is 2 to 3% more frames in a second. `DUKEMP_PLAIN=1` turns this and the other short ways (lamps, skinning) off; the pictures of the four demos are the same to the last bit, see "Every feature of the engine".

**What the game gives the renderer** (2026-12-27; the four demos of the disc). The numbers decide what is worth doing:

- Geometry is tiny: a whole level has 3,500 to 10,700 vertices in 365 to 1,202 meshes. A frame has about 1,000 vertices of the level (40 KB), 3,000 of models and 900 of effects and text.
  So keeping the level in the memory of the graphics chip should save next to nothing, although the original does it with Direct3D 8 (`packet->cache` in `src/dx8`). Tried 2026-12-28, see "Memory, SIMD and compilers": it is slower.
- Draws are many and small, 130 to 360 in a frame, and each costs the driver of the tablet some 30,000 cycles. Joining them is what counts.
- Work was done again and again: a model was skinned for each of its shaders, 31 to 60 times in a frame where 21 to 34 would do; a looped sound was unpacked in each round.
- Light on vertices is not repeated: 11,500 to 16,000 times a lamp on a vertex, each needed.

**What was done**, in the order of the gain, each measured on its own:

| | before | now |
|---|---|---|
| Sound: looped streams are unpacked once and kept (up to 4 MB), a voice that cannot be heard only moves on, a mixer without a call for each sample | 13 to 16% of a core | 4 to 5% |
| Light maps of a level in one texture (`page_t`), so that meshes can be joined. One that changes has a texture of its own until it has been the same for a second | thread of OpenGL, `demo003`: 12.5 million cycles in a frame | 8.3 |
| A model is skinned once for all its shaders (`DeformOnce`) | 10.8% of the engine's thread | 6.9% |
| Environment maps in the vertex shader. The original has this way, `uv_environment_hw`, but the condition for it can never be true | 3.2% | 0 |
| Light on vertices with NEON (now `include/lamps.h`) | `demo003`: 17.6 million cycles in a frame of the engine | 16.4 |

The pictures of the demos and of the start of all 63 levels differ from those before by at most 1 of 255.

**What was not done, and why**

- *A third thread for models and light inside the drawing* was there for a day (70a38cf). Every reader of a vertex had to know what was not finished yet. The thread for models that is there now (see "Threads") has the whole of Granny for a while instead, and nobody has to know.
- *One entry for all meshes of a level with the same shader*, with everything about a mesh that never changes in one table (2026-12-29). It worked, to the last bit, for 250 lines and a state of each light map in a second place. On the Pi at 1500 MHz it saved the engine's thread 1.8% of its cycles in `demo002` and 7% in `demo003`, and 1 and 7% of what it fetches from memory. At a lower clock memory is nearer, so the share falls. With clocks of 300 and 150 MHz (emulated) the mean frame was 2 to 3% shorter; the slowest twentieth was the same in `demo002` and up to 3% shorter in `demo003`. Not worth it.
- *Skinning and lamps in the vertex shader*, with the models in the memory of the graphics chip. In a frame of `demo003` models are 46 draws with 5,291 vertices, 35 skinnings with 125 bones, 15,800 times a lamp on a vertex.
  The most it could take off the engine's thread is some 0.5 of 3.75 million instructions. Against it: tried on the Pi, one draw for each model costs the thread of OpenGL 0.12 million more and room for bones in all programs 0.35;
  ES 2.0 promises only 128 vectors for them and one model has 41 bones; each program is needed with and without; passes over the same model must have the same depth to the last bit; special lamps and rare shaders need the vertices on the processor anyway.
  Looking for it showed a larger waste on the processor (sines, products of matrices), which is gone now.
- *The meshes of a level joined when it is loaded*: visibility, lamps and shaders are decided for each mesh. Joining when drawing gets most of it without touching that.

**What it adds up to.** Millions of cycles for a frame on the tablet, typical and exceeded by one frame in 20; each frame carries 1/30 s of the game, twice what it does at 60 frames in a second:

| | engine before | engine now | OpenGL before | OpenGL now |
|---|---|---|---|---|
| `demo001` | 13.0, 17.8 | 12.2, 17.2 | 7.5, 12.4 | 5.8, 11.3 |
| `demo002`, a fight | 18.3, 25.4 | 17.1, 24.3 | 6.5, 8.8 | 6.7, 10.0 |
| `demo003`, a large level | 18.2, 24.9 | 16.4, 23.7 | 12.7, 19.5 | 8.3, 14.3 |

"Before" is 8f34c51, with two threads. Runs of the same program differ by about 3%.

**The same measured on a Raspberry Pi 5**, which repeats to 0.2%: millions of instructions for a frame, mean over 1,200 frames, `DUKEMP_STEP=33333`.

| | engine, `demo003` | OpenGL, `demo003` | engine, `demo002` | OpenGL, `demo002` |
|---|---|---|---|---|
| 8f34c51 | 6.07 | 4.90 | 5.66 | 1.78 |
| models skinned once | 5.35 | 4.90 | 5.21 | 1.78 |
| environment maps in the shader | 5.33 | 4.91 | 5.18 | 1.79 |
| light maps in one texture | 5.35 | 2.46 | 5.18 | 1.75 |
| NEON for the light | 4.97 | 2.46 | 5.05 | 1.75 |
| depth copied only when needed, and other changes of that day | 4.66 | 2.33 | 4.82 | 1.64 |
| colors of vertices added and scaled with NEON, the sun too; names of bones compared without making a `string` | 4.15 | 2.32 | 4.23 | 1.64 |

The last line is a gain of 64-bit ARM: 5 to 10% of the processor time of the engine's thread there, and the pictures are the same to the last bit. On the tablet it is about 1%, no more than two runs differ, because 32-bit ARM already added colors with one instruction (`port/functions/rgb_add.cpp`); a Vita is 32-bit too.

Use a Pi to compare two programs: count instructions, not time. The tablet differs by 3% from run to run and changes its clock; it is there for what the Pi cannot tell, a slow in-order core and a small graphics chip.

**Playing in real time.** The tablet (1920x1200, world at 50%) draws 57.6 frames in a second in `demo003` and 57 in `demo002`; before the last step below 54.7 and 55. What holds it back is the graphics chip, whose cost for the full window does not depend on the scene, so work saved on the processor shows as less heat and load, not as more frames.
A world smaller than the window was copied into it with its depth in each frame, although only a model on the 2D layer (a menu) needs that. The depth is copied only then now (`copy_depth`).
The Pi 5 at 1920x1080 and 120 Hz draws `demo003` at 117 frames in a second with the thread for OpenGL and at 89 without; at 60 Hz both are even. Its graphics chip needs 1.6 ms for a frame at 640x480, 5.3 at 1080p and 18.9 at 4K, where RESOLUTION has to go down for 60.
Before that, in the same days: NEON for the points of models and matrices and one instruction for the rounding and adding of colors (32-bit ARM only: elsewhere compilers do it); the places of the lights are asked for once in a pass; NEON for `rend_sphere_visible`; meshes of a level are asked for in advance; the clock is read only when somebody looks at its numbers.
Saving the state of a level made tens of thousands of writes of a few bytes, a stop of a third of a second at each checkpoint. They are collected now (`port_store_begin`); the files are the same to the last byte.
The original draws shaders of the same priority in the order of their addresses, so surfaces that lie on each other could look a little different from one start to the next. The port takes the order in which they were made, and two runs give the same pictures to the last bit (`tests/run.py threads`).
The settings of the game: EFFECTS lowest took 8 to 14% off a typical frame and a fifth off the worst; SHADOWS off 5 to 6%; textures and gore 1 to 3%.

**60 on a Vita** (written 2026-12-27; what was won since is in the next section). A frame costs the same whether it carries 1/60 s or 1/30 s of the game (Pi, `demo003`: 4.55 and 4.70 million instructions), so 60 is twice the work of 30. A core of the Vita has 7.4 million cycles for it; the engine's thread needs 12 to 17 million on the tablet, whose cores are of a similar kind. No function is left that would give that much.
The engine's thread in `demo003`: choosing and sorting what is seen 22%, carrying out shaders with light and skinning 44%, the game and its physics, animation and sound the rest. Cut where the collected lists are drawn (`rend_flush_pools`), the halves are about 9 and 7 million; what the first hands to the second would have to be a copy that nobody changes (`docs/engine.md`).

What is left is spread out: drawing about 60%, the game itself 20 to 25%, animation 5%; few functions have more than 3% of their own.

To measure: `DUKEMP_STEP` with `DUKEMP_FAST=1` (without the limit of `port_gl_swap`), else waiting for the screen rounds every time up to 17, 33 or 50 ms; `simpleperf` of the NDK with a debuggable app for the functions.

## Memory, SIMD and compilers

What the engine's thread waits for, counted on a Raspberry Pi 5 with the 32-bit program for a Vita (2026-12-28, `demo003` and `demo002`, a frame): 59,000 and 70,000 misses of the first cache, 27,000 and 37,000 lines from memory (about 2 MB); half of all cycles it stands still behind them. Branches guessed wrong are 11,000 to 23,000.
At most 15 of 100 instructions calculate with floating point at all, 7 of them with NEON already, and what is left is spread over hundreds of functions. So more SIMD can win a few percent at best; reading less memory wins more.

**What was done.** Cycles of the engine's thread for a frame in millions, 32-bit, no driver:

| | `demo003` | `demo002` |
|---|---|---|
| before (0.2.3) | 3.85 | 4.25 |
| The original walks a tree of 1,250 nodes and 500 meshes, scattered over the memory, to find the 90 to 130 meshes in sight. Now the spheres of a sector lie one behind the other and are compared four at a time (`map_e.cpp`) | 3.62 | 3.83 |
| Whether the lamps of a light map changed is read from a short record beside the texture (`same_light`); the routines that the original chooses for the kind of processor are called directly (`cpu_calls.h`) | 3.44 | 3.87 |
| Skinned points are drawn from where they were made, without two copies (`PosePoints`) | 3.36 | 3.81 |
| Models on a thread of their own | 2.91 | 3.34 |

Together 24 and 21% of the cycles. 64-bit: 3.64 and 4.02 before, 2.84 and 3.20 now. The tablet, milliseconds of the engine's thread: 10.8 and 11.3 before, 9.8 and 10.6 without the thread for models, 8.9 and 9.8 with it.

**The compiler.** All programs are built with `-O2`. Tried with the same demos:

| | |
|---|---|
| What the NDK of Android adds (a frame pointer in every function, a guard on the stack of nearly every one) | cost 5 to 6% of the cycles. Now without the frame pointer, and the guard only where there is text on the stack |
| `-O3`, `-fno-math-errno`, lifting what Visual C++ 6 promised (`engine-flags`) | 0 to 1%: not changed |
| Link-time optimisation, a module at a time | nothing |
| ARM in the place of Thumb-2 | 3 to 4% on the Pi for 14% more program. A Vita has smaller caches, so that is for a console to decide |
| A profile from two demos (PGO) | 3 to 4% (2% with 64 bits). Not used: the profile, 665 KB of text, would have to be made again whenever functions change |
| Loops and lines made SIMD by the compiler | on ARMv7 it refuses floating point, because NEON there is not exact to the last bit for the smallest numbers: 274 places against 1,656 with 64 bits. The loops that matter are written for it (`lamps.h`, `skinning.h`, `vectors.h`, `map_e.cpp`) |

**Work that repeats** (2026-12-29). Which questions get the same input as the last time was counted in four demos, together with what they cost of the engine's thread (`demo002`, `demo003`):

| | the same again | cost | |
|---|---|---|---|
| Rays of debris: what lies still falls a little in each frame, up to 400 pieces, and each ray went through all objects of the level | 72 to 99% | 6.6%, 3.4% | The level itself is asked first (`functions/particle_system.cpp`). If a piece lies on it, no other object can change the answer. Nothing is remembered |
| Light maps with a lamp that turns or flickers: all of the map was copied for the few points that change, 119 KB a frame in `demo002` | all but the patch | 2.8%, 1.8% | Only the part that this frame or the last one changes (`functions/r_device.cpp`) |
| Boxes under standing monsters (`check_ground`) | 23 to 64% | 5.0%, 2.3% | Not there: remembering 64 answers gave 2% in `demo003`, nothing in `demo002`, for 60 lines and a rule when to forget |
| Shadows under standing characters | 41 to 68% | 2.4%, 3.5% for the polygons | Not there: at most 1.3 to 2.4% |
| Lamps near a mesh | up to 83% | 1.6%, 2.6% | Not there: the lamps move, so each would have to say when |
| Steps of the physics for what moves | 0 to 13% | | What does not move was left out by the original already |

The first two take 8% of the engine's cycles in `demo002` and 2% in `demo003`, and 18 and 5% of its reads from memory. A table with the last 4,096 answers for rays and boxes saved more instructions and no time in `demo002`: it was one more thing to read from memory.

`DUKEMP_CHECK=1` goes the way of the original as well wherever a short way of this kind was taken, and compares: differences are on stderr at once, sums every 1,000 and at the end. `run.py answers` does it with the demos. With the campaign, all 63 levels and the tests of play, 7.2 million answers were compared and none differs; two faults put in on purpose were found.
A new short way for the engine's work calls `port_compared`. The renderer's are compared by pictures (`run.py threads`, `mods`): five of each demo, and the places and velocities of everything in each of its frames.

**What did not pay, and is not there**

- *The meshes of a level in buffers of the driver*, so that nobody copies their vertices. 1 to 3% less for the engine, but the Pi went from 420 to 356 frames in a second in `demo002` and the tablet from 87 to 36: its driver seems to work through everything between the lowest and the highest vertex of a draw.
- *Skinning bones without weights four points at a time*: no difference that could be measured. *Lamps that shine twice on the same vertices*: 2 to 15% of the vertices, less than 1% to win.
- *A faster search for things that touch* (physics, collisions): 5 to 6% of a frame, spread over several functions.

**Against the original.** The same demo on the same PC in windows of 1024x768 with OpenGL, both 32-bit programs, million cycles for a frame, found by asking the processor where the thread is: the parts of the original that are its own (`prism3d`, `p3shared`, `duke_base`, `gl`, `granny`) take 4.9 to 5.1, the port 2.3 to 2.5. Waiting apart, the driver takes about the same with both.
The PC had other work at that time; two runs of each differed by a few percent.

**What that means for a Vita: an estimate, nobody has measured it.** The engine's thread needs 14 to 16 million cycles for a frame on the tablet (in order, 1.6 GHz) and 3 million on the Pi. A core of the Vita (out of order, narrow, 444 MHz, so memory is fewer cycles away) should lie at 7 to 12 million: 16 to 27 ms.
That is 37 to 60 frames in a second on average, and the slowest twentieth takes about one and a half times as long. So an even 30 is likely, an even 60 is not. Unknown are the time of vitaGL for some 130 to 360 draws and that of the graphics chip. `DUKEMP_TRACE` on a console would answer all of it.
What still could give much is only the cut at `rend_flush_pools` with a renderer that takes finished draws; no single function has more than 8% left.

## The same on every device

A demo with a fixed step (`DUKEMP_STEP`) gives the same places and velocities of all objects and all pieces of debris to the last bit on Windows (x64), a Raspberry Pi (ARM64) and an Android tablet (ARMv7), with and without the threads.
The word `state FILE` of a script writes them for every frame, with the place in the sequence of random numbers (`engine/check.cpp`); `run.py threads` compares them. Five things had to be right for that:

- *Floating point* without joined operations (`-ffp-contract=off`) and without shortcuts for SIMD that are not exact.
- *Random numbers*: `rand()` is the one of Visual C++ (`include/prelude.h`), 0 to 32767. That of other systems goes to 2147483647. The entity `rnd` compares with half of 32767 when its range is two values, so it nearly always gave the larger one there;
  the campaign has none with such a range, levels of others may. On Android something else in the process also drew numbers, so the debris flew in another way each time.
- *Local variables that nobody has set*: small ones are 0 (`engine-flags` in `CMakeLists.txt`), a safety net. Where the original was seen to find something else that counts, the variable gets that value ([UNSET.md](UNSET.md)).
  `spawner_entity_e::launch_spawned_entity` turns the velocity of what it throws out by such an angle: next to 0 in the original, so the ego of `demo002` flies up; the optimiser of today left the calculation out, and it fell to the ground at once (seen on Windows and on the Pi).
- *Members that no constructor sets*: the memory of a new object is 0 (`port_zeroed` in `include/prelude.h`), a safety net as well. `cloak_alpha` of the boss in `e06p03_a02` was the one that changed the random numbers; it has a value of its own now.
  With glibc `MALLOC_PERTURB_=255` fills new memory with 0 and `=128` with 0x7f: both must give the same states.
- *The order of equal elements*: `qsort` is that of Microsoft's library (`platform/sort.cpp`, compared with `msvcrt.dll` by `run.py sort`), which exchanges two equal elements. Those of Linux and Android leave them. `actor_proj_bullet_e` sorts what a shot hits by whole units of
  the squared distance, so with two enemies at nearly the same place the other one was hit first.

*Addresses as numbers.* `src/` keeps the address of a level in the `tag` of a sound and asks whether it is below 0, which the original means for -1 only. An address is below 0 above 2 GB with 32 bits (Android, Vita) and with the mark that Android has in the highest byte on ARM64:
there two pieces of music played while a level behind a door was loaded. A test for such places is a program for the Pi whose `malloc` sets that mark (0xb4, `-Wl,--wrap=malloc`), as the processor ignores this byte: it must do the same as the one without.

Not covered: what waits for the end of a sound (`punch_flash_e`) follows the clock of the player, so a demo that runs faster than that needs `uset s_sfx_enabled 0` to be the same twice.

## Threads: who owns what

| Thread | Owns | Gets | Never |
|---|---|---|---|
| Engine | the game, all objects and caches of the engine, which draws are made and in which order | events, answers at the start and when the size changes | waits for a sound, a shader or a texture |
| OpenGL (`gl_queue.cpp`, `gl_programs.cpp`) | the context, the programs with the places of their uniforms, all calls of the driver, the swap | a queue of 6 blocks of 128 KB with copies of vertices, pictures and texts of shaders; the engine chooses the names of textures and the numbers of programs | reads anything of the engine |
| Models and drawing (`aside.cpp`) | the renderer (`render.cpp`, `render_batch.h`) while a batch is drawn; all of Granny from `GrannyAdvanceTime` until the engine calls any function of Granny again | batches of what is to be drawn, and after them the models: move all and work out the meshes that the last frame drew (`SkinAhead`). One after the other, in the order given | asks the engine for anything |
| Sounds (`sdl_sound.cpp`) | the list of sounds, voices, decoders, their memory | orders | touches files |
| Mixer (thread of SDL) | nothing; mixes what is decoded | pieces of decoded sound, under a lock that is held for a moment | decodes |

There is no pool of jobs, and no core is chosen for a thread; the system does that better (tried on the Pi). On the Vita, where a program has to choose, OpenGL has core 1, the others 0 and 2.
The thread of OpenGL is on where it was measured to help (see above); without it the engine plays the same queue.

**The drawing is lent, too** (`platform/render_batch.h`, 2026-12-29). `rend_flush_pools` no longer draws. The engine goes through the buckets as before, in the same order, and writes down for each mesh what the drawing will ask: where its points are, the matrix, the time, copies of the few lamps that reach it.
Whatever needs the engine's caches happens then: textures are loaded, light maps mixed, models fetched. The other thread takes the batch and does the arithmetic: lamps on vertices, moving textures, the state, the vertices for OpenGL, at last the end of the picture. Meanwhile the engine runs the next turn of the game.
The rules are few:

- A batch only says *where* the points are. That is enough, because before the engine chooses what is seen of the next picture, everything of the last one is drawn (`port_drawn` at the start of `server_t::draw`). What the game moves in between is copied: water (its streams are marked as changing), models when there are more poses than places.
- Effects and text lie in a buffer of twice the size, where each flush goes on behind the last.
- Whoever takes the renderer for something else (a texture that goes, a picture of the screen, memory of the cache that moves, a platform that fades) or gives back what a batch may point to (`skmod_free`, a figure that is taken away) calls `port_drawn` first. `DUKEMP_ASIDE=2` finds a place where that is missing: the thread begins each job 5 ms late, and `tests/sanitize.py` reports what is already gone. The sky and other scenes within a scene are drawn by the engine at once.
- Without the other thread the same batch is drawn at once at the same place, and `DUKEMP_PLAIN=1` is still the way of the original.

The tests compare all four demos with `DUKEMP_PLAIN=1`: states and pictures are the same to the last bit. **That is not enough for a change here.** The first version passed them, and still read packets that the engine had already used for something else: on the PC the other thread was always quick enough.
A build with `-fsanitize=thread` on the Pi (clang here, `libtsan` of Debian there) found it in seconds. It knows nothing of the atomics of SDL, so it complains about `sdl_sound.cpp` and `texture_names`, which are right.

**What it changed.** Pi 5, 32 bits, a stand-in for the graphics chip with the code of vitaGL, sound on, two fights (`demo002`, `demo003`), 2026-12-29. First without, then with the drawing lent, last also without the work that repeats (see "Memory, SIMD and compilers"). Counters of the processor at its real 1500 MHz, three cores, for one frame:

| | `demo002` | `demo003` |
|---|---|---|
| Million cycles: engine | 3.13, 2.65, now 2.43 | 2.83, 2.13, now 2.08 |
| models | 0.41, 1.18, now 1.16 | 0.44, 1.34, now 1.35 |
| all threads | 4.43, 4.47, now 4.29 | 4.18, 4.35, now 4.30 |
| Thousand lines from memory, engine | 29.2, 25.8, now 21.1 | 23.4, 18.1, now 17.2 |
| all threads | 44.4, 44.8, now 42.4 | 38.1, 40.0, now 39.8 |
| Mean frame as fast as it goes, ms | 2.14, 1.82, now 1.69 | 2.00, 1.70, now 1.72 |

Slower clocks are emulated: every thread is held up after its work. The Pi itself does not go below 1500 MHz, and memory is not slowed down with it, so this shows how the threads fit together and not how fast a console is. As fast as it goes, median, 95% and 99% in ms:

| | `demo002` | `demo003` |
|---|---|---|
| 400 MHz | 8.4, 14.4, 16.2; now 6.4, 10.4, 12.6 | 7.6, 14.5, 19.0; now 6.2, 12.5, 16.8 |
| 300 MHz | 11.1, 18.9, 21.3; now 8.5, 13.8, 16.3 | 10.0, 18.9, 25.6; now 8.1, 16.8, 23.2 |
| Two of the three threads or all work at once, 300 MHz | 23%, now 47% | 27%, now 50% |
| All three | 0%, now 12% | 0%, now 12% |
| Only the engine | 76%, now 52% | 71%, now 42% |

The engine waits for the others 0.1 ms of a frame in `demo002` and 0.9 in `demo003`, and in all but 7% of the time it is at work itself. So a frame is as long as the work of the engine, and more threads would not make it shorter: about half of that is the game, half choosing and writing down what is seen, and the second reads what the first moves.
A job is given three times a frame. A third to half of them find the thread at work and wait in line; the others begin after 12 microseconds (median).

**The delay on a screen of 60 pictures a second** (emulated), from the start of a frame, when the keys are read, until its picture is given to the screen; ms, median and 95%:

| | `demo002` | `demo003` |
|---|---|---|
| 1500 MHz | 16.6, 33.0; now 16.6, 16.6 | 16.6, 32.9; now 16.6, 16.6 |
| 400 MHz | 16.6, 33.0; now 16.6, 16.6 | 30.2, 32.5; now 16.6, 33.1 |
| 300 MHz | 31.9, 33.2; now 16.6, 33.3 | 29.9, 32.9; now 16.6, 33.3 |

It comes from the new rule for beginning a frame ("Order of the pictures" below). Its price: at 400 MHz 0.5% of the pictures of `demo003` come one late, before 0.1 to 0.2%, at 300 MHz 1.0% (before 0.6), and 0.3% in `demo002` (before none). At 1500 MHz there are none.

**The long calls of OpenGL were a fault of the measuring.** In every 16th frame `settle` moves light maps that have been quiet for a second to their common page. The stand-in for a Vita copied that whole page, 4 MB, for each of them, up to 130 ms at 1500 MHz. The program for the Vita writes them in place (`vita_idle_part`), which the program on the Pi had not called. On the tablet such a frame takes the thread of OpenGL some 3 ms longer. At the pace of its screen that makes no picture late: the slowest 2% of the pictures are not at the places of that rhythm, and moving never, or every 64 frames, gave no better times.
**The longest frame of `demo003`** (at 47.1 s, 49 ms at an emulated 300 MHz, 10 ms at 1500 MHz, the same in all versions) is a grenade of a ratoid that bursts: an explosion, ten pieces of debris and three fragments, each made from its script with a model, a jet and a lamp. The original does the same in one frame.
With it the slowest 1% of `demo003` at 300 MHz went from 137 to 21 ms. On real graphics chips: the longest block of draws takes 4.6 ms on the Pi's own at 1500 MHz; on the tablet such a frame takes about 3 ms more. There it was tried never to move a light map (median 16.7 ms and not 14.8), to move every 64 frames, and only 16 or more at once (no gain): it stays as it was.

Slowest clock at which 95 of 100 frames are short enough for 60 a second, three cores, from the figures at 300 MHz: `demo002` 340 MHz, now 250; `demo003` 340, now 300. That is a core of the Pi, not one of the Vita. A fourth core gives nothing. With two cores the mean frame is 15% (`demo002`) and 10% (`demo003`) shorter with the other thread, and 2 to 5% longer than before without it, so it is started from two cores on.
On the tablet the number of frames is the same as before, also at a quarter of the size of the picture: there the engine is not what holds it back (its work went from 10.0 to 8.7 ms and from 11.1 to 10.2).

**The models are lent, not shared.** After `GrannyAdvanceTime` the engine goes on with the interface and the game and does not touch Granny for a while; that is when the other thread has it. The first call of any of Granny's functions waits until the work is done, so everybody sees finished bones, and nothing is copied or locked: two semaphores for a frame.
On with Android, the Vita and Linux on ARM where there are two cores or more; `DUKEMP_ASIDE=0`, or no thread to be had, and the engine does the same work itself at the same place. The pictures are the same to the last bit.

| as fast as it goes | engine, ms of a frame | models | engine waits for it | frames in a second | 95%, 99% of the frames |
|---|---|---|---|---|---|
| Pi 5, `demo003` | 1.75, now 1.61 | 0.22 | below 0.03 | 359, now 367 | 6.20, 24.0; now 6.14, 24.0 |
| Pi 5, `demo002` | 2.06, now 1.86 | 0.21 | below 0.03 | 418, now 421 | 3.98, 5.13; now 3.90, 4.79 |
| Tablet, `demo003` | 9.80, now 8.88 | 1.16 | 0.11 | 64.7, now 67.3 | 20.2, 26.0; now 20.3, 25.7 |
| Tablet, `demo002` | 10.56, now 9.82 | 1.01 | 0.03 | 86.0, now 87.5 | 17.2, 18.5; now 17.4, 18.3 |

More than nine tenths of the work happen while the engine works too. Few more frames come of it here, because the graphics chip holds back both devices; it is meant for a Vita, whose cores are slow.

**Order of the pictures.** The engine reads the keys and begins a frame when its last picture has been shown (`port_gl_shown`). So what the player presses is seen with the next picture. Only when two or more of the last 64 pictures were late does it begin while one still waits: then no picture is lost, and the keys are seen one later. Without any pace, neither a screen nor a limit, it always does. The count begins again when the renderer does and when an app comes back from the background.
Late is a picture whose work, from the beginning of its frame to its last draw, takes more than 0.9 of the time between two pictures, or that came more than one and a half such times after the one before. An earlier rule added up the work of the threads, although they work at the same time, and forgot a slow picture only after many quick ones; so it stayed ahead for nearly all of a demo that needed half the time.

**What moved, 2026-12-27**, each because a timeline showed somebody waiting:

| | before | now |
|---|---|---|
| Making a sound, a voice and its first decoding, under the lock of the mixer | the engine waited up to 9 ms; loading a level 4.0 s and 2.2 s on the tablet | 0; 0.9 s and 0.75 s |
| Longest call of the mixer, tablet | 10.7 ms | 2.0 ms |
| Names and pictures of textures | waited for an answer; Pi at 60 Hz: 11 frames over 25 ms in 2,489 | 0 |
| Shaders: compiling, linking, places of uniforms | frames of 37 to 42 ms in play on the tablet | the 16 that the game uses are made at the start, others later, without the engine waiting |
| From the event to the picture, Pi at 60 Hz | 32.7 ms | 16.6 ms |

**What stayed**, because it was measured too:

- *Converting pictures of textures, light maps, the page of light maps.* On the tablet all of it takes the engine 0.35 s of 49 s, 0.1 to 0.2 ms of a frame. The source belongs to the cache of the engine, which may throw it away, so it would have to be copied or held; that costs what it saves. Smaller copies (mipmaps) are made by the driver, on the thread of OpenGL.
- *Buffers to draw into* are made at the start and when the window changes; those calls wait, and may.
- *What OpenGL already has set* (`apply_state`) is known without asking the driver, and draws can be joined only where it is known.
- *Lamps on models.* They ask for lamps that the game moves, so they stay with the engine.

**Timelines.** `DUKEMP_TRACE=FILE` writes one for all threads, which `ui.perfetto.dev` opens and `python -I port/tools/trace.py FILE` sums up: how even the frames are, the work of the processor and the waits of each thread (for a full queue, an empty one, the driver, the screen, a core), how much of the work happens at the same time,
the delay from the beginning of a frame, where the events are read, to its picture. The work of the processor is known on Linux, Android and macOS only. It reads the clock of the computer, not that of the game. Without the variable each place costs one comparison.

**Figures, 2026-12-27.** Milliseconds; frames are median, 95%, 99%; the processor's work is for one frame, engine + OpenGL. "As fast as it goes" is without the screen's rate and with 1/30 s of the game in each frame.

| | frames in a second | length of a frame | work | both threads work | from event to picture (median, 95%) |
|---|---|---|---|---|---|
| Pi 5, `demo003`, as fast as it goes, 4 cores | 348 | 1.9, 6.2, 24 | 1.9 + 1.3 | 36% of the time | 2.1, 8.3 |
| 3 cores / 2 cores / 1 core | 348 / 337 / 242 | | | 35 / 32 / - | |
| without the thread of OpenGL | 265 | 2.6, 8.5, 25 | 3.0 | - | |
| Pi 5, `demo002`, 4 cores | 417 | 2.1, 4.1, 4.9 | 2.1 + 1.0 | 71% | 3.5, 4.9 |
| 3 cores / 2 cores / 1 core | 417 / 387 / 272 | | | 71 / 62 / - | |
| without the thread of OpenGL | 262 | 3.5, 5.5, 6.7 | 2.9 | - | |
| Pi 5, 60 Hz with sound, both demos | 60.0 | 16.7, 16.7, 16.8 | 2.3 + 1.5, 2.6 + 1.3 | | 16.6, 32 |
| Tablet, 60 Hz with sound, `demo003` | 59.3 | 16.7, 18.9, 23.8 | 11.0 + 4.9 | 23% | 27, 33 |
| Tablet, 60 Hz with sound, `demo002` | 59.7 | 16.8, 18.5, 19.9 | 12.1 + 4.5 | 34% | 28, 36 |
| Tablet, `demo002`, as fast as it goes, 8 / 3 / 2 cores | 82 / 82 / 80 | 11.5, 17.2, 18.4 | 11.3 + 4.2 | 34% | 15, 29 |

- Two cores are enough. The sound needs 1 ms of a frame on the tablet, the mixer 0.1.
- What still waits, waits for the graphics chip or the screen. What was measured without a screen before version 0.2.5 does not count: SDL's offscreen driver did not send each picture to the chip (`demo003` on the Pi at 1920x1080: 217 frames in a second with 0.2.4, 306 with 0.2.5; each three times, 2% apart).
- Drawing into the window itself is worth more than a lower render scale. The same demo and 0.2.5, frames in a second (at least two runs each): at 1920x1080 306 with the scale 100%, 133 with 99%, 226 with 50%, 286 with 25%; at 960x544 295, 221 (99%) and 277 (50%). Any scale but 100 draws the world into a buffer and copies it, any gamma but 1 the whole picture (`open_frame`, `can_be_straight`).
  Whether a lower scale helps depends on the chip: it did on the tablet, it does not on the Pi.
- Six demos in a row on the tablet, five minutes: 59.3 to 59.7 frames in a second after the first (57.9), 28 to 29 degrees, the clock never lowered.
- Loading a level (0.6 to 0.8 s on the tablet) is now the engine reading files and building the level: 80 to 97% of it is work of the processor, none is waiting for another thread. The first two pictures of a level take 0.14 and 0.23 s, for its textures and light maps.
- Most memory on the Pi: 175 and 193 MB, in 0.2.2 186 and 208. A timeline costs 5 to 10% of the time while it is written, and 2 to 4 MB.
- Runs of the same program differ by about 3%.

## Every feature of the engine

The port is also for levels and mods that nobody has made yet, so everything the engine can do has to stay, used by the game or not (decision of the owner, 2026-12-27). The rules:

- A short way (meshes of a level, lamps, skinning) asks first whether it knows everything about the case, and otherwise leaves it to the code of the original, which is always there. `DUKEMP_PLAIN=1` leaves everything to it.
- Both must give the same picture to the last bit. `run.py threads` compares them with the shaders of the game, `run.py mods` with more than 2,500 that it makes up from all words of the language of shaders: waves, scrolling, turning, environment maps, fog, several passes and layers, all ways of blending, lamps.
- Lamps with rules of their own (`light_free_e`, `spot_light_e`, `sun_light_e`, `warn_light_e`) keep their own loops.

Such shaders found errors of the original that end in a crash. The port corrects them (`overlay.json`): places in a texture or colors that are changed before there are any, an environment map without normals, a table read beyond its end by `alphamod wave`.
Effects that do not say where they are (the flash of a pistol) were sorted by a place that nobody had set, so two runs could differ; now it is the origin of the object, where the original mostly had it too ([UNSET.md](UNSET.md)).

What is different from the original, and stays so:

- textures always have 8 bits per channel (`gl_tex_quality` and `gl_compress` have no effect); smaller copies come from the driver; a LOD bias of 1.0 counts as none;
- the variables that chose between ways of the old OpenGL are not there (`gl_automip`, `gl_ext_edge_clamp`, `gl_ext_env_add`, `gl_lod_bias`, `gl_cva`, `gl_range_elements`);
- `gl_combine` and the ways to make places in a texture other than the sphere map are not in `render.cpp`, because no word of the language of shaders leads to them.

What the original reads in a shader and never carries out (`uvgen fog`, `uvgen plane`, `colorgen dot`) does nothing here either. The sound of the original has no occlusion, no Doppler and no direction of sources; its functions for them are empty.

## Screen and time

The game runs at the size and the refresh rate of the screen. Decision of the owner of the project, 2026-12-23. The original changes the mode of the screen; the port never does.

**Size.** The renderer lists one display mode, and it always has the size of the window (`rend_update_window`, `PE_RECT` in `engine/window.cpp`): the whole screen without a border, or with `gl_fullscreen 0`
a window whose size is kept in `r_mode`. When the window changes (drawn larger, device turned or unfolded), the next frame has new buffers; textures and level stay.
The window is not closed when another program comes to the front.

**Render scale.** `r_scale` (percent, 25 to 200, kept in the settings) is the size of the picture of the world only. With another value than 100 the world has a buffer of its own; before the first text or picture of
the 2D layer it is brought to full size, with its depth (`finish_world`), so menus, displays and text are always sharp. The entry "resolution" of the graphics menu sets it: 25, then 30 to 100 in steps of 10, on the PC
also 150 and 200. Its label is changed when it is looked up (`game_module_t::expand_localized_text`), in English for all languages.

**Graphics menu.** Three more entries of the original would do nothing here and give their places to what the port has (agreed with the owner, 2026-12-26): DRIVER is WIDESCREEN VIEW (`r_widescreen`), RENDERER is VSYNC (`r_sync`),
TEXTURE QUALITY is FRAME LIMIT (`r_maxfps`). The script of the page is that of the game; the handler puts a slider like that for gamma in the first line when the page opens (`port/functions/ui_hdl_options_graphics.cpp`).
The world behind the menu follows this slider; the setting itself changes only with ACCEPT. TEXTURE FILTER has two more values (`r_tex_filter`): 3 NEAREST, 4 BILINEAR (as it comes, like the original), 5 TRILINEAR, 6 ANISOTROPIC: trilinear and 16 samples, or as many as the driver has.
They hold for textures with smaller copies (the world and the models); pictures of the 2D layer stay as they are. On Android VSYNC and FULLSCREEN are hidden: the app always covers the screen and the system never tears a picture.

**Shape.** As in the original (owner's decision, 2026-12-26): `g_cam_fov` is the angle of the longer side of the screen. A wide screen shows the width of 4:3 and less above and below: a quarter less at 16:9.
Versions 0.1 to 0.12 showed the whole 4:3 picture and more beside it. That changed the game: enemies wake when they are in view (`actor_game_fielder_e::draw`), the X-3000 kills all that are, and shots end at the sides of the view (`clip_ray_to_view_sides`).
The 2D layer keeps its -1 to 1 for the 4:3 part. A picture from the left to the right edge of it (black, bars of films, console) goes on to the edges of the window (`rend_sub_bitmap`). The original stretches the 2D layer over the whole screen; the port does not. The big sign behind the main menu follows the 2D layer (`port_menu_angle`).
`r_widescreen` (0 to 100, 0 as it comes) gives more on a wide screen: at 100 the whole height of 4:3 and more at the sides, between them a part of the way. `port_camera_angle` turns it into another angle for the three cameras,
as if `g_cam_fov` were changed, so what the player sees, shots, and monsters that wake in view always agree. With 100 that is the rule of versions 0.1 to 0.12.
To put the displays into the corners, the groups 301 to 310 of `ui/scripts/scr_hud.sc` would be moved by (`port_edges` x - 1) after the script is read; they are separate already, but the strip is one row in the middle.

**Time.** The engine has no fixed tick: everything uses the length of the frame, so nothing has to be interpolated. The clock has microseconds instead of whole milliseconds, which at 120 frames made steps of
8 and 9 ms. `port_frame_us` gives the frames even lengths while they keep step with the screen. What still depends on the rate: a jump is 2.5 % higher at 240 than at 30 to 120; it is so in the original.
`gl_sync` is on by default. `r_maxfps` (0: the rate of the screen) limits the frames; the limit also holds when a driver does not wait or nobody sees the window. With `gl_sync` a limit that divides the rate of the screen (60 of 120)
waits for every second picture or so; another one lets the clock hold back, and a frame is still shown whole. On Android and the Vita the clock does it for every limit.
On Android `GameActivity` asks for the highest rate at the present size, because SDL does not, and passes on the rate that the system then gives.

## Sound

`sound.cpp` keeps the rules of `src/ds8` (when a sound starts, loops, is muted by distance; volume curve within 0.05 dB). `sdl_sound.cpp` decodes on a thread of its own and mixes on that of SDL ("Threads").
Differences: a stream is read into memory at once, so no second thread uses the file system of the engine; `.wav` works, although all 700 sounds of the game are `.ogg`;
the balance of a sound to the side is **a rule of our own**, because that of DirectSound is not known here.
The sounds use *floor 0* of Vorbis, which stb_vorbis cannot decode. Xiph's libogg and libvorbis are used, as in the original.

## Input

Keyboard and pointer come as events of the window, by the way the engine has for a computer without DirectInput. Module `input` has the gamepads, numbered as an Xbox gamepad under
DirectInput; the game binds them itself (`input.cfg`: `js_up`, `js_b1` ...). One that comes or goes later is taken over too, other than in the original.
The original cannot be played with a gamepad alone: some places listen to the keyboard or the mouse only. The port adds these (one entry of `overlay.json`, test `run.py pad`):
- The name of a saved game: button 1 presses the chosen answer, as Enter does; the game has filled in a name already. In the original nothing happened there, so no game could be saved, also not when the program was told to end.
- Left and right choose between answers that lie side by side, and between a saved game and its DELETE. The cross counts as the stick where the help is turned over and controls are bound.
- Films: button 1 or 3 (the kick; its key is Space, which skips them). The credits: any button. The pages of the story: any button.
- The sliders for volume and gamma take effect at once; that for gamma did not at all.

All actions, their triggers and the pages for them: [CONTROLS.md](CONTROLS.md). Start opens the menu everywhere. Still for a keyboard only: a name of one's own for a saved game, and the password for the gore.

## Files, saves, threads

- `port_path` knows two folders: the current one, where the port writes, and `DUKEMP_DATA`, which it only reads. A file to be changed is copied first. Saves, configuration and log go to the first.
- Where upper and lower case matter, names are looked up without regard to case.
- The engine runs on one thread; for the others see "Threads".
- The engine puts large buffers on the stack (`_alloca`). On Android the activity starts it on a thread with 16 MB.

## Android

`port/android` is one activity on SDL's, without another library. `GameActivity` says where the data is (`DUKEMP_DATA`: `files/game` of the app's own external storage) and where the port writes
(`DUKEMP_HOME`: `files`), and starts the engine. `GameFiles` copies the folder that the user picks: first to `game.part`, so a copy that was stopped never counts as the game; no .dll and .exe.

| Event | What happens |
|---|---|
| Home, another app | SDL stops the thread of the engine. Before that the settings are saved, because Android may end the app there. `port_us` leaves the time out, so the game does not jump |
| Return | Goes on. The engine's own way for a lost focus (close the window, load all textures again) is not used, on the PC neither |
| GL context lost | `r_restart` of the engine: new window, textures again |
| Another app plays sound | Audio focus: the mixer goes on but gives silence, so the sounds keep their time |
| Back | Escape. Volume keys belong to the system |
| Rotation, unfolding | Landscape only, both ways round; a new size is taken over at once |

**Controls for fingers**: `docs/TOUCH.md` has the rules and what the source says about them. `include/touch_situation.h` is called once in a frame at the end of `game_base_proc_t::handler` (entry in `overlay.json`)
and only reads: state of the player, weapons, areas around him. It fills `port_situation`; `engine/touch.cpp` shows the controls for it and `render.cpp` draws them, as lines, with one shader over the finished picture.
In menus and dialogs a finger is the pointer. Each control drives the impulse with its name in `input.cfg`, so the keys the player binds do not matter. They are hidden while a gamepad is connected.
Size, strength, places and the rest of the settings are kept in `config.cfg`. Not there: a keyboard for text fields, a button for the impulse `zoom`.

**Where Android's C library differs** (`include/crt_posix.h`, `prelude.h`): `src/` has Microsoft's numbers for the flags of `open` (0x101), so `_O_*` keep them and are translated at the call. Android has a
`sincos` of its own, which the compiler calls for a pair of `sin` and `cos`; the engine's is renamed. SDL takes relative names from another folder than the C library, so `sdl_files.cpp` makes them absolute.
New memory is often zero on Android and hardly ever on Windows: that brought out a wrong class in `actor_player_e::process_active_areas` (corrected in `src/`), with which no trigger of a level worked.

## Granny

`granny.dll` is built from `src/granny` like the other modules; the order of its units and their addresses come from `config/units_granny.json`. It alone is compiled with C++ exceptions, as the original.
Functions that do not match yet are taken from `near/` by the build, listed in `port/drafts.json`; a draft gives way as soon as `src/` has the function, and `overlay.py` then says so. Nothing is copied into `port/`.

| File | Contents |
|---|---|
| `granny/bink_assembler.c` | the separate assembler files of the Bink decoder in portable C: the processor test and the groups of four pixels, written with the C routines of `src/` |
| `granny/win32.cpp` | clock, files and memory of the library on those of the port |

- A handle is a number of 32 bits, as in the original; it is counted up by steps that depend on the address of the object, so handles differ from run to run. That has no meaning.
- The game asks only for textures of format 0; the one Bink picture of the game (`models/e02/world/club_table.grn`, 8 x 8, black) is decoded.
- Visual C++ 6 also catches access violations with `catch (...)`. No newer compiler does, so a damaged .grn file, which the original refuses, could end the program. All 760 files of the game are read without that.
- `tests/granny.py` compares models, bones, poses, skinned vertices, normals, rays and attachments with a reader of its own for the sections of the files.

## Oddities of the original

Found by playing (`port/tests/play.py`); all lie in functions that equal the original, or in its data, and stay.

- `e01_intro`: `script_entity_e::run_script` removes one animation twice, so the log has one "GrannyInvalidHandle".
- Links back ("start") to missing maps or places: e02p03_a01, e03p03_a02, e05p03_a02, e08p03_a01. `area_switch3` in e03p01_a02 has no volume.
- `barrel8` in e04p02_a02 begins below the floor and falls for ever.
- A jump key that was bound anew keeps the old key too after a restart. After F1 in a level the main menu lies behind the help. More than 400 health fills all ammunition, once.

## Stand-ins

- Drives and CD in `windows.h`: there are none, so the check finds no disc (next section).

## The edits of GOG

`src/` is the code before two edits that GOG made to the finished `duke_base.dll` (`config/oracles.json`, `post_link_edits`). The port makes the same two in its copies (`port/overlay.json`, the entry
with that reason), as the owner of the project decided on 2026-12-23: the CD check is turned round (0xe0f2f), so the game starts without a disc, and one call at the start of the fight with the pig's
helicopter is gone (0x969b). Nothing else is changed about the check.

## What stays out of src/

The first survey found about 330 places that 64 bits read differently. On 2026-12-23 the 250 of them that also make the reconstruction better went into `src/`: real types of members instead of
`int` and `char[]`, `offsetof` and `sizeof` instead of numbers, `va_list`, the return types the host really has. No byte of the machine code changed. On 2026-12-26 five more sizes followed (`SURVEY.md`).

`port/overlay.json` keeps the rest, because it says nothing about the original: `ptrdiff_t` and `size_t` for distances and addresses, the variable of a `for` used behind the loop (valid in Visual C++ 6),
casts that newer compilers ask for, packing of the mesh tables. `tools/check_changes.py` compiles all units with Visual C++ 6 both ways and shows that these keep the machine code too,
except the entries marked `port_only`: those that pass a `dstring_t` through `...`, the edits of GOG, and what changes the picture ("Screen and time").

**Data of a draw.** The engine gives new arrays with each draw, about 250 times in a frame. In OpenGL 3.3 they are copied into a mapped buffer. In OpenGL ES the driver reads them where they are (no buffer, no vertex array object):
on a Samsung S24 Ultra (Adreno 750) each `glMapBufferRange` slept about 0.9 ms, though unsynchronized, which gave 3 to 4 frames in a second. Measured there in e01p01_a01, waiting per 60 frames: 13,315 ms mapped, 5 ms from memory,
5 ms with one buffer that stays mapped (needs `EXT_buffer_storage`). Now 120 frames in a second at 3120x1440, none late in 12 seconds. An emulator shows nothing of this: it uses the driver of the PC.
